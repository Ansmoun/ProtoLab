/* test_bridge_noise.c — oraculo puente: Procedural (9) -> Deformacion (19).
 * Solo API pública: el campo fBm genera una chapa de terreno y elige
 * dónde caen los impactos; la chapa se abolla de forma determinista. */
#include "../../modules/deform/src/rldf.h"
#include "../../modules/procedural/src/rlpg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define GW 12
#define GH 12
#define SCALE 10.0f

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* chapa: rejilla GW×GH con y = fBm * SCALE */
static int build_plate(uint64_t seed) {
    float f[GW * GH];
    RLPG_Fbm2Field(seed, 0.0f, 0.0f, 0.1f, 4, 0.5f, f, GW, GH);
    float verts[GW * GH * 3];
    for (int j = 0; j < GH; j++)
        for (int i = 0; i < GW; i++) {
            int k = j * GW + i;
            verts[k * 3 + 0] = (float)i;
            verts[k * 3 + 1] = f[k] * SCALE;
            verts[k * 3 + 2] = (float)j;
        }
    RLDF_Material mat = RLDF_Metal();
    return RLDF_AddMesh(verts, GW * GH * 3, &mat);
}

/* los 3 picos del fBm marcan los impactos */
static void meteor_shower(uint64_t seed, int meshId) {
    float f[GW * GH];
    RLPG_Fbm2Field(seed, 0.0f, 0.0f, 0.1f, 4, 0.5f, f, GW, GH);
    for (int k = 0; k < 3; k++) {
        int best = -1;
        float bv = -1.0f;
        for (int i = 0; i < GW * GH; i++)
            if (f[i] > bv) { bv = f[i]; best = i; }
        float p[3] = { (float)(best % GW), bv * SCALE, (float)(best / GW) };
        float dir[3] = { 0.0f, -1.0f, 0.0f };
        RLDF_Impact(meshId, p, dir, 0.8f, 2.5f);
        f[best] = -2.0f;
    }
    RLDF_Tick(1.0f);
}

int main(void) {
    printf("== Puente Terreno fBm (procedural) -> Deformacion ==\n");

    RLDF_Init(5u);
    float base[GW * GH * 3];
    int m = build_plate(808u);
    CHECK(m >= 0, "chapa fBm aceptada como malla", "id=%d", m);
    int vc = 0;
    const float *v0 = RLDF_GetVertices(m, &vc);
    if (v0) memcpy(base, v0, sizeof(base));
    CHECK(vc == GW * GH * 3, "vertCount = rejilla completa", "%d", vc);

    meteor_shower(808u, m);
    float maxd = RLDF_MaxDisplacement(m);
    CHECK(maxd > 0.0f, "los impactos abollan la chapa", "%.4f", maxd);

    /* los vértices cerca del pico se hunden MÁS que los lejanos */
    float f[GW * GH];
    RLPG_Fbm2Field(808u, 0.0f, 0.0f, 0.1f, 4, 0.5f, f, GW, GH);
    int bi = 0;
    float bv = -1.0f;
    for (int i = 0; i < GW * GH; i++)
        if (f[i] > bv) { bv = f[i]; bi = i; }
    int bcx = bi % GW, bcy = bi / GW;
    const float *v1 = RLDF_GetVertices(m, &vc);
    float dNear = 0.0f, dFar = 0.0f;
    for (int j = 0; j < GH; j++)
        for (int i = 0; i < GW; i++) {
            int k = j * GW + i;
            float dd = base[k * 3 + 1] - v1[k * 3 + 1];
            if (dd < 0) dd = -dd;
            int dcx = i - bcx, dcy = j - bcy;
            if (dcx < 0) dcx = -dcx;
            if (dcy < 0) dcy = -dcy;
            if (dcx <= 1 && dcy <= 1) dNear += dd;
            else if (dcx > 3 || dcy > 3) dFar += dd;
        }
    dNear /= 9.0f;
    dFar /= (float)(GW * GH - 9);
    CHECK(dNear > dFar, "el cráter es local: cerca hunde más que lejos",
          "near=%.4f far=%.4f", dNear, dFar);

    /* determinismo bit a bit del puente completo */
    float dent[GW * GH * 3];
    memcpy(dent, v1, sizeof(dent));
    RLDF_Shutdown();
    RLDF_Init(5u);
    int m2 = build_plate(808u);
    meteor_shower(808u, m2);
    const float *v2 = RLDF_GetVertices(m2, &vc);
    CHECK(v2 && memcmp(dent, v2, sizeof(dent)) == 0,
          "determinismo bit a bit: misma semilla = misma abolladura", "");
    RLDF_Shutdown();

    /* parametrización: goma recupera más que plastilina */
    RLDF_Init(5u);
    RLDF_Material rub = RLDF_Rubber();
    RLDF_Material clay = RLDF_Clay();
    float pv[3 * 3] = { 6.0f, f[6 * GW + 6] * SCALE, 6.0f };
    float dn[3] = { 0.0f, -1.0f, 0.0f };
    int mr = RLDF_AddMesh(pv, 9, &rub);
    int mc = RLDF_AddMesh(pv, 9, &clay);
    RLDF_Impact(mr, pv, dn, 0.8f, 2.0f);
    RLDF_Impact(mc, pv, dn, 0.8f, 2.0f);
    for (int i = 0; i < 120; i++) RLDF_Tick(1.0f / 60.0f);
    float dr = RLDF_MaxDisplacement(mr);
    float dc2 = RLDF_MaxDisplacement(mc);
    CHECK(dr < dc2, "goma vuelve más que plastilina (parametrización)",
          "goma=%.4f plastilina=%.4f", dr, dc2);
    RLDF_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
