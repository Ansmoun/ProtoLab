/* bench_sort.c — presupuesto del radix de gmat (protocolo de madurez):
 * coste medible y reproducible de GMAT_Sort con cola grande.
 *
 * Método: 4096 ítems (materiales mezclados, profundidades deterministas
 * vía xorshift32), 200 iteraciones de Sort sobre la misma cola; se
 * reporta min/mediana/max en µs. Cero malloc en el lazo.
 */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/gmat/src/gmat.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static uint32_t xs = 0x9E3779B9u;
static uint32_t xorshift(void)
{
    xs ^= xs << 13;
    xs ^= xs >> 17;
    xs ^= xs << 5;
    return xs;
}

#define N_ITEMS 4096
#define N_ITERS 200

int main(void)
{
    static GMatDef mats[8];
    static char names[8 * (GMAT_MAX_NAME + 1)];
    static int next[8];
    static uint64_t keys[N_ITEMS], tmp_keys[N_ITEMS];
    static uint16_t idx[N_ITEMS], tmp_idx[N_ITEMS];
    GMatSystem s;
    GMAT_Init(&s, mats, 8, names, sizeof names, next);
    GMAT_QueueInit(&s, keys, idx, tmp_keys, tmp_idx, N_ITEMS);

    int m[3];
    GMatDef d = { 0 };
    d.name = "opaco"; d.cls = GMAT_CL_OPAQUE; d.state.depth_write = true;
    GMAT_Register(&s, &d, &m[0]);
    d.name = "alfa"; d.state.blend = true; d.state.depth_write = false;
    GMAT_Register(&s, &d, &m[1]);
    d.name = "fx"; d.cls = GMAT_CL_FX; GMAT_Register(&s, &d, &m[2]);

    for (int i = 0; i < N_ITEMS; i++) {
        int id = m[xorshift() % 3];
        float depth = (float)(xorshift() % 1000) / 1000.0f;
        GMatKeyMode mode = (id == m[0]) ? GMAT_SORT_SEQ : GMAT_SORT_DEPTH;
        GMAT_Submit(&s, id, depth, mode, (uint32_t)i);
    }

    double us[N_ITERS];
    for (int it = 0; it < N_ITERS; it++) {
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        GMAT_Sort(&s);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        us[it] = (t1.tv_sec - t0.tv_sec) * 1e6 + (t1.tv_nsec - t0.tv_nsec) / 1e3;
    }
    for (int i = 1; i < N_ITERS; i++) {
        double v = us[i];
        int j = i - 1;
        while (j >= 0 && us[j] > v) { us[j + 1] = us[j]; j--; }
        us[j + 1] = v;
    }
    printf("radix sort %d items x%d: min=%.1f us mediana=%.1f us max=%.1f us\n",
           N_ITEMS, N_ITERS, us[0], us[N_ITERS / 2], us[N_ITERS - 1]);
    return 0;
}
