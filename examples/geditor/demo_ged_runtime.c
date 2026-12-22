/* geditor × gmotor — demo M3-5 (S4): inspector integrado al motor,
 * editar entidad EN RUNTIME.
 *
 * Un mundo mínimo (bola que rebota en [0,100]) corre SOLO sobre la
 * fachada gmotor (P-17, paso fijo 60 Hz, reloj falsificado). La VELOCIDAD
 * de la bola vive en geditor (schema tipado, GED_GetFloat por tick):
 * el "usuario del inspector" edita la propiedad EN VIVO en el tick 300
 * (GED_SetFloat) y la deshace en el tick 450 (GED_Undo) — el mundo
 * cambia de comportamiento en el tick exacto de la edición y vuelve con
 * el undo, sin recompilar ni reiniciar.
 *
 * Salida determinista: posiciones muestreadas cada 60 ticks + hash
 * FNV-1a de la traza, contra golden. Modo --sin-edit para el A/B: otra
 * traza, mismo motor. C99 puro, cero malloc.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "ged.h"
#include "gmotor.h"

#define SCHEMA_BALL "bola"

typedef struct {
    double x;          /* posición [0,100]                      */
    int    ticks;      /* paso fijo consumido                   */
    int    edit_tick;  /* tick de la edición runtime (0=nunca)  */
    int    undo_tick;  /* tick del undo runtime   (0=nunca)    */
    char   traza[2048];
    int    edits, undoes;
    float  vel_final;
} World;

static int g_schema;

static void traza_add(World* m, const char* fmt, ...) {
    char line[96];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(m->traza);
    if (n + strlen(line) + 2 < sizeof m->traza) {
        if (n > 0) m->traza[n++] = '\n';
        strcpy(m->traza + n, line);
    }
}

static void world_update(GMotor* mot, double dt, void* ud) {
    (void)mot;
    World* m = (World*)ud;
    m->ticks++;

    /* edición EN RUNTIME por el inspector */
    if (m->edit_tick && m->ticks == m->edit_tick) {
        if (GED_SetFloat(0, g_schema, "vel", 2.0f)) m->edits++;
    }
    if (m->undo_tick && m->ticks == m->undo_tick) {
        if (GED_Undo()) m->undoes++;
    }

    float vel = 0.0f;
    GED_GetFloat(0, g_schema, "vel", &vel);  /* el mundo LEE al editor */
    m->vel_final = vel;
    m->x += vel * dt;
    if (m->x >= 100.0) m->x = 200.0 - m->x;
    if (m->x <= 0.0)   m->x = -m->x;

    if (m->ticks % 60 == 0)
        traza_add(m, "t=%d x=%.3f vel=%.2f", m->ticks, m->x, vel);
}

static void world_render(GMotor* mot, double alpha, void* ud) {
    (void)mot; (void)alpha; (void)ud;
}

static uint64_t fnv1a(const char* s) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        h ^= *p;
        h *= 0x100000001b3ull;
    }
    return h;
}

static void corre(World* m, int edit_tick, int undo_tick) {
    memset(m, 0, sizeof *m);
    GED_Init();
    GED_Schema s;
    memset(&s, 0, sizeof s);
    strcpy(s.name, SCHEMA_BALL);
    strcpy(s.props[0].name, "vel");
    s.props[0].type = GED_T_FLOAT;
    strcpy(s.props[1].name, "skin");
    s.props[1].type = GED_T_INT;
    s.prop_count = 2;
    g_schema = GED_RegisterSchema(&s);
    GED_AddEntity("bola1");
    GED_AddComp(0, g_schema);
    GED_SetFloat(0, g_schema, "vel", 1.0f);
    GED_SetInt(0, g_schema, "skin", 1);  /* separa la pila de undo:
                                            el merge de arrastre fusiona
                                            ops consecutivas de la MISMA
                                            prop; sin esto el undo de la
                                            edición runtime volvería a 0 */

    GMCfg cfg = GM_DefaultCfg();
    cfg.first_dt_zero = false;
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = world_update;
    cbs.render = world_render;
    GMotor mot;
    if (GM_Init(&mot, &cfg, &cbs, m) != GM_OK) return;
    m->edit_tick = edit_tick;
    m->undo_tick = undo_tick;
    for (int f = 0; f < 600; f++) {   /* 10 s simulados a 60 Hz */
        GM_Tick(&mot, 1.0 / 60.0);
        GM_Draw(&mot);
    }
}

int main(int argc, char** argv) {
    int ab = argc > 1 && !strcmp(argv[1], "--ab");
    World with, sin;
    corre(&with, 300, 450);
    if (ab) corre(&sin, 0, 0);

    uint64_t h1 = fnv1a(with.traza);
    printf("runtime: ticks=%d edits=%d undoes=%d vel_final=%.2f "
           "hash=%016llx\n",
           with.ticks, with.edits, with.undoes,
           with.vel_final, (unsigned long long)h1);
    if (ab) {
        uint64_t h0 = fnv1a(sin.traza);
        printf("ab: hash_con=%016llx hash_sin=%016llx distintos=%d\n",
               (unsigned long long)h1, (unsigned long long)h0,
               h1 != h0);
    } else {
        puts(with.traza);
    }
    return 0;
}
