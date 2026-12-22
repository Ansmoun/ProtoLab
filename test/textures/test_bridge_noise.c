/* test_bridge_noise.c — oracle puente: Procedural (9) -> Texturas (5).
 * Solo API pública: el campo fBm se convierte en textura RGBA, su pico
 * coloca un decal y Pick lo encuentra. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/textures/src/rl_tex.h"
#include "../../modules/procedural/src/rlpg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define TW 32
#define TH 32

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* fBm -> textura RGBA: brillo = altura, tinte verdoso en valles */
static void field_to_rgba(uint64_t seed, uint8_t *rgba) {
    float f[TW * TH];
    RLPG_Fbm2Field(seed, 0.0f, 0.0f, 0.12f, 4, 0.5f, f, TW, TH);
    for (int i = 0; i < TW * TH; i++) {
        uint8_t b = (uint8_t)(f[i] * 255.0f + 0.5f);
        rgba[i * 4 + 0] = b;
        rgba[i * 4 + 1] = (uint8_t)(b * 0.6f + 40.0f);
        rgba[i * 4 + 2] = (uint8_t)(b * 0.4f);
        rgba[i * 4 + 3] = 255;
    }
}

int main(void) {
    printf("== Puente Campo fBm (procedural) -> Texturas ==\n");

    RL_TEX_Init(3u);
    uint8_t rgba[TW * TH * 4];
    field_to_rgba(424u, rgba);
    int tex = RL_TEX_AddTexture(rgba, TW, TH);
    CHECK(tex >= 0, "textura fBm aceptada en el almacén", "id=%d", tex);

    int w = 0, h = 0;
    RL_TEX_TextureSize(tex, &w, &h);
    CHECK(w == TW && h == TH, "tamaño roundtrip", "%dx%d", w, h);

    const uint8_t *px = RL_TEX_TexturePixels(tex);
    int maxI = 0, maxR = 0;
    float fv[TW * TH];
    RLPG_Fbm2Field(424u, 0.0f, 0.0f, 0.12f, 4, 0.5f, fv, TW, TH);
    for (int i = 0; i < TW * TH; i++) {
        if (fv[i] > fv[maxI]) maxI = i;
        if (px && px[i * 4] > maxR) maxR = px[i * 4];
    }
    uint8_t want = (uint8_t)(fv[maxI] * 255.0f + 0.5f);
    CHECK(px && px[maxI * 4] == want && maxR == want,
          "el píxel más alto del campo es el más brillante", "R=%d=%d",
          px ? px[maxI * 4] : -1, want);

    /* determinismo: misma semilla = mismos bytes */
    RL_TEX_Shutdown();
    RL_TEX_Init(3u);
    uint8_t rgba2[TW * TH * 4];
    field_to_rgba(424u, rgba2);
    int tex2 = RL_TEX_AddTexture(rgba2, TW, TH);
    CHECK(tex2 == tex &&
          memcmp(rgba, RL_TEX_TexturePixels(tex2), sizeof(rgba)) == 0,
          "determinismo bit a bit de la textura", "");

    /* el pico del campo coloca el decal; Pick lo encuentra */
    RL_TEX_Decal d;
    memset(&d, 0, sizeof d);
    d.texId = tex2;
    d.u = ((maxI % TW) + 0.5f) / (float)TW;
    d.v = ((maxI / TW) + 0.5f) / (float)TH;
    d.w = 0.2f;
    d.h = 0.2f;
    d.layer = 1;
    d.visible = true;
    int dec = RL_TEX_AddDecal(&d);
    CHECK(dec >= 0, "decal en el pico aceptado", "id=%d", dec);
    CHECK(RL_TEX_Pick(d.u, d.v) == dec, "Pick encuentra el decal del pico", "");
    CHECK(RL_TEX_Pick(0.01f, 0.01f) == -1 || RL_TEX_Pick(0.01f, 0.01f) != dec,
          "Pick en esquina vacía no devuelve el decal del pico", "");
    RL_TEX_Shutdown();

    /* otra semilla = otra textura */
    RL_TEX_Init(3u);
    field_to_rgba(777u, rgba2);
    int tex3 = RL_TEX_AddTexture(rgba2, TW, TH);
    CHECK(memcmp(rgba, RL_TEX_TexturePixels(tex3), sizeof(rgba)) != 0,
          "otra semilla = otra textura", "");
    RL_TEX_Shutdown();

    /* presupuesto: campo 32x32 + import como textura < 1 ms */
    struct timespec ts0, ts1;
    clock_gettime(CLOCK_MONOTONIC, &ts0);
    RL_TEX_Init(3u);
    field_to_rgba(424u, rgba2);
    RL_TEX_AddTexture(rgba2, TW, TH);
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    double ms = (ts1.tv_sec - ts0.tv_sec) * 1000.0 +
                (ts1.tv_nsec - ts0.tv_nsec) / 1e6;
    CHECK(ms < 1.0, "presupuesto: campo 32x32 + textura < 1 ms", "%.4f ms",
          ms);
    RL_TEX_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
