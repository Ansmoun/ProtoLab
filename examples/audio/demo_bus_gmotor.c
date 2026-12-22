/* demo_bus_gmotor.c — A1 del manifiesto: audio × gmotor, buses con
 * volumen por grupo y mute independiente EN VIVO.
 *
 * Un bucle gmotor determinista (dt del host, 120 frames) con dos voces
 * (MUSIC y SFX). Dentro del update: frame 30 baja el MASTER a 0.5
 * (volumen por grupo: baja TODO), frame 60 mutea SOLO SFX (mute
 * independiente: MUSIC sigue), frame 90 lo desmutea. El render captura
 * el gain efectivo de ambas voces cada frame. Sale 0 solo si todas las
 * expectativas se cumplen. Compuesta SOLO por APIs públicas de ambos
 * módulos. */
#include "rla.h"
#include "gmotor.h"

#include <stdio.h>
#include <string.h>

#define FRAMES 120

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct {
    int   frame;
    int   v_music, v_sfx;
    float g_music[FRAMES], g_sfx[FRAMES];   /* gain efectivo capturado */
} Mundo;

static void update(GMotor* m, double dt, void* ud)
{
    (void)m;
    Mundo* w = (Mundo*)ud;
    w->frame++;
    if (w->frame == 30) RLA_SetBusVolume(RLA_BUS_MASTER, 0.5f);
    if (w->frame == 60) RLA_BusMute(RLA_BUS_SFX, 1);
    if (w->frame == 90) RLA_BusMute(RLA_BUS_SFX, 0);
    RLA_Tick((float)dt);
}

static void render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)alpha;
    Mundo* w = (Mundo*)ud;
    if (w->frame < 1 || w->frame > FRAMES) return;
    RLA_Eff em, es;
    RLA_GetEffective(w->v_music, &em);
    RLA_GetEffective(w->v_sfx, &es);
    w->g_music[w->frame - 1] = em.gain;
    w->g_sfx[w->frame - 1]   = es.gain;
}

int main(void)
{
    printf("== audio × gmotor: buses con volumen por grupo y mute independiente ==\n");

    RLA_Init(32);
    Mundo w;
    memset(&w, 0, sizeof w);
    w.v_music = RLA_Play(RLA_BUS_MUSIC, 5, 1, 1.0f);
    w.v_sfx   = RLA_Play(RLA_BUS_SFX,   5, 1, 1.0f);
    CHECK(w.v_music >= 0 && w.v_sfx >= 0, "voces MUSIC y SFX creadas");
    CHECK(RLA_GetBusRoute(RLA_BUS_MUSIC) == RLA_BUS_MASTER &&
          RLA_GetBusRoute(RLA_BUS_SFX) == RLA_BUS_MASTER,
          "ambas cuelgan de MASTER (ruta por defecto)");

    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = update;
    cbs.render = render;
    GMotor m;
    CHECK(GM_Init(&m, &cfg, &cbs, &w) == GM_OK, "GM_Init");

    const double dt = 1.0 / 60.0;
    for (int i = 0; i < FRAMES; i++) {
        GM_Tick(&m, dt);
        GM_Draw(&m);
    }

    CHECK(m.stats.ticks == FRAMES, "ticks = 120");
    CHECK(m.stats.updates == FRAMES - 1, "updates = 119 (primer dt anulado)");
    CHECK(m.stats.draws == FRAMES, "draws = 120");

    /* f001..f029: todo a volumen pleno */
    CHECK(w.g_music[0] == 1.0f && w.g_sfx[0] == 1.0f, "f001: ambas a 1.0");
    CHECK(w.g_music[28] == 1.0f && w.g_sfx[28] == 1.0f, "f029: aún a 1.0");
    /* f030..f059: MASTER 0.5 — volumen por GRUPO, baja todo */
    CHECK(w.g_music[29] == 0.5f && w.g_sfx[29] == 0.5f,
          "f030: MASTER 0.5 baja a ambas (dentro del update)");
    CHECK(w.g_music[58] == 0.5f && w.g_sfx[58] == 0.5f, "f059: persiste 0.5");
    /* f060..f089: mute SOLO de SFX — mute independiente (criterio A1) */
    CHECK(w.g_music[59] == 0.5f && w.g_sfx[59] == 0.0f,
          "f060: mute SFX la silencia y MUSIC sigue a 0.5");
    CHECK(w.g_music[88] == 0.5f && w.g_sfx[88] == 0.0f, "f089: persiste");
    /* f090..f119: desmute — recuperación EXACTA */
    CHECK(w.g_music[89] == 0.5f && w.g_sfx[89] == 0.5f,
          "f090: SFX desmuteada recupera EXACTO 0.5");
    CHECK(w.g_music[FRAMES - 2] == 0.5f && w.g_sfx[FRAMES - 2] == 0.5f,
          "f119: estado final estable");

    /* gemelos: el guion completo es reproducible bit a bit */
    {
        static float ca[2][FRAMES], cb[2][FRAMES];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int g = 0; g < 2; g++) {
            RLA_Shutdown();
            RLA_Init(32);
            Mundo t;
            memset(&t, 0, sizeof t);
            t.v_music = RLA_Play(RLA_BUS_MUSIC, 5, 1, 1.0f);
            t.v_sfx   = RLA_Play(RLA_BUS_SFX,   5, 1, 1.0f);
            GMotor mm;
            GMCbs c2;
            memset(&c2, 0, sizeof c2);
            c2.update = update;
            c2.render = render;
            GM_Init(&mm, &cfg, &c2, &t);
            for (int i = 0; i < FRAMES; i++) {
                GM_Tick(&mm, dt);
                GM_Draw(&mm);
            }
            memcpy(g ? cb : ca, t.g_music, FRAMES * sizeof(float));
            memcpy((g ? cb : ca) + 1, t.g_sfx, FRAMES * sizeof(float));
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        CHECK(ig, "mundos gemelos idénticos (memcmp)");
        if (!ig)
            printf("  A f30={%.9g,%.9g} f60={%.9g,%.9g} | B f30={%.9g,%.9g} f60={%.9g,%.9g}\n",
                   ca[0][29], ca[1][29], ca[0][59], ca[1][59],
                   cb[0][29], cb[1][29], cb[0][59], cb[1][59]);
    }

    RLA_Shutdown();
    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("DEMO_OK\n");
    return g_fail ? 1 : 0;
}
