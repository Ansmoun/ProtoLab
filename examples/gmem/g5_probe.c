/* gmem — probe G5 del MANIFIESTO-PARIDAD: presupuesto de memoria sin malloc
 * en frame, medido con HOOK (malloc/calloc/realloc/free interpuestos).
 *
 * Un "frame" de juego puro: partículas en la ARENA (se reciclan de golpe),
 * proyectiles en el POOL (van y vienen por freelist). El host pide sus
 * buffers ANTES del frame (calloc contado); durante los frames el contador
 * de mallocs NO se mueve — ni de gmem (que jamás llama malloc por diseño)
 * ni de ningún otro (la probe no usa libc que asigne).
 */
#include <stdio.h>
#include <string.h>

#include "gmem.h"

size_t g5_mallocs = 0; /* lo toca el hook (malloc_hook.c) */

#define NP 2000 /* partículas por frame en arena */
#define NB 512  /* proyectiles en pool */

typedef struct {
    float x, y, vx, vy;
    unsigned char rgba[4];
} Particula;

typedef struct {
    float x, y, health;
} Projectile;

static unsigned char bufArena[NP * sizeof(Particula)];
static unsigned char bufPool[NB * sizeof(Projectile)];

int main(void) {
    printf("== gmem %s — probe G5 del MANIFIESTO (0 mallocs en frame) ==\n\n",
           GMEM_VERSION);
    printf("mallocs del arranque (buffers del host, medidos con hook): %zu\n",
           g5_mallocs);

    GMemArena arena;
    GMemPool pool;
    GMemResult r1 = GMEM_ArenaInit(&arena, bufArena, sizeof(bufArena));
    GMemResult r2 = GMEM_PoolInit(&pool, bufPool, sizeof(bufPool),
                                  sizeof(Projectile), 4);
    if (r1 != GMEM_OK || r2 != GMEM_OK) {
        printf("G5: FAIL init (%d/%d)\n", r1, r2);
        return 1;
    }
    /* Init NO asigna (los buffers ya eran del host): el hook lo confirma */
    size_t trasInit = g5_mallocs;
    printf("mallocs tras Init arena+pool: %zu (esperado igual que arranque)\n",
           trasInit);

    int ok = 1;
    for (int frame = 1; frame <= 120; frame++) {
        size_t before = g5_mallocs;

        /* frame: 2000 partículas en arena (se reciclan de golpe) */
        for (int i = 0; i < NP; i++) {
            Particula* p = GMEM_ArenaAlloc(&arena, sizeof(Particula), 4);
            if (!p) {
                ok = 0;
                break;
            }
            p->x = (float)(frame + i);
            p->y = (float)(i % 37);
            p->vx = 0.1f;
            p->vy = -0.2f;
            p->rgba[0] = (unsigned char)(i & 255);
        }
        /* proyectiles: salen y vuelven al pool (freelist) */
        Projectile* alive[NB];
        int nv = 0;
        for (int i = 0; i < NB / 2; i++) {
            Projectile* b = GMEM_PoolAlloc(&pool);
            if (!b) {
                ok = 0;
                break;
            }
            b->x = (float)i;
            b->health = 3.0f;
            alive[nv++] = b;
        }
        for (int i = 0; i < nv; i++)
            if (!GMEM_PoolFree(&pool, alive[i])) ok = 0;
        /* media vuelta extra: el pool sirve los reciclados sin pedir nada */
        for (int i = 0; i < NB / 2; i++) {
            Projectile* b = GMEM_PoolAlloc(&pool);
            if (!b) ok = 0;
            else GMEM_PoolFree(&pool, b);
        }

        GMEM_ArenaReset(&arena); /* fin de frame: TODO el frame de golpe */

        if (g5_mallocs != before) {
            printf("G5: FAIL frame %d hizo %zu mallocs\n", frame,
                   g5_mallocs - before);
            ok = 0;
            break;
        }
    }

    const GMemStats* sa = &arena.stats;
    const GMemStats* sp = &pool.stats;
    printf("arena: %llu allocs, highwater %zu bytes; pool: %llu allocs, "
           "%llu frees\n",
           (unsigned long long)sa->allocs, sa->peak,
           (unsigned long long)sp->allocs, (unsigned long long)sp->frees);
    printf("mallocs totales al final: %zu (debe seguir en %zu: 0 en frame)\n",
           g5_mallocs, trasInit);
    ok = ok && (g5_mallocs == trasInit);
    printf("\nG5: %s\n", ok ? "0 mallocs durante 120 frames medidos con hook OK"
                           : "FAIL");
    return ok ? 0 : 1;
}
