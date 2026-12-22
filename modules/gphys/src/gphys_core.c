/* gphys_core — núcleo del módulo 8. Ver docs/ENGINE.md: semi-implícito Euler,
 * solver de impulsos secuencial con Baumgarte, broadphase sweep-and-prune
 * (insertion sort estable = determinista), capas/máscaras, paso fijo con
 * acumulador. Cero malloc por tick. */
#include "gphys.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    GPBody* a;
    GPBody* b;
    float nx, ny; /* normal de a hacia b */
    float pen;
} Contact;

typedef struct {
    GPBody* a;
    GPBody* b;
    float rest;
    float motorVel;
    float limitMin;
    float limitMax;
} Link;

struct GPWorld {
    GPConfig cfg;
    GPBody* bodies;
    uint32_t count, cap;
    uint32_t nextId;
    Contact* contacts;
    uint32_t contactCount;
    uint32_t* order; /* índices ordenados por x (sweep) */
    Link* links;
    uint32_t linkCount, linkCap;
    float accum;
};

const GPConfig* GP_WorldCfg(const GPWorld* w) { return w ? &w->cfg : NULL; }

GPWorld* GP_WorldNew(const GPConfig* cfg) {
    GPWorld* w = calloc(1, sizeof(GPWorld));
    if (!w) return NULL;
    w->cfg.maxBodies = cfg && cfg->maxBodies ? cfg->maxBodies : 256;
    w->cfg.maxContacts = cfg && cfg->maxContacts ? cfg->maxContacts : 512;
    w->cfg.iterations = cfg && cfg->iterations ? cfg->iterations : 8;
    w->cfg.maxSubsteps = cfg && cfg->maxSubsteps ? cfg->maxSubsteps : 4;
    w->cfg.fixedDt = cfg && cfg->fixedDt > 0 ? cfg->fixedDt : 1.0f / 120.0f;
    w->cfg.gravityY = cfg ? cfg->gravityY : -9.8f;
    w->cfg.cellSize = cfg && cfg->cellSize > 0 ? cfg->cellSize : 4.0f;
    w->cap = w->cfg.maxBodies;
    w->bodies = calloc(w->cap, sizeof(GPBody));
    w->contacts = calloc(w->cfg.maxContacts, sizeof(Contact));
    w->order = calloc(w->cap, sizeof(uint32_t));
    w->linkCap = w->cfg.maxBodies; /* un link por cuerpo es el caso real */
    w->links = calloc(w->linkCap, sizeof(Link));
    if (!w->bodies || !w->contacts || !w->order || !w->links) {
        free(w->bodies);
        free(w->contacts);
        free(w->order);
        free(w->links);
        free(w);
        return NULL;
    }
    w->nextId = 1;
    return w;
}

void GP_WorldFree(GPWorld* w) {
    if (!w) return;
    free(w->bodies);
    free(w->contacts);
    free(w->order);
    free(w->links);
    free(w);
}

static bool layer_match(const GPBody* a, const GPBody* b) {
    if (a->mask == 0 || b->mask == 0) return false;
    /* consentimiento mutuo: cada uno debe querer ver la capa del otro */
    return ((a->layer & b->mask) && (b->layer & a->mask)) != 0;
}

GPBody* GP_AddBody(GPWorld* w, const GPBodyDesc* d) {
    if (!w || !d || w->count >= w->cap) return NULL;
    if (d->hx <= 0 || (d->shape == GP_SHAPE_BOX && d->hy <= 0)) return NULL;
    if (d->type == GP_DYNAMIC && d->mass <= 0) return NULL;
    GPBody* b = &w->bodies[w->count++];
    memset(b, 0, sizeof *b);
    b->id = w->nextId++;
    b->shape = d->shape;
    b->type = d->type;
    b->x = d->x;
    b->y = d->y;
    b->vx = d->vx;
    b->vy = d->vy;
    b->hx = d->hx;
    b->hy = d->shape == GP_SHAPE_BOX ? d->hy : d->hx;
    b->angle = d->shape == GP_SHAPE_BOX ? d->angle : 0.0f;
    /* AABB envolvente en mundo: se calcula UNA vez (hx/hy/angle no
     * cambian en vuelo) y alimenta broadphase y rechazo del narrowphase */
    if (b->shape == GP_SHAPE_BOX && b->angle != 0.0f) {
        float c = fabsf(cosf(b->angle)), s = fabsf(sinf(b->angle));
        b->exW = c * b->hx + s * b->hy;
        b->eyW = s * b->hx + c * b->hy;
    } else {
        b->exW = b->hx;
        b->eyW = b->hy;
    }
    b->invMass = (d->type == GP_DYNAMIC && d->mass > 0) ? 1.0f / d->mass : 0.0f;
    b->restitution = d->restitution < 0 ? 0 : (d->restitution > 1 ? 1 : d->restitution);
    b->friction = d->friction < 0 ? 0 : (d->friction > 1 ? 1 : d->friction);
    b->layer = d->layer ? d->layer : 1u;
    b->mask = d->mask ? d->mask : 0xFFFFFFFFu;
    return b;
}

