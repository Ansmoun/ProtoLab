/* fps_combat.c — B-F2: armas hitscan (núcleo headless, determinista)
 *
 * Pistola/rifle/SMG/sniper hitscan con spread por movimiento/aire, patrón
 * de retroceso con recuperación, recarga, cambio de arma y cuchillo melee.
 * El spread usa un LCG propio: mismo estado + misma entrada → mismos bytes.
 */
#include "fps_core.h"
#include "../stubs/fps_collide3d_stub.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define PI 3.14159265f

/* ---- definiciones de armas (referencia CS 1.6 adaptada a metros/radianes) */
static const FpsWeaponDef k_defs[FPS_W_COUNT] = {
    [FPS_W_PISTOLA] = {
        "PISTOLA", 34.0f, 5.0f, 0.006f, 0.030f, 0.050f, 2.2f, 12, 100,
        100.0f, false, false, 60.0f, 0.6f, 8.0f,
        3, { { 0.010f, 0.000f }, { 0.012f, 0.004f }, { 0.014f, -0.004f } },
        0.9f
    },
    [FPS_W_RIFLE] = {
        "RIFLE", 36.0f, 10.0f, 0.008f, 0.060f, 0.090f, 2.5f, 30, 90,
        100.0f, true, false, 55.0f, 0.5f, 7.0f,
        12, { { 0.010f, 0.000f }, { 0.012f, 0.004f }, { 0.014f, -0.004f },
              { 0.016f, 0.006f }, { 0.018f, -0.006f }, { 0.020f, 0.008f },
              { 0.006f, -0.014f }, { 0.004f, 0.016f }, { 0.004f, -0.016f },
              { 0.006f, 0.018f }, { 0.008f, -0.018f }, { 0.008f, 0.016f } },
        1.1f
    },
    [FPS_W_SMG] = {
        "SMG", 26.0f, 12.5f, 0.010f, 0.040f, 0.070f, 2.6f, 30, 120,
        110.0f, true, false, 60.0f, 0.7f, 9.0f,
        8, { { 0.006f, 0.000f }, { 0.007f, 0.004f }, { 0.008f, -0.004f },
             { 0.009f, 0.010f }, { 0.009f, -0.012f }, { 0.010f, 0.012f },
             { 0.010f, -0.012f }, { 0.011f, 0.010f } },
        1.3f
    },
    [FPS_W_SNIPER] = {
        "SNIPER", 115.0f, 0.8f, 0.002f, 0.150f, 0.200f, 3.6f, 10, 30,
        150.0f, false, false, 18.0f, 0.05f, 4.0f,
        1, { { 0.030f, 0.000f } },
        0.6f
    },
    [FPS_W_ESCOPETA] = {
        "ESCOPETA", 12.0f, 1.1f, 0.045f, 0.020f, 0.040f, 3.5f, 8, 32,
        45.0f, false, false, 70.0f, 0.85f, 6.0f,
        2, { { 0.045f, 0.004f }, { 0.050f, -0.006f } },
        0.8f,
        8 /* perdigones */
    },
    [FPS_W_LMG] = {
        "LMG", 30.0f, 12.5f, 0.012f, 0.070f, 0.100f, 5.0f, 100, 200,
        100.0f, true, false, 60.0f, 0.75f, 5.0f,
        10, { { 0.012f, 0.002f }, { 0.014f, -0.006f }, { 0.016f, 0.010f },
              { 0.018f, -0.012f }, { 0.020f, 0.014f }, { 0.020f, -0.014f },
              { 0.022f, 0.016f }, { 0.022f, -0.016f }, { 0.024f, 0.014f },
              { 0.024f, -0.014f } },
        1.4f
    },
    [FPS_W_CUCHILLO] = {
        "CUCHILLO", 55.0f, 2.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0,
        2.2f, false, true, 75.0f, 1.0f, 0.0f,
        1, { { 0.004f, 0.000f } },
        1.0f
    },
};

const FpsWeaponDef *fps_weapon_def(int id) {
    if (id < 0 || id >= FPS_W_COUNT) return NULL;
    return &k_defs[id];
}

