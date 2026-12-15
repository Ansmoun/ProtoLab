/* test_core.c — oraculo de Texturas/decals (5): determinista, con numeros. */
#define _POSIX_C_SOURCE 199309L
#include "../src/rltx.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-50s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-50s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

/* textura de prueba 8x8: cuadrado rojo opaco con borde transparente */
static void makeTex8(uint8_t *px) {
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int i = (y*8+x)*4;
            int edge = (x == 0 || y == 0 || x == 7 || y == 7);
            px[i+0] = 220; px[i+1] = 40; px[i+2] = 40;
            px[i+3] = edge ? 0 : 255;
        }
}

int main(void) {
    printf("== Texturas (5): oraculo del nucleo ==\n");

    uint8_t tex[8*8*4];
    makeTex8(tex);

    /* ---------- 1. texturas: alta, tamano, pixeles ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        CHECK(t == 0, "importar textura RGBA 8x8", "id=%d", t);
        int w = 0, h = 0;
        RLTX_TextureSize(t, &w, &h);
        CHECK(w == 8 && h == 8, "tamano registrado", "%dx%d", w, h);
        CHECK(RLTX_TexturePixels(t)[4] == 220, "pixeles intactos", "r=%d",
              RLTX_TexturePixels(t)[4]);
        CHECK(RLTX_AddTexture(tex, 200, 8) == -1, "rechaza textura > MAX_TEXSIZE", "");
    }

    /* ---------- 2. decal: alta y transform en vivo ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = t, .u = 0.5f, .v = 0.5f,
                         .w = 0.25f, .h = 0.25f, .rotDeg = 0,
                         .layer = 1, .blend = RLTX_BLEND_ALPHA, .visible = true };
        int id = RLTX_AddDecal(&d);
        CHECK(id == 0, "alta de decal", "id=%d", id);
        RLTX_Decal e = d; e.rotDeg = 45; e.w = 0.5f;
        RLTX_SetDecal(id, &e);
        CHECK(fabsf(RLTX_GetDecal(id)->rotDeg - 45.0f) < 1e-6f &&
              fabsf(RLTX_GetDecal(id)->w - 0.5f) < 1e-6f,
              "transform editado EN VIVO", "rot=%.0f w=%.2f",
              RLTX_GetDecal(id)->rotDeg, RLTX_GetDecal(id)->w);
        e.texId = 99;
        RLTX_SetDecal(id, &e);
        CHECK(RLTX_GetDecal(id)->texId != 99, "rechaza textura inexistente", "");
    }

    /* ---------- 3. picking: el mas alto gana, rotacion cuenta ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal a = { .texId = t, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                         .rotDeg = 0, .layer = 1, .blend = 0, .visible = true };
        RLTX_Decal b = a; b.layer = 5; b.u = 0.55f;
        int ia = RLTX_AddDecal(&a), ib = RLTX_AddDecal(&b);
        CHECK(RLTX_Pick(0.55f, 0.5f) == ib, "picking: el de capa mas alta", "id=%d",
              RLTX_Pick(0.55f, 0.5f));
        CHECK(RLTX_Pick(0.37f, 0.5f) == ia, "picking: fuera del segundo, el primero",
              "id=%d", RLTX_Pick(0.37f, 0.5f));
        CHECK(RLTX_Pick(0.1f, 0.1f) == -1, "picking: vacio", "");
        b.visible = false;
        RLTX_SetDecal(ib, &b);
        CHECK(RLTX_Pick(0.55f, 0.5f) == ia, "invisible no se pica", "");
        /* rotado 90: el rectangulo se mantiene (cuadrado) pero el punto
         * (u+0.2h, v) entra solo si rotacion no cuenta... con rot 90 y w=h
         * el hit es igual; probamos con rectangulo alargado */
        RLTX_Decal c = a; c.w = 0.4f; c.h = 0.1f; c.rotDeg = 90;
        int ic = RLTX_AddDecal(&c);
        CHECK(RLTX_Pick(0.5f, 0.5f + 0.15f) == ic,
              "picking: rotacion 90 aplica al hit", "id=%d", RLTX_Pick(0.5f, 0.65f));
        (void)ic;
    }

    /* ---------- 4. compositor: pinta donde debe, blending ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = t, .u = 0.5f, .v = 0.5f, .w = 0.5f, .h = 0.5f,
                         .rotDeg = 0, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                         .visible = true };
        RLTX_AddDecal(&d);
        uint8_t cv[64*64*4];
        memset(cv, 0, sizeof(cv));
        RLTX_Compose(cv, 64, 64);
        int centro = (32*64+32)*4, esquina = (2*64+2)*4;
        CHECK(cv[centro+0] == 220 && cv[centro+1] == 40,
              "compose: centro pintado del decal", "rgb=(%d,%d,%d)",
              cv[centro], cv[centro+1], cv[centro+2]);
        CHECK(cv[esquina+0] == 0 && cv[esquina+1] == 0,
              "compose: esquina del lienzo intacta", "");
        /* aditivo sobre gris: suma */
        RLTX_Decal e = d; e.blend = RLTX_BLEND_ADD;
        RLTX_SetDecal(0, &e);
        uint8_t cv2[64*64*4];
        for (int i = 0; i < 64*64*4; i += 4) {
            cv2[i]=100; cv2[i+1]=100; cv2[i+2]=100; cv2[i+3]=255;
        }
        RLTX_Compose(cv2, 64, 64);
        CHECK(cv2[centro+0] == 255 && cv2[centro+1] == 140,
              "compose: blending ADITIVO suma (100+220 -> 255, 100+40 -> 140)",
              "r=%d g=%d", cv2[centro], cv2[centro+1]);
    }

    /* ---------- 5. persistencia: Save/Load idempotente ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = t, .u = 0.3f, .v = 0.7f, .w = 0.2f, .h = 0.4f,
                         .rotDeg = 33.5f, .layer = 7,
                         .blend = RLTX_BLEND_MUL, .visible = true };
        int id = RLTX_AddDecal(&d);
        CHECK(RLTX_Save("/tmp/rltx_test.bin") == 0, "Save = 0", "");
        uint8_t before[64*64*4];
        memset(before, 7, sizeof(before));
        RLTX_Compose(before, 64, 64);
        RLTX_Init(2);
        CHECK(RLTX_DecalCount() == 0, "reinicio limpia la bandeja", "");
        CHECK(RLTX_Load("/tmp/rltx_test.bin") == 0, "Load = 0", "");
        const RLTX_Decal *r = RLTX_GetDecal(id);
        CHECK(r && fabsf(r->rotDeg - 33.5f) < 1e-5f && r->layer == 7
              && r->blend == RLTX_BLEND_MUL && fabsf(r->u - 0.3f) < 1e-5f,
              "transform restaurado EXACTO", "rot=%.1f layer=%d",
              r->rotDeg, r->layer);
        CHECK(RLTX_TextureCount() == 1 && RLTX_TextureSize(0, 0, 0) == 0,
              "textura importada persiste", "n=%d", RLTX_TextureCount());
        uint8_t after[64*64*4];
        memset(after, 7, sizeof(after));
        RLTX_Compose(after, 64, 64);
        CHECK(memcmp(before, after, sizeof(before)) == 0,
              "compose igual antes y despues del Load (memcmp=0)", "");
        CHECK(RLTX_Load("/tmp/rltx_noexiste.bin") == -1, "archivo ausente = -1", "");
        /* corrupcion: magic roto */
        FILE *f = fopen("/tmp/rltx_test.bin", "r+b");
        if (f) { fseek(f, 0, SEEK_SET); fputc('X', f); fclose(f); }
        CHECK(RLTX_Load("/tmp/rltx_test.bin") == -2, "magic corrupto = -2", "");
        remove("/tmp/rltx_test.bin");
    }

    /* ---------- 6. presupuesto: compose 16 decals 128x128 <= 0.05 ms --- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        for (int i = 0; i < 16; i++) {
            RLTX_Decal d = { .texId = t, .u = 0.2f + 0.05f*(i%8), .v = 0.2f + 0.06f*(i/8),
                             .w = 0.22f, .h = 0.22f, .rotDeg = 10.0f*i,
                             .layer = i, .blend = RLTX_BLEND_ALPHA, .visible = true };
            RLTX_AddDecal(&d);
        }
        uint8_t cv[128*128*4];
        memset(cv, 0, sizeof(cv));
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++) RLTX_Compose(cv, 128, 128);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = (t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6;
        double per = ms / 500.0;
        CHECK(per <= 0.05, "presupuesto: 16 decals sobre 128x128 <= 0.05 ms",
              "%.5f ms", per);
        RLTX_SetQuality(0);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++) RLTX_Compose(cv, 128, 128);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms0 = (t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6;
        printf("  INFO calidad 0 (paso 4): %.5f ms\n", ms0/500.0);
        CHECK(ms0 / 500.0 <= per * 1.2f, "calidad 0 no cuesta mas que calidad 3",
              "q0=%.5f q3=%.5f", ms0/500.0, per);
    }

    /* ---------- 7. limites ---------- */
    {
        RLTX_Init(1);
        int t = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = t, .u = .5f, .v = .5f, .w = .1f, .h = .1f,
                         .rotDeg = 0, .layer = 0, .blend = 0, .visible = true };
        int last = 0;
        for (int i = 0; i < RLTX_MAX_DECALS; i++) last = RLTX_AddDecal(&d);
        CHECK(last == RLTX_MAX_DECALS-1 && RLTX_AddDecal(&d) == -1,
              "sin malloc: rechaza decal extra", "max=%d", RLTX_MAX_DECALS);
        d.texId = 99;
        CHECK(RLTX_AddDecal(&d) == -1, "rechaza decal con textura inexistente", "");
        CHECK(RLTX_GetDecal(RLTX_MAX_DECALS+2) == 0, "GetDecal fuera de rango seguro", "");
        RLTX_SetDecal(RLTX_MAX_DECALS+2, &d);
        RLTX_RemoveDecal(RLTX_MAX_DECALS+2);
        RLTX_Pick(2.0f, -1.0f);
        RLTX_Compose(0, 0, 0);
        CHECK(1, "operaciones fuera de rango no crashean", "");
        RLTX_Shutdown();
        RLTX_Compose(0, 0, 0);
        RLTX_Pick(0.5f, 0.5f);
        CHECK(1, "shutdown: operaciones post-shutdown no crashean", "");
    }

    /* ---- modo envolver (wrap toroidal) ---- */
    {
        RLTX_Init(7);
        uint8_t w1px[4] = { 255, 255, 255, 255 };   /* 1x1 blanca opaca */
        int tid = RLTX_AddTexture(w1px, 1, 1);
        CHECK(tid >= 0, "wrap: textura 1x1 blanca añadida", "id=%d", tid);

        int W = 64, H = 64;
        static uint8_t cvA[64 * 64 * 4], cvB[64 * 64 * 4];

        /* IDENTIDAD: decal completamente dentro -> wrap NO cambia nada */
        RLTX_Decal in = { .texId = tid, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                          .rotDeg = 30, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                          .visible = true, .wrap = false };
        RLTX_AddDecal(&in);
        RLTX_Decal inW = in; inW.wrap = true;
        RLTX_AddDecal(&inW);
        memset(cvA, 0, sizeof(cvA)); memset(cvB, 0, sizeof(cvB));
        RLTX_Compose(cvA, W, H);          /* solo el sin wrap */
        /* comparar: el decal con wrap debe pintar exactamente los mismos
         * pixeles que el sin wrap (componemos uno por uno) */
        static uint8_t cvOnly[64 * 64 * 4], cvOnlyW[64 * 64 * 4];
        RLTX_SetDecal(1, &(RLTX_Decal){ .visible = false });
        memset(cvOnly, 0, sizeof(cvOnly));
        RLTX_Compose(cvOnly, W, H);
        RLTX_SetDecal(0, &(RLTX_Decal){ .visible = false });
        RLTX_SetDecal(1, &inW);
        memset(cvOnlyW, 0, sizeof(cvOnlyW));
        RLTX_Compose(cvOnlyW, W, H);
        CHECK(memcmp(cvOnly, cvOnlyW, sizeof(cvOnly)) == 0,
              "wrap: quad dentro del lienzo = identidad bit a bit", "");

        /* ENVOLVER: decal centrado en la esquina (0,0) medio fuera:
         * sin wrap se recorta (menos pixeles); con wrap aparece por la
         * esquina opuesta (w-1,h-1) */
        RLTX_Decal cor = { .texId = tid, .u = 0.0f, .v = 0.0f, .w = 0.4f, .h = 0.4f,
                           .rotDeg = 0, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                           .visible = true, .wrap = false };
        RLTX_SetDecal(0, &cor);
        RLTX_SetDecal(1, &(RLTX_Decal){ .visible = false });
        memset(cvA, 0, sizeof(cvA));
        RLTX_Compose(cvA, W, H);
        int litA = 0;
        for (size_t i = 0; i < sizeof(cvA); i += 4)
            if (cvA[i] == 255) litA++;

        RLTX_Decal corW = cor; corW.wrap = true;
        RLTX_SetDecal(0, &corW);
        memset(cvB, 0, sizeof(cvB));
        RLTX_Compose(cvB, W, H);
        int litB = 0, opCorner = 0;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                size_t i = ((size_t)y * W + x) * 4;
                if (cvB[i] == 255) {
                    litB++;
                    if (x >= W - 8 && y >= H - 8) opCorner++;
                }
            }
        CHECK(litB > litA,
              "wrap: el decal fuera del borde pinta MAS que el recortado",
              "recortado=%d envuelto=%d", litA, litB);
        CHECK(opCorner > 8,
              "wrap: la parte sobrante aparece en la esquina opuesta",
              "%d px en (w-1,h-1)", opCorner);

        /* simetria toroidal: lo que sale por arriba entra por abajo
         * (fila 0 y fila H-1 iluminadas a la vez cerca del borde izq) */
        int row0 = 0, rowLast = 0;
        for (int x = 0; x < 8; x++) {
            if (cvB[((size_t)0 * W + x) * 4] == 255) row0++;
            if (cvB[((size_t)(H - 1) * W + x) * 4] == 255) rowLast++;
        }
        CHECK(row0 > 0 && rowLast > 0,
              "wrap: toroidal real (primer y ultimo borde tocados)",
              "row0=%d rowLast=%d", row0, rowLast);

        /* determinismo: mismo compose = mismos bytes */
        static uint8_t cvC[64 * 64 * 4];
        memset(cvC, 0, sizeof(cvC));
        RLTX_Compose(cvC, W, H);
        CHECK(memcmp(cvB, cvC, sizeof(cvB)) == 0,
              "wrap: compose determinista bit a bit", "");

        RLTX_Shutdown();
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
