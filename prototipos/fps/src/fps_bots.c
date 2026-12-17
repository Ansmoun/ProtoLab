/*
 * fps_bots.c — STUB: espera integración de modulos/ia (steering 3D FPS).
 *
 * Pedido de capacidad enviado por el buzón al COORD (B-F11, 2026-12-16):
 * modulos/ia existe pero su núcleo es steering en plano 2D (perseguir/huir/
 * errar); el FPS necesita bots con percepción por línea de vista y disparo
 * hitscan contra el jugador. Mientras se decide, bot mínimo determinista:
 * patrulla waypoints sin línea de vista; con vista y a < 22 m persigue y
 * dispara cada 1.1 s (daño 10, armadura absorbe 50% como la granada).
 * Los bots viven como FpsTarget en el rango (targets[n_estaticos..count)):
 * el hitscan del jugador, los kills y el daño de granada los alcanzan gratis.
 */
#include "fps_bots_stub.h"
#include "fps_collide3d_stub.h"
#include <math.h>
#include <string.h>

#define FPS_BOT_SPEED_CHASE 3.4f
#define FPS_BOT_SPEED_PATROL 2.2f
#define FPS_BOT_VIEW_DIST   22.0f
#define FPS_BOT_STOP_DIST    5.0f
#define FPS_BOT_CADENCIA     1.1f
#define FPS_BOT_DANO        10.0f
#define FPS_BOT_SPREAD       0.05f

static const float k_waypoints[4][2] = {
    { -15.0f, -15.0f }, { 15.0f, -15.0f }, { 15.0f, 15.0f }, { -15.0f, 15.0f }
};

static uint32_t rng_next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}
static float rng_uniform(uint32_t *s) {
    return (float)(rng_next(s) >> 8) * (1.0f / 16777216.0f);
}

/* estado de IA por bot, indexado igual que targets[n_estaticos..count) */
typedef struct BotAI {
    float cooldown;
    int   wp;              /* waypoint actual de patrulla */
    float alerta;          /* B-F20: persigue sin LOS durante N s tras un dano */
    bool  veia;            /* ronda 3: reaccion al PRIMER avistamiento */
    float strafe_t;        /* ronda 3: fase del strafe en combate */
} BotAI;

static BotAI g_ai[FPS_MAX_BOTS];
static int   g_n_bots = 0;
static int   g_ultimo_disparo = -1;   /* B-F27: bot que disparo este paso */
static float g_mult = 1.0f;           /* ronda 3: dificultad por ronda */
static float g_reloj = 0.0f;          /* ronda 3: strafe determinista */

int fps_bots_spawn(FpsRango *r, int n) {
    for (int i = 0; i < n && r->count < FPS_MAX_TARGETS && g_n_bots < FPS_MAX_BOTS; i++) {
        FpsTarget *t = &r->targets[r->count];
        /* nacen en waypoints alternos, separados del jugador */
        float *wp = (float *)k_waypoints[(g_n_bots * 2 + 1) % 4];
        *t = (FpsTarget){ wp[0], 0.9f, wp[1], 0.35f, 0.9f, 0.35f, 60, true };
        memset(&g_ai[g_n_bots], 0, sizeof g_ai[g_n_bots]);
        g_ai[g_n_bots].wp = (g_n_bots * 2 + 2) % 4;
        g_ai[g_n_bots].cooldown = 0.35f + 0.15f * (float)g_n_bots;
        r->count++;
        g_n_bots++;
    }
    return g_n_bots;
}

int fps_bots_count(void) { return g_n_bots; }

void fps_bots_alerta(const FpsRango *r, int blanco_id) {
    if (blanco_id < r->n_estaticos || blanco_id >= r->count) return;
    int b = blanco_id - r->n_estaticos;
    if (b < 0 || b >= g_n_bots) return;
    if (r->targets[blanco_id].vivo) g_ai[b].alerta = 5.0f;
}

int fps_bots_ultimo_disparo(void) {
    int id = g_ultimo_disparo;
    g_ultimo_disparo = -1;
    return id;
}

bool fps_bots_alertado(const FpsRango *r, int blanco_id) {
    if (blanco_id < r->n_estaticos || blanco_id >= r->count) return false;
    int b = blanco_id - r->n_estaticos;
    if (b < 0 || b >= g_n_bots) return false;
    return g_ai[b].alerta > 0.0f;
}

void fps_bots_reset(void) { g_n_bots = 0; g_ultimo_disparo = -1; }

/* ronda 3 (feedback admin "la IA no opone resistencia"): dificultad por
 * ronda — escala velocidad de persecución y cadencia de disparo */
void fps_bots_dificultad(float mult) {
    if (mult < 0.5f) mult = 0.5f;
    if (mult > 1.6f) mult = 1.6f;
    g_mult = mult;
}

/* ronda 3: OÍDO — un disparo/explosión en (x,z) alerta a los bots del
 * radio (persiguen la posición aunque no tengan vista) */
void fps_bots_ruido(const FpsRango *r, float x, float z, float radio) {
    for (int i = 0; i < g_n_bots; i++) {
        const FpsTarget *t = &r->targets[r->n_estaticos + i];
        if (!t->vivo) continue;
        float dx = t->x - x, dz = t->z - z;
        if (dx * dx + dz * dz <= radio * radio) g_ai[i].alerta = 4.0f;
    }
}

/* ronda 3: rearme entre rondas (cooldowns, alerta y strafe a cero) */
void fps_bots_rearmar(const FpsRango *r) {
    (void)r;
    for (int i = 0; i < g_n_bots; i++) {
        g_ai[i].cooldown = 0.35f + 0.15f * (float)i;
        g_ai[i].alerta = 0.0f;
        g_ai[i].veia = false;
        g_ai[i].strafe_t = 0.0f;
    }
}