void GP_RemoveBody(GPWorld* w, GPBody* b) {
    if (!w || !b || b < w->bodies || b >= w->bodies + w->count) return;
    uint32_t i = (uint32_t)(b - w->bodies);
    w->bodies[i] = w->bodies[w->count - 1];
    w->count--;
}

uint32_t GP_BodyCount(const GPWorld* w) { return w ? w->count : 0; }

GPBody* GP_LinkAdd(GPWorld* w, const GPLinkDesc* d) {
    if (!w || !d || !d->a || !d->b || d->a == d->b) return NULL;
    if (d->a < w->bodies || d->a >= w->bodies + w->count) return NULL;
    if (d->b < w->bodies || d->b >= w->bodies + w->count) return NULL;
    if (w->linkCount >= w->linkCap) return NULL;
    Link* l = &w->links[w->linkCount++];
    l->a = d->a;
    l->b = d->b;
    if (d->rest > 0) {
        l->rest = d->rest;
    } else {
        float dx = d->b->x - d->a->x, dy = d->b->y - d->a->y;
        l->rest = sqrtf(dx * dx + dy * dy);
    }
    l->motorVel = d->motorVel;
    l->limitMin = d->limitMin;
    l->limitMax = d->limitMax;
    return d->b;
}

uint32_t GP_LinkCount(const GPWorld* w) { return w ? w->linkCount : 0; }

/* corrección posicional ponderada por masa + proyección de velocidad a lo
 * largo del eje: el patrón Verlet/PBD de la era (Hitman), integrado en el
 * mismo lazo de iteraciones que los contactos */
static void solve_links(GPWorld* w) {
    for (uint32_t it = 0; it < w->cfg.iterations; it++) {
        for (uint32_t k = 0; k < w->linkCount; k++) {
            Link* l = &w->links[k];
            GPBody* a = l->a;
            GPBody* b = l->b;
            float dx = b->x - a->x, dy = b->y - a->y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < 1e-6f) continue;
            float diff = (dist - l->rest) / dist;
            float invSum = a->invMass + b->invMass;
            if (invSum == 0) continue;
            float ax = dx * diff, ay = dy * diff;
            float wa = a->invMass / invSum, wb = b->invMass / invSum;
            a->x += ax * wa;
            a->y += ay * wa;
            b->x -= ax * wb;
            b->y -= ay * wb;
            /* proyección de velocidad: SOLO con el link tenso mata la
             * velocidad que estira (si no, la gravedad gana la carrera
             * y el primer eslabón vive estirado) */
            float rvx = b->vx - a->vx, rvy = b->vy - a->vy;
            float vn = (rvx * dx + rvy * dy) / dist;
            if (dist > l->rest && vn > 0) {
                float jx = vn * dx / dist, jy = vn * dy / dist;
                a->vx += jx * wa;
                a->vy += jy * wa;
                b->vx -= jx * wb;
                b->vy -= jy * wb;
            }
        }
    }
}

bool GP_WorldStateEquals(const GPWorld* a, const GPWorld* b) {
    if (!a || !b || a->count != b->count) return false;
    return memcmp(a->bodies, b->bodies, sizeof(GPBody) * a->count) == 0;
}

/* ---------------- narrowphase ------------------------------------------------ */


/* círculo vs caja POSIBLEMENTE GIRADA (a = círculo, b = caja): el círculo
 * se lleva al espacio LOCAL de la caja (rotación inversa), clamp al
 * rectángulo y distancia; la normal vuelve rotada al mundo. Exacto en
 * aristas y vértices (el circle-vs-OBB de los motores modernos, no el
 * "círculo como AABB" de la era). Normal de a hacia b, como siempre. */