void fps_weapons_init(FpsCombat *c) {
    memset(c, 0, sizeof *c);
    c->actual = FPS_W_PISTOLA;
    c->rng = 0x9E3779B9u;   /* semilla fija: determinismo */
    for (int i = 0; i < FPS_W_COUNT; i++) {
        c->armas[i].municion = k_defs[i].cargador;
        c->armas[i].reserva = k_defs[i].reserva_max;
    }
}

void fps_rango_init(FpsRango *r) {
    r->count = 4;
    r->n_estaticos = 4;
    r->rng_bots = 0x1234567u;   /* semilla fija: jitter de bots determinista */
    /* galería: 4 blancos a distintas distancias/alturas */
    r->targets[0] = (FpsTarget){ 0, 1.2f, -10, 0.4f, 1.2f, 0.4f, 100, true };
    r->targets[1] = (FpsTarget){ -3, 1.2f, -20, 0.4f, 1.2f, 0.4f, 100, true };
    r->targets[2] = (FpsTarget){  3, 1.2f, -20, 0.4f, 1.2f, 0.4f, 100, true };
    r->targets[3] = (FpsTarget){  0, 1.2f, -35, 0.4f, 1.2f, 0.4f, 100, true };
}

/* LCG determinista (Numerical Recipes) */
static uint32_t rng_next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}
static float rng_uniform(uint32_t *s) {  /* [0,1) */
    return (float)(rng_next(s) >> 8) * (1.0f / 16777216.0f);
}

float fps_spread_total(const FpsCombat *c, const FpsPlayer *p) {
    const FpsWeaponDef *d = fps_weapon_def(c->actual);
    if (!d || d->melee) return 0.0f;
    float v = sqrtf(p->vx * p->vx + p->vz * p->vz);
    float sp = d->spread_base + d->spread_move * (v / FPS_SPRINT_SPEED);
    if (!p->grounded) sp += d->spread_air;
    /* B-F17: agachado dispara más fino (estilo CS), solo en el suelo */
    if (p->crouching && p->grounded) sp *= 0.6f;
    /* ADS (B-F3): el cono se cierra con la transición */
    float mult = 1.0f + (d->ads_spread - 1.0f) * c->ads_progress;
    return sp * mult;
}

static void forward_vector(const FpsPlayer *p, float *fx, float *fy, float *fz) {
    float cp = cosf(p->pitch);
    *fx = -sinf(p->yaw) * cp;
    *fy = sinf(p->pitch);
    *fz = -cosf(p->yaw) * cp;
}

