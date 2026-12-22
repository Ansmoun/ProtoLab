/* demo_geditor_gmotor.c — S4: geditor × gmotor, inspector EN VIVO.
 *
 * Un bucle gmotor determinista (180 ticks, dt = 1.0) mueve una entidad
 * "jugador" cuya velocidad y modo salen del INSPECTOR (geditor) cada
 * update: editar en runtime cambia el comportamiento del juego en el
 * tick siguiente; undo/redo del inspector también se ven en la
 * trayectoria. Con dt = 1.0 y velocidades enteras la trayectoria es
 * EXACTA (sin error de coma flotante). Compuesta SOLO por APIs públicas
 * de ambos módulos. Sale 0 solo si todas las expectativas se cumplen. */
#include "ged.h"
#include "gmotor.h"

#include <stdio.h>
#include <string.h>

#define FRAMES 180

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

enum { MODE_PATRULLA = 0, MODE_PERSEGUIR = 1 };
#define X_MAX 50.0f    /* muro derecho de la patrulla */
#define TARGET 200.0f  /* objetivo del modo perseguir */

typedef struct {
    int   frame;
    int   ent;
    float x, dir;
    float traj[FRAMES];   /* posición capturada tras cada frame */
} World;

/* el juego LEE el inspector cada update: la sesión en vivo manda */
static void simular(World* w)
{
    float vel = 0.0f;
    int   mode = 0;
    GED_GetFloat(w->ent, 0, "velocidad", &vel);
    GED_GetEnum(w->ent, 0, "modo", &mode);
    if (mode == MODE_PATRULLA) {
        w->x += vel * w->dir;
        if (w->x >= X_MAX) { w->x = X_MAX; w->dir = -1.0f; }
        if (w->x <= 0.0f)  { w->x = 0.0f;  w->dir = 1.0f; }
    } else {
        w->x += (w->x < TARGET) ? vel : -vel;
        if (w->x >= TARGET) w->x = TARGET;
        if (w->x <= 0.0f)   w->x = 0.0f;
    }
}

static void update(GMotor* m, double dt, void* ud)
{
    (void)m; (void)dt;
    World* w = (World*)ud;
    w->frame++;
    /* el "editor" opera EN VIVO dentro del bucle (sin pausar el juego) */
    if (w->frame == 30)  GED_SetFloat(w->ent, 0, "velocidad", 4.0f);
    if (w->frame == 60)  GED_SetEnum(w->ent, 0, "modo", MODE_PERSEGUIR);
    if (w->frame == 90)  GED_SetFloat(w->ent, 0, "velocidad", 1.0f);
    if (w->frame == 120) GED_Undo();     /* inspector: deshace el 1.0 → 4.0 */
    if (w->frame == 150) GED_Redo();     /* inspector: rehace → 1.0 */
    simular(w);
}

static void render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)alpha;
    World* w = (World*)ud;
    if (w->frame < 1 || w->frame > FRAMES) return;
    w->traj[w->frame - 1] = w->x;
}

static void setup(World* w)
{
    GED_Init();
    GED_Schema s;
    memset(&s, 0, sizeof s);
    strcpy(s.name, "jugador");
    s.prop_count = 3;
    strcpy(s.props[0].name, "velocidad"); s.props[0].type = GED_T_FLOAT;
    strcpy(s.props[1].name, "vida");      s.props[1].type = GED_T_INT;
    strcpy(s.props[2].name, "modo");      s.props[2].type = GED_T_ENUM;
    strcpy(s.props[2].enum_names[0], "patrulla");
    strcpy(s.props[2].enum_names[1], "perseguir");
    s.props[2].enum_count = 2;
    GED_RegisterSchema(&s);
    w->ent = GED_AddEntity("jugador");
    GED_AddComp(w->ent, 0);
    GED_Select(w->ent);                  /* el inspector muestra UNA entidad */
    GED_SetFloat(w->ent, 0, "velocidad", 1.0f);
    GED_SetEnum(w->ent, 0, "modo", MODE_PATRULLA);
    GED_SetInt(w->ent, 0, "vida", 3);
    GED_ClearDirty(w->ent);              /* el setup de fábrica no es "edición" */
    w->frame = 0; w->x = 0.0f; w->dir = 1.0f;
}