static bool circle_box_rot(const GPBody* a, const GPBody* b, float* nx,
                           float* ny, float* pen) {
    float c = cosf(b->angle), s = sinf(b->angle);
    float dx = a->x - b->x, dy = a->y - b->y;
    float lx = c * dx + s * dy; /* centro del círculo en local */
    float ly = -s * dx + c * dy;
    float px = lx < -b->hx ? -b->hx : (lx > b->hx ? b->hx : lx);
    float py = ly < -b->hy ? -b->hy : (ly > b->hy ? b->hy : ly);
    float ddx = lx - px, ddy = ly - py; /* del punto más cercano al círculo */
    float d2 = ddx * ddx + ddy * ddy;
    float r = a->hx;
    if (d2 > 1e-12f) {
        float d = sqrtf(d2);
        if (d >= r) return false;
        float nlx = -ddx / d, nly = -ddy / d; /* del círculo HACIA la caja */
        *nx = c * nlx - s * nly;              /* de vuelta al mundo */
        *ny = s * nlx + c * nly;
        *pen = r - d;
        return true;
    }
    /* centro del círculo DENTRO de la caja: sale por el eje local de
     * menor solape, misma semántica que la caja sin girar. En el empate
     * cerca del eje central el signo por posición es ruido de flotantes
     * (U76): decide la VELOCIDAD RELATIVA — salir contra el movimiento */
    float oxl = b->hx + r - (lx < 0 ? -lx : lx);
    float oyl = b->hy + r - (ly < 0 ? -ly : ly);
    float wx = a->vx - b->vx, wy = a->vy - b->vy;
    float relx = c * wx + s * wy, rely = -s * wx + c * wy;
    if (oxl < oyl) {
        float sg = fabsf(lx) > 1e-3f * (b->hx + r)
                       ? (lx >= 0 ? -1.0f : 1.0f)
                       : (relx >= 0 ? 1.0f : -1.0f);
        *nx = c * sg;
        *ny = s * sg;
        *pen = oxl;
    } else {
        float sg = fabsf(ly) > 1e-3f * (b->hy + r)
                       ? (ly >= 0 ? -1.0f : 1.0f)
                       : (rely >= 0 ? 1.0f : -1.0f);
        *nx = -s * sg;
        *ny = c * sg;
        *pen = oyl;
    }
    return true;
}

/* caja vs caja, ambas POSIBLEMENTE GIRADAS: SAT de 4 ejes (los dos ejes
 * locales de cada caja proyectados al mundo). Normal por el eje de MENOR
 * penetración, de a hacia b. Con ángulo 0 en ambas degenera en el AABB
 * de menor penetración (el camino sin rotar no pasa por aquí). */
static bool box_box_sat(const GPBody* a, const GPBody* b, float* nx,
                        float* ny, float* pen) {
    float ca = cosf(a->angle), sa = sinf(a->angle);
    float cb = cosf(b->angle), sb = sinf(b->angle);
    float axes[4][2] = {
        {ca, sa}, {-sa, ca}, /* ejes locales de a, en mundo */
        {cb, sb}, {-sb, cb}  /* ejes locales de b, en mundo */
    };
    float dx = b->x - a->x, dy = b->y - a->y;
    float best = 1e30f;
    float bnx = 0, bny = 0;
    for (int k = 0; k < 4; k++) {
        float ax = axes[k][0], ay = axes[k][1];
        float dist = dx * ax + dy * ay;
        float ra = a->hx * fabsf(ca * ax + sa * ay) +
                   a->hy * fabsf(-sa * ax + ca * ay);
        float rb = b->hx * fabsf(cb * ax + sb * ay) +
                   b->hy * fabsf(-sb * ax + cb * ay);
        float overlap = ra + rb - fabsf(dist);
        if (overlap <= 0) return false;
        if (overlap < best) {
            best = overlap;
            float sg = dist >= 0 ? 1.0f : -1.0f;
            bnx = ax * sg;
            bny = ay * sg;
        }
    }
    *nx = bnx;
    *ny = bny;
    *pen = best;
    return true;
}

