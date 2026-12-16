/* fps_collide3d_stub.c — STUB: espera gphys-3D (colisión AABB 3D + raycast 3D)
 *
 * Resolvedor AABB 3D eje por eje (X, Z, Y) con step-up para escalones.
 * Determinista: mismo estado + misma entrada → mismos bytes (float puro,
 * sin rand, sin relojes). Se sustituye por gphys cuando llegue la capacidad.
 */
#include <math.h>
#include "fps_collide3d_stub.h"

static bool aabb_overlap(const FpsBox *b, float cx, float cy, float cz,
                         float r, float h) {
    return (cx + r > b->x - b->hx) && (cx - r < b->x + b->hx) &&
           (cy + h > b->y - b->hy) && (cy < b->y + b->hy) &&
           (cz + r > b->z - b->hz) && (cz - r < b->z + b->hz);
}

bool fps_stub_resolve(FpsPlayer *p, const FpsMap *map, float dt) {
    const float r = FPS_PLAYER_RADIUS;
    const float h = p->height;
    bool grounded = false;

    /* --- eje X --- */
    p->x += p->vx * dt;
    for (int i = 0; i < map->count; i++) {
        const FpsBox *b = &map->boxes[i];
        if (!aabb_overlap(b, p->x, p->y, p->z, r, h)) continue;
        /* step-up: si el techo del obstáculo está a menos de un escalón y
         * hay sitio, subir en vez de bloquear */
        float top = b->y + b->hy;
        if (top - p->y <= FPS_STEP_HEIGHT && top - p->y > 0.0f) {
            bool libre = true;
            for (int j = 0; j < map->count; j++) {
                if (j == i) continue;
                if (aabb_overlap(&map->boxes[j], p->x, top, p->z, r, h)) {
                    libre = false;
                    break;
                }
            }
            if (libre) { p->y = top; continue; }
        }
        if (p->vx > 0.0f) p->x = b->x - b->hx - r;
        else if (p->vx < 0.0f) p->x = b->x + b->hx + r;
        p->vx = 0.0f;
    }

    /* --- eje Z (idéntico a X) --- */
    p->z += p->vz * dt;
    for (int i = 0; i < map->count; i++) {
        const FpsBox *b = &map->boxes[i];
        if (!aabb_overlap(b, p->x, p->y, p->z, r, h)) continue;
        float top = b->y + b->hy;
        if (top - p->y <= FPS_STEP_HEIGHT && top - p->y > 0.0f) {
            bool libre = true;
            for (int j = 0; j < map->count; j++) {
                if (j == i) continue;
                if (aabb_overlap(&map->boxes[j], p->x, top, p->z, r, h)) {
                    libre = false;
                    break;
                }
            }
            if (libre) { p->y = top; continue; }
        }
        if (p->vz > 0.0f) p->z = b->z - b->hz - r;
        else if (p->vz < 0.0f) p->z = b->z + b->hz + r;
        p->vz = 0.0f;
    }

    /* --- eje Y (gravedad ya integrada por el núcleo) --- */
    p->y += p->vy * dt;
    for (int i = 0; i < map->count; i++) {
        const FpsBox *b = &map->boxes[i];
        if (!aabb_overlap(b, p->x, p->y, p->z, r, h)) continue;
        if (p->vy <= 0.0f && p->y >= b->y + b->hy - 1.0f) {
            p->y = b->y + b->hy;   /* aterrizó encima */
            p->vy = 0.0f;
            grounded = true;
        } else if (p->vy > 0.0f) {
            p->y = b->y - b->hy - h; /* golpe de cabeza */
            p->vy = 0.0f;
        }
    }
    return grounded;
}

/* ---- STUB: espera gphys-3D — raycast 3D (slab method) ---------------- */

bool fps_stub_ray_aabb(const float orig[3], const float dir[3],
                     const FpsBox *b, float max_dist, float *t_out,
                     float n_out[3]) {
    float tmin = 0.0f, tmax = max_dist;
    int   eje_min = 0, signo = 0;
    const float *o = orig, *d = dir;
    const float *c = &b->x, *he = &b->hx;
    for (int a = 0; a < 3; a++) {
        if (fabsf(d[a]) < 1e-9f) {
            if (o[a] < c[a] - he[a] || o[a] > c[a] + he[a]) return false;
            continue;
        }
        float inv = 1.0f / d[a];
        float t1 = (c[a] - he[a] - o[a]) * inv;
        float t2 = (c[a] + he[a] - o[a]) * inv;
        float s = -1.0f;              /* normal mira al origen */
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; s = 1.0f; }
        if (t1 > tmin) { tmin = t1; eje_min = a; signo = (int)s; }
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    *t_out = tmin;
    for (int a = 0; a < 3; a++) n_out[a] = 0.0f;
    n_out[eje_min] = (float)signo;
    return true;
}

FpsRayHit fps_stub_raycast(const FpsMap *map, const float orig[3],
                           const float dir[3], float max_dist) {
    FpsRayHit h = { false, max_dist, { 0, 0, 0 }, { 0, 0, 0 }, -1 };
    for (int i = 0; i < map->count; i++) {
        float t, n[3];
        if (fps_stub_ray_aabb(orig, dir, &map->boxes[i], h.t, &t, n) && t < h.t) {
            h.golpe = true;
            h.t = t;
            h.box_id = i;
            for (int a = 0; a < 3; a++) {
                h.normal[a] = n[a];
                h.punto[a] = orig[a] + dir[a] * t;
            }
        }
    }
    return h;
}
