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

int main_v03(void);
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

    int rc = main_v03();
    return rc;
}

/* ---- v0.3 (pase F0): shading unificado + uniforms + instancias ------- */
/* La demo de aceptación R2 sigue intacta arriba; esta sección demuestra
 * la ficha F0: dos materiales con distinto shading, dos instancias con
 * overrides, resolve O(16) y hash FNV del frame completo (determinista). */

static unsigned int fnv1a(const unsigned char* p, size_t n) {
    unsigned int h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

int main_v03(void) {
    GMatSystem s;
    GMAT_Init(&s, mats, MAX_MATS, names, sizeof names, nexts);
    GMatInst insts[8];
    GMAT_InstInit(&s, insts, 8);

    GMatDef d;
    memset(&d, 0, sizeof d);
    d.name = "ladrillo";
    d.cls = GMAT_CL_OPAQUE;
    d.state.depth_write = true;
    d.shading = GMAT_SH_LAMBERT;
    GMAT_Register(&s, &d, NULL);

    d.name = "metal";
    d.shading = GMAT_SH_PHONG;
    GMAT_Register(&s, &d, NULL);

    int mLadrillo = GMAT_Find(&s, "ladrillo");
    int mMetal = GMAT_Find(&s, "metal");

    /* uniforms por nombre canónico (la API ES la tabla) */
    float red[4] = { 0.8f, 0.2f, 0.1f, 1.0f };
    float esp[3] = { 0.9f, 0.9f, 1.0f };
    GMAT_SetUniform(&s, mLadrillo, "base_color", red, 4);
    GMAT_SetUniform(&s, mMetal, "specular_color", esp, 3);

    /* instancias: heredan el bloque, override por slot */
    int iLad, iMet;
    GMAT_InstCreate(&s, mLadrillo, &iLad);
    GMAT_InstCreate(&s, mMetal, &iMet);
    float tinte[3] = { 0.5f, 0.5f, 0.5f };
    float brightness = 128.0f;
    GMAT_InstSet(&s, iLad, "tint", tinte, 3);
    GMAT_InstSet(&s, iMet, "shininess", &brightness, 1);

    float rb[16], rm[16];
    GMAT_InstResolve(&s, iLad, rb);
    GMAT_InstResolve(&s, iMet, rm);
    printf("v0.3: ladrillo(LAMBERT) tint=%.2f metal(PHONG) shininess=%.0f "
           "mask=0x%X/0x%X\n", rb[4], rm[7],
           (unsigned)s.insts[iLad].override_mask,
           (unsigned)s.insts[iMet].override_mask);

    unsigned int h = fnv1a((const unsigned char*)rb, sizeof rb);
    h = fnv1a((const unsigned char*)rm, sizeof rm) ^ (h * 16777619u);
    printf("v0.3 frame FNV-1a: %u\n", h);
    return 0;
}