static bool narrow(const GPBody* a, const GPBody* b, float* nx, float* ny,
                   float* pen) {
    /* AABB rápido antes de cualquier matemática de formas (extentos de
     * mundo cacheados en AddBody: cajas giradas incluidas) */
    float ox = (a->exW + b->exW) - fabsf(b->x - a->x);
    if (ox <= 0) return false;
    float oy = (a->eyW + b->eyW) - fabsf(b->y - a->y);
    if (oy <= 0) return false;

    bool rotA = a->shape == GP_SHAPE_BOX && a->angle != 0.0f;
    bool rotB = b->shape == GP_SHAPE_BOX && b->angle != 0.0f;

    if (rotA || rotB) {
        /* con rotación: círculo se resuelve en el espacio LOCAL de la caja
         * (clamp + distancia, la normal vuelve rotada); caja-caja por SAT
         * de 4 ejes (los dos de cada caja). Normal siempre de a hacia b. */
        if (a->shape == GP_SHAPE_CIRCLE) return circle_box_rot(a, b, nx, ny, pen);
        if (b->shape == GP_SHAPE_CIRCLE) {
            float rnx, rny, p;
            if (!circle_box_rot(b, a, &rnx, &rny, &p)) return false;
            *nx = -rnx;
            *ny = -rny;
            *pen = p;
            return true;
        }
        return box_box_sat(a, b, nx, ny, pen);
    }

    if (a->shape == GP_SHAPE_CIRCLE && b->shape == GP_SHAPE_CIRCLE) {
        float dx = b->x - a->x, dy = b->y - a->y;
        float d2 = dx * dx + dy * dy;
        float r = a->hx + b->hx;
        if (d2 >= r * r) return false;
        float d = sqrtf(d2);
        if (d > 1e-6f) {
            *nx = dx / d;
            *ny = dy / d;
        } else {
            *nx = 0;
            *ny = 1;
        }
        *pen = r - d;
        return true;
    }
    if (a->shape == GP_SHAPE_CIRCLE && b->shape == GP_SHAPE_BOX) {
        float cx = b->x - a->x, cy = b->y - a->y;
        float px = cx < -b->hx ? -b->hx : (cx > b->hx ? b->hx : cx);
        float py = cy < -b->hy ? -b->hy : (cy > b->hy ? b->hy : cy);
        float dx = cx - px, dy = cy - py;
        float d2 = dx * dx + dy * dy;
        if (d2 > 1e-12f) {
            float d = sqrtf(d2);
            if (d >= a->hx) return false;
            *nx = dx / d;
            *ny = dy / d;
            *pen = a->hx - d;
            return true;
        }
        /* centro del círculo DENTRO de la caja: sale por el eje mínimo.
         * En el empate cerca del eje central el signo por posición es
         * ruido de flotantes (U76): decide la VELOCIDAD RELATIVA — salir
         * contra el movimiento */
        float relx = a->vx - b->vx, rely = a->vy - b->vy;
        if (ox < oy) {
            *nx = fabsf(cx) > 1e-3f * (b->hx + a->hx)
                      ? (cx >= 0 ? 1.0f : -1.0f)
                      : (relx >= 0 ? 1.0f : -1.0f);
            *ny = 0;
            *pen = ox + a->hx;
        } else {
            *nx = 0;
            *ny = fabsf(cy) > 1e-3f * (b->hy + a->hx)
                      ? (cy >= 0 ? 1.0f : -1.0f)
                      : (rely >= 0 ? 1.0f : -1.0f);
            *pen = oy + a->hx;
        }
        return true;
    }
    if (a->shape == GP_SHAPE_BOX && b->shape == GP_SHAPE_CIRCLE) {
        float rnx, rny, p;
        if (!narrow(b, a, &rnx, &rny, &p)) return false;
        *nx = -rnx;
        *ny = -rny;
        *pen = p;
        return true;
    }
    /* caja-caja: AABB, normal por el eje de MENOR penetración */
    if (ox < oy) {
        *nx = b->x >= a->x ? 1.0f : -1.0f;
        *ny = 0;
        *pen = ox;
    } else {
        *nx = 0;
        *ny = b->y >= a->y ? 1.0f : -1.0f;
        *pen = oy;
    }
    return true;
}

/* ---------------- broadphase: sweep-and-prune en X ---------------------------- */

static float left_of(const GPBody* b) { return b->x - b->exW; }

static void build_order(GPWorld* w) {
    for (uint32_t i = 0; i < w->count; i++) w->order[i] = i;
    /* insertion sort estable por ARISTA IZQUIERDA (sweep-and-prune clásico):
     * casi ordenado entre ticks = O(n), determinista. Ordenar por centro
     * rompe el corte: un cuerpo ancho (suelo) queda fuera del alcance del
     * break y los cuerpos lo atraviesan. */
    for (uint32_t i = 1; i < w->count; i++) {
        uint32_t v = w->order[i];
        float vl = left_of(&w->bodies[v]);
        uint32_t j = i;
        while (j > 0 && left_of(&w->bodies[w->order[j - 1]]) > vl) {
            w->order[j] = w->order[j - 1];
            j--;
        }
        w->order[j] = v;
    }
}

