/* fps_grenade.c — B-F6: granadas (núcleo headless, determinista)
 *
 * Arco balístico con gravedad del jugador, rebote AABB eje por eje con
 * restitución, mecha fija y daño por área con caída lineal sobre blancos
 * y jugador (la armadura absorbe 50%, como el daño de caída).
 * STUB: espera gphys-3D (proyectiles balísticos del módulo, pedido por
 * buzón); mientras llega, la integración vive aquí.
 */
#include "fps_core.h"

#include <math.h>
#include <string.h>

#define GRAVITY 19.6f
#define SPEED_LANZAMIENTO 16.0f
#define IMPULSE_VERTICAL 4.0f

/* distancia de un punto a un AABB (0 dentro) */
static float dist_point_aabb(float px, float py, float pz, const FpsBox *b) {
    float dx = fmaxf(b->x - b->hx - px, fmaxf(px - (b->x + b->hx), 0.0f));
    float dy = fmaxf(b->y - b->hy - py, fmaxf(py - (b->y + b->hy), 0.0f));
    float dz = fmaxf(b->z - b->hz - pz, fmaxf(pz - (b->z + b->hz), 0.0f));
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* resuelve la esfera contra un AABB en el eje indicado; devuelve la
 * velocidad reflexionada en ese eje (o la misma si no tocó). Los otros
 * dos ejes deben estar estrictamente dentro del AABB expandido: así una
 * granada apoyada sobre una cara no se "resuelve" contra las laterales. */
static float bounce_axis(const FpsBox *b, float *v, char axis, float x,
                        float y, float z, float r, float *fx, float *fy,
                        float *fz) {
    float dx = fabsf(x - b->x) - (b->hx + r);
    float dy = fabsf(y - b->y) - (b->hy + r);
    float dz = fabsf(z - b->z) - (b->hz + r);
    if (axis == 'x') {
        if (!(dx <= 0.0f && dy < 0.0f && dz < 0.0f)) return *v;
        *fx = (x < b->x) ? b->x - b->hx - r : b->x + b->hx + r;
        return -*v * FPS_GRENADE_BOUNCE;
    }
    if (axis == 'y') {
        if (!(dy <= 0.0f && dx < 0.0f && dz < 0.0f)) return *v;
        *fy = (y < b->y) ? b->y - b->hy - r : b->y + b->hy + r;
        return -*v * FPS_GRENADE_BOUNCE;
    }
    if (!(dz <= 0.0f && dx < 0.0f && dy < 0.0f)) return *v;
    *fz = (z < b->z) ? b->z - b->hz - r : b->z + b->hz + r;
    return -*v * FPS_GRENADE_BOUNCE;
}

void fps_grenades_init(FpsGrenades *gs) {
    memset(gs, 0, sizeof *gs);
    gs->reserve = FPS_GRENADE_RESERVE;
}

bool fps_grenade_launch(FpsGrenades *gs, const FpsPlayer *p) {
    if (gs->reserve <= 0 || gs->cd > 0.0f) return false;
    FpsGrenade *slot = NULL;
    for (int i = 0; i < FPS_MAX_GRENADES; i++) {
        if (!gs->g[i].active) { slot = &gs->g[i]; break; }
    }
    if (!slot) return false;
    float cp = cosf(p->pitch);
    float dx = -sinf(p->yaw) * cp;
    float dy = sinf(p->pitch);
    float dz = -cosf(p->yaw) * cp;
    slot->active = true;
    slot->x = p->x + dx * 0.3f;
    slot->y = p->y + p->eye + dy * 0.3f;
    slot->z = p->z + dz * 0.3f;
    slot->vx = dx * SPEED_LANZAMIENTO + p->vx * 0.5f;
    slot->vy = dy * SPEED_LANZAMIENTO + IMPULSE_VERTICAL + p->vy * 0.5f;
    slot->vz = dz * SPEED_LANZAMIENTO + p->vz * 0.5f;
    slot->fuse = FPS_GRENADE_FUSE;
    gs->count++;
    gs->reserve--;
    gs->cd = FPS_GRENADE_CD;
    return true;
}

static void explotar(FpsGrenades *gs, const FpsGrenade *g,
                     FpsTargetSet *target_set, FpsStats *st, const FpsPlayer *p,
                     float *damage_player) {
    gs->exploded = true;
    gs->boom[0] = g->x;
    gs->boom[1] = g->y;
    gs->boom[2] = g->z;
    /* blancos: distancia del centro de la explosión al AABB */
    for (int i = 0; i < target_set->count; i++) {
        FpsTarget *t = &target_set->targets[i];
        if (!t->alive) continue;
        FpsBox box = { t->x, t->y, t->z, t->hx, t->hy, t->hz };
        float d = dist_point_aabb(g->x, g->y, g->z, &box);
        if (d >= FPS_GRENADE_RADIUS) continue;
        int damage = (int)(FPS_GRENADE_DAMAGE * (1.0f - d / FPS_GRENADE_RADIUS));
        t->hp -= damage;
        if (t->hp <= 0) {
            t->hp = 0;
            t->alive = false;
            if (st && st->alive) st->kills++;
        }
    }
    /* jugador: centro del cuerpo */
    if (st && st->alive) {
        float cx = p->x, cy = p->y + p->height * 0.5f, cz = p->z;
        float d = sqrtf((g->x - cx) * (g->x - cx) + (g->y - cy) * (g->y - cy) +
                        (g->z - cz) * (g->z - cz));
        if (d < FPS_GRENADE_RADIUS && st->invulnerability_time <= 0.0f) {
            float damage = FPS_GRENADE_DAMAGE * (1.0f - d / FPS_GRENADE_RADIUS);
            int absorbe = (int)(damage * 0.5f);
            if (absorbe > st->armor) absorbe = st->armor;
            st->armor -= absorbe;
            *damage_player = damage - (float)absorbe;
            st->health -= (int)(damage - (float)absorbe);
            if (st->health <= 0) { st->health = 0; st->alive = false; }
        }
    }
}

float fps_grenades_update(FpsGrenades *gs, const FpsMap *map,
                          FpsTargetSet *target_set, FpsStats *st, const FpsPlayer *p,
                          float dt) {
    float damage_player = 0.0f;
    gs->exploded = false;
    if (gs->cd > 0.0f) gs->cd -= dt;
    float r = FPS_GRENADE_RADIUS_PHYSICAL;
    for (int i = 0; i < FPS_MAX_GRENADES; i++) {
        FpsGrenade *g = &gs->g[i];
        if (!g->active) continue;
        g->fuse -= dt;
        if (g->fuse <= 0.0f) {
            explotar(gs, g, target_set, st, p, &damage_player);
            g->active = false;
            gs->count--;
            continue;
        }
        g->vy -= GRAVITY * dt;
        /* integración eje por eje con rebote (mismo patrón que el jugador) */
        g->x += g->vx * dt;
        { float v0 = g->vx;
          for (int b = 0; b < map->count; b++)
              g->vx = bounce_axis(&map->boxes[b], &g->vx, 'x', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vx < 0.0f && fabsf(g->vx) > 0.2f) gs->pending_bounces++; }
        g->y += g->vy * dt;
        { float v0 = g->vy;
          for (int b = 0; b < map->count; b++)
              g->vy = bounce_axis(&map->boxes[b], &g->vy, 'y', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vy < 0.0f && fabsf(g->vy) > 0.2f) gs->pending_bounces++; }
        g->z += g->vz * dt;
        { float v0 = g->vz;
          for (int b = 0; b < map->count; b++)
              g->vz = bounce_axis(&map->boxes[b], &g->vz, 'z', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vz < 0.0f && fabsf(g->vz) > 0.2f) gs->pending_bounces++; }
        /* reposo: rebotes residuales bajo umbral se apagan */
        if (fabsf(g->vx) < 0.05f) g->vx = 0.0f;
        if (fabsf(g->vz) < 0.05f) g->vz = 0.0f;
    }
    return damage_player;
}