static FpsHitEvent disparar(FpsCombat *c, FpsPlayer *p, const FpsMap *map,
                            FpsRango *rango, FpsStats *st) {
    const FpsWeaponDef *d = fps_weapon_def(c->actual);
    FpsWeapon *w = &c->armas[c->actual];
    FpsHitEvent ev = { false, false, { 0, 0, 0 }, { 0, 0, 0 }, -1, 0.0f };

    /* origen: ojos desplazados por lean (B-F8: disparar desde cover) */
    float lean_x = cosf(p->yaw) * FPS_LEAN_DIST * p->lean;
    float lean_z = -sinf(p->yaw) * FPS_LEAN_DIST * p->lean;
    float o[3] = { p->x + lean_x, p->y + p->eye, p->z + lean_z };
    float fx, fy, fz;
    forward_vector(p, &fx, &fy, &fz);

    if (d->melee) {
        /* cuchillo: cono de 2.2 m y 45°; primero blancos, luego pared */
        float mejor_t = 1e9f;
        int mejor_id = -1;
        for (int i = 0; i < rango->count; i++) {
            FpsTarget *tg = &rango->targets[i];
            if (!tg->vivo) continue;
            float dx = tg->x - o[0], dy = (tg->y) - o[1], dz = tg->z - o[2];
            float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            if (dist > d->alcance + 1.0f) continue;
            float dot = (dx * fx + dy * fy + dz * fz) / (dist > 1e-6f ? dist : 1.0f);
            if (dot < 0.7071f) continue;   /* ~45 grados */
            if (dist < mejor_t) { mejor_t = dist; mejor_id = i; }
        }
        ev.golpe = true;
        if (mejor_id >= 0) {
            FpsTarget *tg = &rango->targets[mejor_id];
            tg->hp -= (int)d->dano;
            if (tg->hp <= 0 && tg->vivo) { tg->vivo = false; if (st) st->kills++; }
            ev.blanco = true;
            ev.blanco_id = mejor_id;
            ev.dano = d->dano;
            ev.punto[0] = tg->x; ev.punto[1] = tg->y; ev.punto[2] = tg->z;
        } else {
            FpsRayHit rh = fps_stub_raycast(map, o, (float[3]){ fx, fy, fz },
                                            d->alcance);
            if (rh.golpe) {
                for (int a = 0; a < 3; a++) {
                    ev.punto[a] = rh.punto[a];
                    ev.normal[a] = rh.normal[a];
                }
            }
        }
    } else {
        /* hitscan con spread cónico determinista; B-F7: la escopeta dispara
         * varios perdigones, cada uno con su muestra del LCG */
        int n_pellets = d->perdigones > 0 ? d->perdigones : 1;
        float dano_total = 0.0f;
        bool blanco_alguno = false;
        float punto_cercano[3] = { 0, 0, 0 };
        float mejor_t_ev = 1e9f;
        bool punto_valido = false;
        int blanco_id = -1;
        /* base ortonormal del plano perpendicular al forward (constante) */
        float ux, uy, uz, vx2, vy2, vz2;
        if (fabsf(fy) < 0.99f) {
            ux = -fz; uy = 0.0f; uz = fx;   /* f × up(0,1,0), normalizado */
            float l = sqrtf(ux * ux + uz * uz);
            ux /= l; uz /= l;
            vx2 = uy * fz - uz * fy;         /* u × f */
            vy2 = uz * fx - ux * fz;
            vz2 = ux * fy - uy * fx;
        } else {
            ux = 1.0f; uy = 0.0f; uz = 0.0f;
            vx2 = 0.0f; vy2 = 0.0f; vz2 = 1.0f;
        }
        for (int pel = 0; pel < n_pellets; pel++) {
            float spread = fps_spread_total(c, p);
            float r = spread * sqrtf(rng_uniform(&c->rng));
            float th = 2.0f * PI * rng_uniform(&c->rng);
            float dir[3] = {
                fx + ux * (r * cosf(th)) + vx2 * (r * sinf(th)),
                fy + uy * (r * cosf(th)) + vy2 * (r * sinf(th)),
                fz + uz * (r * cosf(th)) + vz2 * (r * sinf(th))
            };
            float l = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
            dir[0] /= l; dir[1] /= l; dir[2] /= l;

            FpsRayHit rh = fps_stub_raycast(map, o, dir, d->alcance);

            /* blancos: slab test propio sobre su AABB */
            float mejor_t = rh.golpe ? rh.t : d->alcance;
            int mejor_id = -1;
            float mejor_n[3] = { 0, 0, 0 };
            if (rh.golpe) memcpy(mejor_n, rh.normal, sizeof mejor_n);
            for (int i = 0; i < rango->count; i++) {
                const FpsTarget *tg = &rango->targets[i];
                if (!tg->vivo) continue;
                FpsBox b = { tg->x, tg->y, tg->z, tg->hx, tg->hy, tg->hz };
                float t, n[3];
                if (fps_stub_ray_aabb(o, dir, &b, mejor_t, &t, n) && t < mejor_t) {
                    mejor_t = t; mejor_id = i;
                    memcpy(mejor_n, n, sizeof n);
                }
            }
            if (mejor_id >= 0) {
                FpsTarget *tg = &rango->targets[mejor_id];
                tg->hp -= (int)d->dano;
                dano_total += d->dano;
                if (tg->hp <= 0 && tg->vivo) { tg->vivo = false; if (st) st->kills++; }
                blanco_alguno = true;
                if (blanco_id < 0) blanco_id = mejor_id;
            }
            float t_ev = (mejor_id >= 0 || rh.golpe) ? mejor_t : -1.0f;
            if (t_ev >= 0.0f && t_ev < mejor_t_ev) {
                mejor_t_ev = t_ev;
                float pto[3] = { o[0] + dir[0] * mejor_t,
                                 o[1] + dir[1] * mejor_t,
                                 o[2] + dir[2] * mejor_t };
                memcpy(punto_cercano, pto, sizeof pto);
                memcpy(ev.normal, mejor_n, sizeof ev.normal);
                punto_valido = true;
            }
        }
        ev.golpe = true;
        ev.blanco = blanco_alguno;
        ev.blanco_id = blanco_id;
        ev.dano = dano_total;
        if (punto_valido)
            memcpy(ev.punto, punto_cercano, sizeof ev.punto);
    }

    /* retroceso: patrón por bala con recuperación */
    int paso = w->paso_patron < d->patron_n ? w->paso_patron : d->patron_n - 1;
    p->pitch += d->patron[paso][0];
    p->yaw   += d->patron[paso][1];
    if (p->pitch > 1.5533f) p->pitch = 1.5533f;
    w->rec_pitch += d->patron[paso][0];
    w->rec_yaw   += d->patron[paso][1];
    w->paso_patron++;
    w->cooldown = 1.0f / d->cadencia;
    return ev;
}