static void collide(GPWorld* w) {
    w->contactCount = 0;
    build_order(w);
    for (uint32_t i = 0; i < w->count; i++) {
        const GPBody* a = &w->bodies[w->order[i]];
        for (uint32_t j = i + 1; j < w->count; j++) {
            const GPBody* b = &w->bodies[w->order[j]];
            if (b->x - b->exW > a->x + a->exW) break; /* sweep: nada más a la dcha */
            if (!layer_match(a, b)) continue;
            if (a->invMass == 0 && b->invMass == 0) continue;
            if (w->contactCount >= w->cfg.maxContacts) return;
            Contact* c = &w->contacts[w->contactCount];
            if (narrow(a, b, &c->nx, &c->ny, &c->pen)) {
                c->a = &w->bodies[w->order[i]];
                c->b = &w->bodies[w->order[j]];
                w->contactCount++;
            }
        }
    }
}

/* ---------------- solver ------------------------------------------------------ */

static void solve(GPWorld* w, float dt) {
    float beta = 0.2f, slop = 0.01f;
    for (uint32_t it = 0; it < w->cfg.iterations; it++) {
        for (uint32_t k = 0; k < w->contactCount; k++) {
            Contact* c = &w->contacts[k];
            GPBody* a = c->a;
            GPBody* b = c->b;
            float rvx = b->vx - a->vx, rvy = b->vy - a->vy;
            float rvn = rvx * c->nx + rvy * c->ny;
            if (rvn > 0) continue; /* ya se separan */
            float invSum = a->invMass + b->invMass;
            if (invSum == 0) continue;
            float e = a->restitution > b->restitution ? a->restitution
                                                      : b->restitution;
            if (rvn > -1.0f) e = 0; /* umbral de reposo: no rebotar micro */
            float bias = beta / dt * (c->pen - slop > 0 ? c->pen - slop : 0);
            float jn = -(1.0f + e) * rvn + bias * invSum;
            if (jn < 0) jn = 0;
            jn /= invSum;
            a->vx -= jn * a->invMass * c->nx;
            a->vy -= jn * a->invMass * c->ny;
            b->vx += jn * b->invMass * c->nx;
            b->vy += jn * b->invMass * c->ny;
            /* fricción de Coulomb sobre la tangente */
            float tx = -c->ny, ty = c->nx;
            float rvt = (b->vx - a->vx) * tx + (b->vy - a->vy) * ty;
            float jt = -rvt / invSum;
            float mu = (a->friction + b->friction) * 0.5f;
            float max = mu * jn;
            if (jt > max) jt = max;
            if (jt < -max) jt = -max;
            a->vx -= jt * a->invMass * tx;
            a->vy -= jt * a->invMass * ty;
            b->vx += jt * b->invMass * tx;
            b->vy += jt * b->invMass * ty;
        }
    }
    /* grounded: contacto con normal "hacia arriba" para el dinámico */
    for (uint32_t k = 0; k < w->contactCount; k++) {
        Contact* c = &w->contacts[k];
        if (c->b->invMass > 0 && c->ny > 0.5f) c->b->grounded = true;
        if (c->a->invMass > 0 && c->ny < -0.5f) c->a->grounded = true;
    }
}

/* motor de link (cabrestante): anima rest a velocidad fija por subpaso, con
 * límites unilaterales (0 = abierto); el corazón parametrizado del elevador */
static void motor_step(GPWorld* w, float dt) {
    for (uint32_t k = 0; k < w->linkCount; k++) {
        Link* l = &w->links[k];
        if (l->motorVel == 0) continue;
        l->rest += l->motorVel * dt;
        if (l->limitMin > 0 && l->rest < l->limitMin) l->rest = l->limitMin;
        if (l->limitMax > 0 && l->rest > l->limitMax) l->rest = l->limitMax;
    }
}

static void do_step(GPWorld* w, float dt) {
    for (uint32_t i = 0; i < w->count; i++) {
        GPBody* b = &w->bodies[i];
        b->grounded = false;
        if (b->invMass > 0) b->vy += w->cfg.gravityY * dt;
    }
    motor_step(w, dt);
    collide(w);
    solve(w, dt);
    solve_links(w);
    for (uint32_t i = 0; i < w->count; i++) {
        GPBody* b = &w->bodies[i];
        if (b->type == GP_STATIC) continue;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
    }
}