int main(void)
{
    printf("== geditor × gmotor: inspector en vivo sobre el motor ==\n");

    static World w;
    memset(&w, 0, sizeof w);
    setup(&w);
    CHECK(GED_Selected() == w.ent, "entidad seleccionada en el inspector");
    int health = -1;
    CHECK(GED_GetInt(w.ent, 0, "vida", &health) && health == 3, "vida inicial 3");

    GMCfg cfg = GM_DefaultCfg();
    cfg.hz = 1.0;                        /* dt = 1.0: trayectoria EXACTA */
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = update;
    cbs.render = render;
    GMotor m;
    CHECK(GM_Init(&m, &cfg, &cbs, &w) == GM_OK, "GM_Init");

    const double dt = 1.0;
    for (int i = 0; i < FRAMES; i++) {
        GM_Tick(&m, dt);
        GM_Draw(&m);
    }
    CHECK(m.stats.updates == FRAMES - 1, "updates = 179 (primer dt anulado)");

    /* f001..f029: patrulla a velocidad 1 */
    CHECK(w.traj[0] == 1.0f && w.traj[28] == 29.0f, "patrulla: +1 por tick");
    /* f030: el SetFloat del inspector manda YA (misma partida, sin pausa) */
    CHECK(w.traj[29] == 33.0f && w.traj[30] == 37.0f,
          "f030: velocidad 4 aplicada EN VIVO (+4 por tick)");
    CHECK(w.traj[34] == 50.0f, "f035: rebote EXACTO en el muro (x=50)");
    CHECK(w.traj[47] == 0.0f, "f048: rebote de vuelta al origen");
    /* f060: cambio de modo EN VIVO → persigue el objetivo */
    CHECK(w.traj[58] == 44.0f, "f059: último tick de patrulla");
    CHECK(w.traj[59] == 48.0f,
          "f060: modo PERSEGUIR, avanza hacia el objetivo EN VIVO");
    /* f090: velocidad 1 aplicada en vivo */
    CHECK(w.traj[88] == 164.0f && w.traj[89] == 165.0f,
          "f090: velocidad 1 EN VIVO (+1 por tick)");
    /* f120: UNDO del inspector → el 1.0 vuelve a 4.0 y el juego lo siente */
    CHECK(w.traj[118] == 194.0f, "f119: aún a +1");
    CHECK(w.traj[119] == 198.0f, "f120: UNDO restaura velocidad 4 EN VIVO");
    CHECK(w.traj[120] == 200.0f && w.traj[121] == 196.0f,
          "f121: alcanza el objetivo y OSCILA sin pasarse (200/196)");
    /* f150: REDO → vuelve el 1.0 (oscilación 200/199) */
    CHECK(w.traj[148] == 200.0f, "f149: aún a +4 (impar=200)");
    CHECK(w.traj[149] == 199.0f, "f150: REDO restaura velocidad 1 EN VIVO");
    CHECK(w.traj[178] == 200.0f, "f179: estado final estable (impar=200)");

    /* estado del inspector tras la sesión: 5 ops (el set al MISMO valor no
     * empuja: el modo=patrulla del setup ya era el default del componente) */
    CHECK(GED_Ops() == 5, "5 ops de undo (vel 1, vida 3, vel 4, modo, vel 1)");
    CHECK(GED_Undone() == 0, "redo repuso la op deshecha: pila limpia");
    CHECK(GED_CanUndo() && !GED_CanRedo(), "undo servible, redo agotado");
    CHECK(GED_Dirty(w.ent), "entidad dirty tras ediciones en vivo");

    /* gemelos: la partida completa es reproducible bit a bit */
    {
        static float ca[FRAMES], cb[FRAMES];
        for (int g = 0; g < 2; g++) {
            World t;
            memset(&t, 0, sizeof t);
            setup(&t);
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
            memcpy(g ? cb : ca, t.traj, sizeof ca);
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        CHECK(ig, "mundos gemelos idénticos (memcmp)");
        if (!ig)
            printf("  A f30=%.1f f120=%.1f | B f30=%.1f f120=%.1f\n",
                   ca[29], ca[119], cb[29], cb[119]);
    }

    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("DEMO_OK\n");
    return g_fail ? 1 : 0;
}