FpsHitEvent fps_combat_update(FpsCombat *c, FpsPlayer *p, const FpsMap *map,
                              FpsRango *rango, FpsStats *st,
                              const FpsInput *in, float dt) {
    FpsHitEvent ev = { false, false, { 0, 0, 0 }, { 0, 0, 0 }, -1, 0.0f };
    const FpsWeaponDef *d = fps_weapon_def(c->actual);
    FpsWeapon *w = &c->armas[c->actual];

    /* cambio de arma (cancela recarga del anterior; estado por arma) */
    if (in->cambiar_arma && in->quiero_arma >= 0 &&
        in->quiero_arma < FPS_W_COUNT && in->quiero_arma != c->actual) {
        c->actual = in->quiero_arma;
        d = fps_weapon_def(c->actual);
        w = &c->armas[c->actual];
        w->recargando = 0.0f;
        w->cooldown = 0.35f;             /* tiempo de sacar el arma */
        w->paso_patron = 0;
    }

    /* recuperación de vista por retroceso */
    if (w->rec_pitch > 0.0f || w->rec_yaw != 0.0f) {
        float rp = d->rec_recup * dt;
        if (w->rec_pitch > rp) { p->pitch -= rp; w->rec_pitch -= rp; }
        else { p->pitch -= w->rec_pitch; w->rec_pitch = 0.0f; }
        if (w->rec_yaw > rp) { p->yaw -= rp; w->rec_yaw -= rp; }
        else if (w->rec_yaw < -rp) { p->yaw += rp; w->rec_yaw += rp; }
        else { p->yaw -= w->rec_yaw; w->rec_yaw = 0.0f; }
    }

    /* ADS (B-F3): transición 0..1 a velocidad del arma */
    if (in->ads) c->ads_progress += d->ads_vel * dt;
    else c->ads_progress -= d->ads_vel * dt;
    if (c->ads_progress > 1.0f) c->ads_progress = 1.0f;
    if (c->ads_progress < 0.0f) c->ads_progress = 0.0f;

    /* cooldown y recarga */
    if (w->cooldown > 0.0f) w->cooldown -= dt;
    if (w->recargando > 0.0f) {
        w->recargando -= dt;
        if (w->recargando <= 0.0f) {
            int necesita = d->cargador - w->municion;
            int tomar = necesita < w->reserva ? necesita : w->reserva;
            w->municion += tomar;
            w->reserva -= tomar;
            w->recargando = 0.0f;
            w->paso_patron = 0;
        }
    } else if (in->reload && w->reserva > 0 &&
               w->municion < d->cargador && !d->melee) {
        w->recargando = d->recarga;
    }

    /* disparo */
    bool edge = in->fire && !c->fire_prev;
    bool puede = !d->melee
        ? (w->recargando <= 0.0f && w->cooldown <= 0.0f && w->municion > 0)
        : (w->cooldown <= 0.0f);
    if (in->fire && puede && (d->automatica || edge)) {
        if (d->melee || w->municion > 0) {
            if (!d->melee) w->municion--;
            ev = disparar(c, p, map, rango, st);
        }
    }
    if (w->cooldown <= 0.0f && !in->fire) w->paso_patron = 0;

    c->fire_prev = in->fire;
    c->reload_prev = in->reload;
    return ev;
}