void GP_Step(GPWorld* w, float frameDt) {
    if (!w || frameDt <= 0) return;
    w->accum += frameDt;
    uint32_t steps = 0;
    while (w->accum >= w->cfg.fixedDt && steps < w->cfg.maxSubsteps) {
        do_step(w, w->cfg.fixedDt);
        w->accum -= w->cfg.fixedDt;
        steps++;
    }
    if (w->accum >= w->cfg.fixedDt) w->accum = 0; /* espiral de la muerte */
}

/* ---------------- raycast ----------------------------------------------------- */

static bool ray_circle(float ox, float oy, float dx, float dy, float cx,
                       float cy, float r, float* t) {
    float mx = ox - cx, my = oy - cy;
    float b = mx * dx + my * dy;
    float c = mx * mx + my * my - r * r;
    if (c > 0 && b > 0) return false;
    float disc = b * b - c;
    if (disc < 0) return false;
    float tt = -b - sqrtf(disc);
    if (tt < 0) tt = 0;
    *t = tt;
    return true;
}

static bool ray_box(float ox, float oy, float dx, float dy, float cx,
                    float cy, float hx, float hy, float* t, float* nx,
                    float* ny) {
    float tmin = 0, tmax = 1e30f;
    int axis = -1, sign = 0;
    float mins[2] = {cx - hx, cy - hy}, maxs[2] = {cx + hx, cy + hy};
    float o[2] = {ox, oy}, d[2] = {dx, dy};
    for (int i = 0; i < 2; i++) {
        if (fabsf(d[i]) < 1e-9f) {
            if (o[i] < mins[i] || o[i] > maxs[i]) return false;
            continue;
        }
        float inv = 1.0f / d[i];
        float t1 = (mins[i] - o[i]) * inv;
        float t2 = (maxs[i] - o[i]) * inv;
        float s = -1.0f;
        if (t1 > t2) {
            float tmp = t1;
            t1 = t2;
            t2 = tmp;
            s = 1.0f;
        }
        if (t1 > tmin) {
            tmin = t1;
            axis = i;
            sign = (int)s;
        }
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    if (axis < 0) return false; /* origen dentro: se ignora */
    *t = tmin;
    if (axis == 0) {
        *nx = (float)sign;
        *ny = 0;
    } else {
        *nx = 0;
        *ny = (float)sign;
    }
    return true;
}

uint32_t GP_Raycast(GPWorld* w, float ox, float oy, float dx, float dy,
                    float maxDist, GPHit* hit) {
    if (!w || w->count == 0) return 0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-9f) return 0;
    dx /= len;
    dy /= len;
    float best = maxDist;
    uint32_t id = 0;
    float bnx = 0, bny = 0;
    for (uint32_t i = 0; i < w->count; i++) {
        const GPBody* b = &w->bodies[i];
        float t, nx = 0, ny = 0;
        bool ok;
        if (b->shape == GP_SHAPE_CIRCLE) {
            ok = ray_circle(ox, oy, dx, dy, b->x, b->y, b->hx, &t);
            if (ok) {
                nx = (ox + dx * t - b->x) / b->hx;
                ny = (oy + dy * t - b->y) / b->hx;
            }
        } else if (b->angle != 0.0f) {
            /* caja girada: rayo al espacio local, AABB local, normal de
             * vuelta al mundo (la rotación conserva distancias: t vale) */
            float c = cosf(b->angle), s = sinf(b->angle);
            float mx = ox - b->x, my = oy - b->y;
            float lox = c * mx + s * my, loy = -s * mx + c * my;
            float ldx = c * dx + s * dy, ldy = -s * dx + c * dy;
            float lnx, lny;
            ok = ray_box(lox, loy, ldx, ldy, 0.0f, 0.0f, b->hx, b->hy, &t,
                         &lnx, &lny);
            if (ok) {
                nx = c * lnx - s * lny;
                ny = s * lnx + c * lny;
            }
        } else {
            ok = ray_box(ox, oy, dx, dy, b->x, b->y, b->hx, b->hy, &t, &nx,
                         &ny);
        }
        if (!ok || t >= best) continue;
        best = t;
        id = b->id;
        bnx = nx;
        bny = ny;
    }
    if (hit && id) {
        hit->bodyId = id;
        hit->x = ox + dx * best;
        hit->y = oy + dy * best;
        hit->nx = bnx;
        hit->ny = bny;
        hit->dist = best;
    }
    return id;
}
