/* gmem — oráculo de presupuesto M1-2 (G5): CERO mallocs por frame.
 *
 * El hook de malloc vive en el ENLACE (-Wl,--wrap=malloc/calloc/realloc):
 * toda llamada del proceso pasa por __wrap_* — si ocurre UNA sola durante
 * la fase de frames (fuera del setup del harness), el oráculo FALLA.
 * El harness NO usa printf durante la fase contada: reporta al final.
 *
 * Escenario: 120 frames de trabajo fijo estilo demo — partículas en la
 * arena de frame (reset por frame) + proyectiles en el pool (free por
 * frame). El módulo jamás llama malloc: esto lo demide, no lo declara.
 */
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#include "gmem.h"

/* ---------------- hook de malloc (enlace con --wrap) ------------------ */

static int g_setup = 1;      /* setup del harness: malloc permitido */
static long g_violas = 0;    /* mallocs vistos fuera de setup */
static long g_counts[4];     /* malloc, calloc, realloc, free (info) */

extern void* __real_malloc(size_t);
extern void* __real_calloc(size_t, size_t);
extern void* __real_realloc(void*, size_t);
extern void  __real_free(void*);

void* __wrap_malloc(size_t n) {
    g_counts[0]++;
    if (!g_setup) { g_violas++; return NULL; }
    return __real_malloc(n);
}

void* __wrap_calloc(size_t a, size_t b) {
    g_counts[1]++;
    if (!g_setup) { g_violas++; return NULL; }
    return __real_calloc(a, b);
}

void* __wrap_realloc(void* p, size_t n) {
    g_counts[2]++;
    if (!g_setup) { g_violas++; return NULL; }
    return __real_realloc(p, n);
}

void __wrap_free(void* p) {
    g_counts[3]++;
    __real_free(p);
}

/* ---------------- reporte sin malloc (buffer fijo + write) -------------- */

static void rep(const char* s) { write(1, s, strlen(s)); }

static void rep_long(const char* pre, long v, const char* post) {
    char buf[96];
    size_t n = 0;
    strcpy(buf, pre);
    n = strlen(buf);
    if (v < 0) { buf[n++] = '-'; v = -v; }
    char dig[24];
    int d = 0;
    do { dig[d++] = (char)('0' + (v % 10)); v /= 10; } while (v > 0);
    while (d > 0 && n < sizeof buf - 2) buf[n++] = dig[--d];
    strcpy(buf + n, post);
    rep(buf);
}

/* ---------------- escenario: 120 frames de trabajo fijo ----------------- */

typedef struct Particula { float x, y, vx, vy; unsigned char health; } Particula;
typedef struct Projectile { float x, y, vx, vy; int alive; } Projectile;

#define PARTICULAS 48
#define PROJECTILES 16

static Particula* g_parts;
static unsigned char g_arena_buf[PARTICULAS * sizeof(Particula) + 64];
static unsigned char g_pool_buf[PROJECTILES * sizeof(Projectile) * 2];
static GMemArena g_arena;
static GMemPool g_pool;
static long g_ooms;

static void frame_trabajo(void) {
    GMEM_ArenaReset(&g_arena);
    g_parts = (Particula*)GMEM_ArenaAlloc(
        &g_arena, PARTICULAS * sizeof(Particula), 16);
    if (!g_parts) { g_ooms++; return; }

    Projectile* alive[PROJECTILES];
    int nvivos = 0;

    for (int i = 0; i < PARTICULAS; i++) {
        g_parts[i].x = (float)i; g_parts[i].y = (float)(i * 3);
        g_parts[i].vx = 0.25f; g_parts[i].vy = -0.5f;
        g_parts[i].health = (unsigned char)(60 - i % 7);
    }
    for (int step = 0; step < 60; step++) {
        for (int i = 0; i < PARTICULAS; i++) {
            g_parts[i].x += g_parts[i].vx;
            g_parts[i].y += g_parts[i].vy;
        }
        for (int p = 0; p < PROJECTILES; p++) {
            Projectile* pr = (Projectile*)GMEM_PoolAlloc(&g_pool);
            if (!pr) { g_ooms++; continue; }
            pr->x = (float)p; pr->y = 0.0f;
            pr->vx = 1.0f + 0.01f * (float)p; pr->vy = 0.5f;
            pr->alive = 1;
            pr->x += pr->vx; pr->y += pr->vy;
            alive[nvivos++] = pr;
        }
        while (nvivos > 0) GMEM_PoolFree(&g_pool, alive[--nvivos]);
    }
}

int main(void) {
    static const char* NAMES[4] =
        { "malloc", "calloc", "realloc", "free" };
    int fails = 0;

    GMEM_ArenaInit(&g_arena, g_arena_buf, sizeof g_arena_buf);
    GMEM_PoolInit(&g_pool, g_pool_buf, sizeof g_pool_buf,
                  sizeof(Projectile), 16);

    /* fase contada: 120 frames SIN setup del harness */
    g_setup = 0;
    long frames = 120;
    for (long f = 0; f < frames; f++) frame_trabajo();
    g_setup = 1;

    rep("== gmem 0-mallocs por frame (M1-2/G5) ==\n");
    rep_long("frames simulados: ", frames, "\n");
    rep_long("ooms visibles (presupuesto, no malloc): ", g_ooms, "\n");
    for (int i = 0; i < 4; i++) {
        rep_long(NAMES[i], g_counts[i], "");
        rep(i < 3 ? " + " : "\n");
    }
    rep_long("VIOLACIONES fuera de setup: ", g_violas, "\n");
    if (!g_parts) fails++;
    if (g_violas != 0) fails++;
    if (g_counts[0] + g_counts[1] + g_counts[2] != 0) fails++;

    if (fails == 0) {
        rep("OK: 0 mallocs/callocs/reallocs en 120 frames "
            "(arena+pool, cero deuda)\n");
        return 0;
    }
    rep("FAIL: el frame llamo al allocator del sistema\n");
    return 1;
}
