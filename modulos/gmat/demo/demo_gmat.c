/* gmat — demo headless: 3 materiales en el orden del contrato S1.
 *
 * Una escena mínima: pared opaca, valla perforada (alpha-ref), cristal
 * translúcido y un decal, vistos desde una "cámara" en z=0. La cola se
 * llena desordenada, se ordena con radix y se "dibuja" contando
 * cambios de estado reales (cache por hash).
 */
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gmat.h"

#define MAX_MATS 8
static GMatDef mats[MAX_MATS];
static int nexts[MAX_MATS];
static char names[MAX_MATS * (GMAT_MAX_NAME + 1)];
static uint64_t keys[256], tmp_keys[256];
static uint16_t idxs[256], tmp_idxs[256];

int main(void) {
    GMatSystem s;
    GMAT_Init(&s, mats, MAX_MATS, names, sizeof names, nexts);

    GMatDef d;
    memset(&d, 0, sizeof d);
    d.name = "pared";
    d.cls = GMAT_CL_OPAQUE;
    d.state.depth_write = true;
    d.state.cull_back = true;
    d.shader_id = 11;
    GMAT_Register(&s, &d, NULL);

    d.name = "valla";
    d.state.alpha_ref = 0.5f;
    d.shader_id = 12;
    GMAT_Register(&s, &d, NULL);

    d.name = "cristal";
    d.state.alpha_ref = 0.0f;
    d.state.blend = true;
    d.state.depth_write = false;
    d.shader_id = 13;
    GMAT_Register(&s, &d, NULL);

    d.name = "decal";
    d.state.blend = false;
    d.state.depth_write = false;
    d.cls = GMAT_CL_DECAL;
    d.sort_off = 2;
    d.shader_id = 14;
    GMAT_Register(&s, &d, NULL);

    GMAT_QueueInit(&s, keys, idxs, tmp_keys, tmp_idxs, 256);

    /* envío desordenado (depth: 0 = cerca, 1 = lejos) */
    GMAT_Submit(&s, GMAT_Find(&s, "cristal"), 0.50f, GMAT_SORT_DEPTH, 0);
    GMAT_Submit(&s, GMAT_Find(&s, "pared"), 0.50f, GMAT_SORT_SEQ, 1);
    GMAT_Submit(&s, GMAT_Find(&s, "decal"), 0.50f, GMAT_SORT_SEQ, 2);
    GMAT_Submit(&s, GMAT_Find(&s, "valla"), 0.50f, GMAT_SORT_SEQ, 3);
    GMAT_Submit(&s, GMAT_Find(&s, "cristal"), 0.20f, GMAT_SORT_DEPTH, 4);
    GMAT_Submit(&s, GMAT_Find(&s, "pared"), 0.80f, GMAT_SORT_SEQ, 5);

    double t0 = (double)clock() / CLOCKS_PER_SEC;
    GMAT_Sort(&s);
    double t1 = (double)clock() / CLOCKS_PER_SEC;

    printf("orden de dibujo:\n");
    for (int i = 0; i < GMAT_QueueCount(&s); i++) {
        int id = GMAT_QueueMat(&s, i);
        printf("  %d. %s (shader %u)\n", i, GMAT_Get(&s, id)->name,
               GMAT_Get(&s, id)->shader_id);
    }

    int draws = GMAT_Walk(&s);
    printf("draws=%d cambios de estado=%u radix=%.1f us\n", draws,
           (unsigned)GMAT_Stats(&s)->state_changes,
           (t1 - t0) * 1e6);
    return 0;
}
