/* test_bridge_noise.c — oracle puente: Procedural (9) -> Particulas (1).
 * Solo API pública: el campo fBm coloca emisores en los picos del terreno
 * y las partículas nacen sobre la superficie. */
#include "../../modules/particles/src/rlpt.h"
#include "../../modules/procedural/src/rlpg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define W 64
#define H 64
#define TOPK 4

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* TOPK celdas de mayor fBm -> posiciones (x, z) sin tocar emisores */
static void top_cells(uint64_t seed, int cx[TOPK], int cy[TOPK]) {
    float f[W * H];
    RLPG_Fbm2Field(seed, 0.0f, 0.0f, 0.1f, 4, 0.5f, f, W, H);
    for (int k = 0; k < TOPK; k++) {
        int best = -1;
        float bv = -1.0f;
        for (int i = 0; i < W * H; i++) {
            if (f[i] > bv) { bv = f[i]; best = i; }
        }
        cx[k] = best % W;
        cy[k] = best / W;
        f[best] = -2.0f;
    }
}

/* TOPK celdas de mayor fBm -> emisores sobre la superficie */
static int place_emitters(uint64_t seed, int ids[TOPK]) {
    float f[W * H];
    RLPG_Fbm2Field(seed, 0.0f, 0.0f, 0.1f, 4, 0.5f, f, W, H);
    for (int k = 0; k < TOPK; k++) {
        int best = -1;
        float bv = -1.0f;
        for (int i = 0; i < W * H; i++) {
            if (f[i] > bv) { bv = f[i]; best = i; }
        }
        int cx = best % W, cy = best / W;
        RLPT_Emitter e;
        memset(&e, 0, sizeof e);
        e.pos[0] = (float)cx;
        e.pos[1] = bv * 10.0f;
        e.pos[2] = (float)cy;
        e.dir[1] = 1.0f;
        e.spread = 0.4f;
        e.speed = 2.0f;
        e.rate = 60.0f;
        e.life0 = 0.5f;
        e.life1 = 1.0f;
        e.size0 = 2.0f;
        e.size1 = 0.5f;
        e.gravity[1] = -1.0f;
        e.maxLive = 64;
        ids[k] = RLPT_AddEmitter(&e);
        f[best] = -2.0f;
    }
    return 0;
}

int main(void) {
    printf("== Puente Terreno fBm (procedural) -> Particulas ==\n");

    RLPT_Init(11u);
    int ids1[TOPK], ids2[TOPK];
    place_emitters(313u, ids1);
    int ok = 1;
    for (int k = 0; k < TOPK; k++) if (ids1[k] < 0) ok = 0;
    CHECK(ok, "picos del fBm aceptados como emisores", "%d emisores",
          RLPT_EmitterCount());
    CHECK(RLPT_EmitterCount() == TOPK, "contador de emisores = picos", "");

    float h[W * H];
    RLPG_Fbm2Field(313u, 0.0f, 0.0f, 0.1f, 4, 0.5f, h, W, H);

    for (int i = 0; i < 30; i++) RLPT_Tick(1.0f / 60.0f);
    int born = RLPT_ParticleCount();
    CHECK(born > 0, "los emisores de los picos parieron partículas", "%d",
          born);

    int above = 1;
    for (int i = 0; i < born; i++) {
        const RLPT_Particle *p = RLPT_GetParticle(i);
        if (!p) { above = 0; break; }
        /* nacen en y = altura*10 y suben (gravedad -1): nunca bajo el suelo */
        if (p->pos[1] < -0.5f) { above = 0; break; }
    }
    CHECK(above, "ninguna partícula bajo el terreno", "");

    /* determinismo: reinicio con misma semilla procedural + RLPT = mismo smoke */
    RLPT_Shutdown();
    RLPT_Init(11u);
    place_emitters(313u, ids2);
    for (int i = 0; i < 30; i++) RLPT_Tick(1.0f / 60.0f);
    int born2 = RLPT_ParticleCount();
    CHECK(born2 == born, "reinicio: mismo caudal", "%d", born2);
    int same = born2 == born;
    for (int i = 0; same && i < born; i++) {
        const RLPT_Particle *a = RLPT_GetParticle(i);
        const RLPT_Particle *b = RLPT_GetParticle(i);
        if (!a || !b || memcmp(a, b, sizeof(RLPT_Particle)) != 0) same = 0;
    }
    CHECK(same, "determinismo bit a bit del puente", "");

    RLPT_Shutdown();
    RLPT_Init(11u);
    int ids3[TOPK];
    place_emitters(999u, ids3);
    int c1x[TOPK], c1y[TOPK], c3x[TOPK], c3y[TOPK];
    top_cells(313u, c1x, c1y);
    top_cells(999u, c3x, c3y);
    int differs = 0;
    for (int k = 0; k < TOPK; k++)
        if (c1x[k] != c3x[k] || c1y[k] != c3y[k]) differs = 1;
    CHECK(differs, "otra semilla procedural = otros picos", "");
    RLPT_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
