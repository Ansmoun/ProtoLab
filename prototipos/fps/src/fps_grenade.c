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

#define GRAVEDAD 19.6f
#define VELOCIDAD_LANZAMIENTO 16.0f
#define IMPULSO_VERTICAL 4.0f

/* distancia de un punto a un AABB (0 dentro) */
static float dist_punto_aabb(float px, float py, float pz, const FpsBox *b) {
    float dx = fmaxf(b->x - b->hx - px, fmaxf(px - (b->x + b->hx), 0.0f));
    float dy = fmaxf(b->y - b->hy - py, fmaxf(py - (b->y + b->hy), 0.0f));
    float dz = fmaxf(b->z - b->hz - pz, fmaxf(pz - (b->z + b->hz), 0.0f));
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* resuelve la esfera contra un AABB en el eje indicado; devuelve la
 * velocidad reflexionada en ese eje (o la misma si no tocó). Los otros
 * dos ejes deben estar estrictamente dentro del AABB expandido: así una
 * granada apoyada sobre una cara no se "resuelve" contra las laterales. */
static float rebote_eje(const FpsBox *b, float *v, char eje, float x,
                        float y, float z, float r, float *fx, float *fy,
                        float *fz) {
    float dx = fabsf(x - b->x) - (b->hx + r);
    float dy = fabsf(y - b->y) - (b->hy + r);
    float dz = fabsf(z - b->z) - (b->hz + r);
    if (eje == 'x') {
        if (!(dx <= 0.0f && dy < 0.0f && dz < 0.0f)) return *v;
        *fx = (x < b->x) ? b->x - b->hx - r : b->x + b->hx + r;
        return -*v * FPS_GRANADA_REBOTE;
    }
    if (eje == 'y') {
        if (!(dy <= 0.0f && dx < 0.0f && dz < 0.0f)) return *v;
        *fy = (y < b->y) ? b->y - b->hy - r : b->y + b->hy + r;
        return -*v * FPS_GRANADA_REBOTE;
    }
    if (!(dz <= 0.0f && dx < 0.0f && dy < 0.0f)) return *v;
    *fz = (z < b->z) ? b->z - b->hz - r : b->z + b->hz + r;
    return -*v * FPS_GRANADA_REBOTE;
}

void fps_granadas_init(FpsGranadas *gs) {
    memset(gs, 0, sizeof *gs);
    gs->reserva = FPS_GRANADA_RESERVA;
}

bool fps_granada_lanzar(FpsGranadas *gs, const FpsPlayer *p) {
    if (gs->reserva <= 0 || gs->cd > 0.0f) return false;
    FpsGranada *slot = NULL;
    for (int i = 0; i < FPS_MAX_GRANADAS; i++) {
        if (!gs->g[i].activa) { slot = &gs->g[i]; break; }
    }
    if (!slot) return false;
    float cp = cosf(p->pitch);
    float dx = -sinf(p->yaw) * cp;
    float dy = sinf(p->pitch);
    float dz = -cosf(p->yaw) * cp;
    slot->activa = true;
    slot->x = p->x + dx * 0.3f;
    slot->y = p->y + p->eye + dy * 0.3f;
    slot->z = p->z + dz * 0.3f;
    slot->vx = dx * VELOCIDAD_LANZAMIENTO + p->vx * 0.5f;
    slot->vy = dy * VELOCIDAD_LANZAMIENTO + IMPULSO_VERTICAL + p->vy * 0.5f;
    slot->vz = dz * VELOCIDAD_LANZAMIENTO + p->vz * 0.5f;
    slot->mecha = FPS_GRANADA_MECHA;
    gs->count++;
    gs->reserva--;
    gs->cd = FPS_GRANADA_CD;
    return true;
}

static void explotar(FpsGranadas *gs, const FpsGranada *g,
                     FpsRango *rango, FpsStats *st, const FpsPlayer *p,
                     float *dano_jugador) {
    gs->exploto = true;
    gs->boom[0] = g->x;
    gs->boom[1] = g->y;
    gs->boom[2] = g->z;
    /* blancos: distancia del centro de la explosión al AABB */
    for (int i = 0; i < rango->count; i++) {
        FpsTarget *t = &rango->targets[i];
        if (!t->vivo) continue;
        FpsBox caja = { t->x, t->y, t->z, t->hx, t->hy, t->hz };
        float d = dist_punto_aabb(g->x, g->y, g->z, &caja);
        if (d >= FPS_GRANADA_RADIO) continue;
        int dano = (int)(FPS_GRANADA_DANO * (1.0f - d / FPS_GRANADA_RADIO));
        t->hp -= dano;
        if (t->hp <= 0) {
            t->hp = 0;
            t->vivo = false;
            if (st && st->viva) st->kills++;
        }
    }
    /* jugador: centro del cuerpo */
    if (st && st->viva) {
        float cx = p->x, cy = p->y + p->height * 0.5f, cz = p->z;
        float d = sqrtf((g->x - cx) * (g->x - cx) + (g->y - cy) * (g->y - cy) +
                        (g->z - cz) * (g->z - cz));
        if (d < FPS_GRANADA_RADIO && st->invuln_t <= 0.0f) {
            float dano = FPS_GRANADA_DANO * (1.0f - d / FPS_GRANADA_RADIO);
            int absorbe = (int)(dano * 0.5f);
            if (absorbe > st->armadura) absorbe = st->armadura;
            st->armadura -= absorbe;
            *dano_jugador = dano - (float)absorbe;
            st->vida -= (int)(dano - (float)absorbe);
            if (st->vida <= 0) { st->vida = 0; st->viva = false; }
        }
    }
}

float fps_granadas_update(FpsGranadas *gs, const FpsMap *map,
                          FpsRango *rango, FpsStats *st, const FpsPlayer *p,
                          float dt) {
    float dano_jugador = 0.0f;
    gs->exploto = false;
    if (gs->cd > 0.0f) gs->cd -= dt;
    float r = FPS_GRANADA_RADIO_FISICO;
    for (int i = 0; i < FPS_MAX_GRANADAS; i++) {
        FpsGranada *g = &gs->g[i];
        if (!g->activa) continue;
        g->mecha -= dt;
        if (g->mecha <= 0.0f) {
            explotar(gs, g, rango, st, p, &dano_jugador);
            g->activa = false;
            gs->count--;
            continue;
        }
        g->vy -= GRAVEDAD * dt;
        /* integración eje por eje con rebote (mismo patrón que el jugador) */
        g->x += g->vx * dt;
        { float v0 = g->vx;
          for (int b = 0; b < map->count; b++)
              g->vx = rebote_eje(&map->boxes[b], &g->vx, 'x', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vx < 0.0f && fabsf(g->vx) > 0.2f) gs->rebotes_pend++; }
        g->y += g->vy * dt;
        { float v0 = g->vy;
          for (int b = 0; b < map->count; b++)
              g->vy = rebote_eje(&map->boxes[b], &g->vy, 'y', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vy < 0.0f && fabsf(g->vy) > 0.2f) gs->rebotes_pend++; }
        g->z += g->vz * dt;
        { float v0 = g->vz;
          for (int b = 0; b < map->count; b++)
              g->vz = rebote_eje(&map->boxes[b], &g->vz, 'z', g->x, g->y, g->z,
                                 r, &g->x, &g->y, &g->z);
          if (v0 * g->vz < 0.0f && fabsf(g->vz) > 0.2f) gs->rebotes_pend++; }
        /* reposo: rebotes residuales bajo umbral se apagan */
        if (fabsf(g->vx) < 0.05f) g->vx = 0.0f;
        if (fabsf(g->vz) < 0.05f) g->vz = 0.0f;
    }
    return dano_jugador;
}