static bool aabb_libre(const FpsMap *map, float x, float z) {
    for (int i = 0; i < map->count; i++) {
        const FpsBox *b = &map->boxes[i];
        if (b->hy < 0.2f) continue;                    /* el suelo no estorba */
        if (fabsf(x - b->x) < b->hx + 0.35f &&
            b->y + b->hy > 0.2f && b->y - b->hy < 1.8f &&
            fabsf(z - b->z) < b->hz + 0.35f)
            return false;
    }
    return true;
}

static bool linea_vista(const FpsMap *map, const float a[3], const float b[3]) {
    float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
    float dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (dist < 1e-4f) return true;
    d[0] /= dist; d[1] /= dist; d[2] /= dist;
    FpsRayHit rh = fps_stub_raycast(map, a, d, dist);
    return !rh.golpe;
}

float fps_bots_update(FpsRango *r, const FpsMap *map, const FpsPlayer *p,
                      FpsStats *st, float dt) {
    float dano_total = 0.0f;
    float ojo_j[3] = { p->x, p->y + p->eye, p->z };
    g_reloj += dt;   /* strafe determinista (pasos fijos) */

    for (int i = 0; i < g_n_bots; i++) {
        FpsTarget *t = &r->targets[r->n_estaticos + i];
        BotAI *ai = &g_ai[i];
        if (!t->vivo) continue;

        float ojo_b[3] = { t->x, t->y + 0.7f, t->z };
        float dx = p->x - t->x, dz = p->z - t->z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (ai->alerta > 0.0f) ai->alerta -= dt;
        bool los = dist < FPS_BOT_VIEW_DIST && linea_vista(map, ojo_b, ojo_j);
        bool ve = los || ai->alerta > 0.0f;
        /* ronda 3: reacción humana al PRIMER avistamiento (no dispara
         * instantáneo al asomarte) */
        if (los && !ai->veia) {
            ai->veia = true;
            if (ai->cooldown < 0.30f) ai->cooldown = 0.30f;
        }
        if (!los && ai->alerta <= 0.0f) ai->veia = false;

        float mvx = 0.0f, mvz = 0.0f;
        if (ve) {
            if (dist > FPS_BOT_STOP_DIST) {
                mvx = dx / dist * FPS_BOT_SPEED_CHASE * g_mult * dt;
                mvz = dz / dist * FPS_BOT_SPEED_CHASE * g_mult * dt;
            } else {
                /* ronda 3: strafe perpendicular en el rango ideal (duelo,
                 * no blanco quieto); lado alterno por bot */
                float inv = dist > 0.1f ? 1.0f / dist : 0.0f;
                float perpx = -dz * inv, perpz = dx * inv;
                float s = (i % 2 == 0 ? 1.0f : -1.0f)
                          * sinf(g_reloj * 2.2f + 1.7f * (float)i);
                mvx = perpx * s * FPS_BOT_SPEED_CHASE * 0.6f * g_mult * dt;
                mvz = perpz * s * FPS_BOT_SPEED_CHASE * 0.6f * g_mult * dt;
            }
            ai->cooldown -= dt;
            if (ai->cooldown <= 0.0f) {
                ai->cooldown = FPS_BOT_CADENCIA / g_mult;
                g_ultimo_disparo = i + r->n_estaticos;   /* B-F27 */
                /* disparo con jitter determinista: slab test contra el jugador */
                float jx = (rng_uniform(&r->rng_bots) - 0.5f) * 2.0f * FPS_BOT_SPREAD * dist;
                float jz = (rng_uniform(&r->rng_bots) - 0.5f) * 2.0f * FPS_BOT_SPREAD * dist;
                float dir[3] = {
                    ojo_j[0] + jx - ojo_b[0],
                    ojo_j[1] - ojo_b[1],
                    ojo_j[2] + jz - ojo_b[2]
                };
                float dl = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
                if (dl > 1e-4f) {
                    dir[0] /= dl; dir[1] /= dl; dir[2] /= dl;
                    FpsBox pj = { p->x, p->y + p->height * 0.5f, p->z,
                                  0.35f, p->height * 0.5f, 0.35f };
                    float th, tn[3];
                    bool pega = fps_stub_ray_aabb(ojo_b, dir, &pj, dist + 1.0f,
                                                  &th, tn);
                    FpsRayHit pared = fps_stub_raycast(map, ojo_b, dir, dist + 1.0f);
                    if (pega && (!pared.golpe || th < pared.t)) {
                        int absorbe = (int)(FPS_BOT_DANO * 0.5f);
                        if (absorbe > st->armadura) absorbe = st->armadura;
                        st->armadura -= absorbe;
                        float aplicado = FPS_BOT_DANO - (float)absorbe;
                        dano_total += aplicado;
                        st->vida -= (int)aplicado;
                        if (st->vida <= 0) { st->vida = 0; st->viva = false; }
                    }
                }
            }
        } else {
            /* patrulla: hacia el waypoint actual; cambia al llegar */
            float wx = k_waypoints[ai->wp][0] - t->x;
            float wz = k_waypoints[ai->wp][1] - t->z;
            float dw = sqrtf(wx * wx + wz * wz);
            if (dw < 1.0f) {
                ai->wp = (ai->wp + 1) % 4;
            } else {
                mvx = wx / dw * FPS_BOT_SPEED_PATROL * dt;
                mvz = wz / dw * FPS_BOT_SPEED_PATROL * dt;
            }
        }

        /* mover con colisión eje por eje (revertir si el AABB choca) */
        if (mvx != 0.0f && aabb_libre(map, t->x + mvx, t->z)) t->x += mvx;
        if (mvz != 0.0f && aabb_libre(map, t->x, t->z + mvz)) t->z += mvz;
    }
    return dano_total;
}
