/* gmem — demo + bench determinista (sin raylib).
 *
 * Simula un frame de juego: arena de frame para lo volátil (nubes de
 * partículas) + pool para objetos recurrentes (proyectiles), con
 * presupuesto fijo. El bench ejecuta un trabajo FIJO de operaciones y
 * reporta coste por operación (el reloj solo mide, nunca decide).
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gmem.h"

#define FRAME_CAP (64 * 1024)
#define POOL_CAP  (16 * 1024)
#define N_PARTICULAS 500
#define N_PROJECTILES 20

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(void) {
    static unsigned char frame_buf[FRAME_CAP];
    static unsigned char pool_buf[POOL_CAP];

    GMemArena frame;
    GMemPool projectiles;
    if (GMEM_ArenaInit(&frame, frame_buf, FRAME_CAP) != GMEM_OK ||
        GMEM_PoolInit(&projectiles, pool_buf, POOL_CAP, 24, 8) != GMEM_OK) {
        printf("error de init\n");
        return 1;
    }

    /* 3 frames simulados */
    for (int f = 0; f < 3; f++) {
        GMEM_ArenaReset(&frame);
        float* parts = (float*)GMEM_ArenaAlloc(
            &frame, N_PARTICULAS * 4 * sizeof(float), 16);
        int* ids = (int*)GMEM_ArenaAlloc(&frame, 256, 4);
        printf("frame %d: parts=%d ids=%d usados=%zu pico=%zu\n", f,
               parts != NULL, ids != NULL, frame.stats.bytes_used,
               frame.stats.peak);
    }

    void* bullets[N_PROJECTILES];
    int alive = 0;
    for (int i = 0; i < N_PROJECTILES; i++) {
        bullets[i] = GMEM_PoolAlloc(&projectiles);
        if (bullets[i]) alive++;
    }
    printf("proyectiles vivos=%d (pool usado=%zu)\n", alive,
           projectiles.stats.bytes_used);
    GMEM_PoolFree(&projectiles, bullets[3]);
    GMEM_PoolFree(&projectiles, bullets[7]);
    printf("tras 2 muertes: usados=%zu libres ok\n",
           projectiles.stats.bytes_used);

    /* BENCH determinista: trabajo fijo, solo se mide el coste. */
    enum { OPS = 100000 };
    double t0 = now_ms();
    size_t acc = 0;
    for (int i = 0; i < OPS; i++) {
        GMEM_ArenaReset(&frame);
        void* p = GMEM_ArenaAlloc(&frame, 64, 8);
        acc += p ? 1 : 0;
    }
    double t1 = now_ms();
    printf("bench arena: %d ops en %.3f ms (%.1f ns/op) acc=%zu\n", OPS,
           t1 - t0, (t1 - t0) * 1e6 / OPS, acc);

    GMEM_PoolInit(&projectiles, pool_buf, POOL_CAP, 24, 8);
    t0 = now_ms();
    acc = 0;
    for (int i = 0; i < OPS; i++) {
        void* p = GMEM_PoolAlloc(&projectiles);
        if (p) acc++;
        if (i % 4 == 3) GMEM_PoolFree(&projectiles, p);
    }
    t1 = now_ms();
    printf("bench pool: %d ops en %.3f ms (%.1f ns/op) acc=%zu\n", OPS,
           t1 - t0, (t1 - t0) * 1e6 / OPS, acc);
    return 0;
}
