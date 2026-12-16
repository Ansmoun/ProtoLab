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
        double best = 1e9;
        for (int r = 0; r < 5; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int i = 0; i < 200; i++) RLTX_Compose(cv, 128, 128);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = (t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6;
            if (ms / 200.0 < best) best = ms / 200.0;
        }
        double per = best;
        CHECK(per <= 0.05, "presupuesto: 16 decals sobre 128x128 <= 0.05 ms",
              "%.5f ms (min de 5)", per);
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

    /* ---------- anim: canales de animacion por capas ---------- */
    {
        RLTX_Init(1);
        uint8_t tex[8 * 8 * 4];
        memset(tex, 200, sizeof(tex));
        int texId = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal base = { .texId = texId, .u = 0.2f, .v = 0.3f,
                            .w = 0.10f, .h = 0.20f, .rotDeg = 0.0f,
                            .layer = 2, .blend = RLTX_BLEND_ALPHA,
                            .visible = true };
        int dec = RLTX_AddDecal(&base);
        CHECK(dec == 0, "anim: decal base creado", "id=%d", dec);

        RLTX_Anim an = { .decalId = dec, .a = base, .b = base,
                         .duration = 1.0f,
                         .ease = RLTX_EASE_LINEAR, .playing = true };
        an.b.u = 0.8f; an.b.w = 0.30f; an.b.rotDeg = 90.0f;
        int aid = RLTX_AddAnim(&an);
        CHECK(aid == 0 && RLTX_AnimCount() == 1,
              "anim: canal creado", "id=%d n=%d", aid, RLTX_AnimCount());

        /* 0.25 s de ciclo 1 s: fase x=0.25 -> triangulo 0.5 -> MITAD */
        RLTX_AnimTick(0.25f);
        const RLTX_Decal *cur = RLTX_GetDecal(dec);
        CHECK(fabsf(cur->u - 0.5f) < 1e-5f &&
              fabsf(cur->w - 0.20f) < 1e-5f &&
              fabsf(cur->rotDeg - 45.0f) < 1e-4f,
              "anim: 1/4 de ciclo = mitad exacta del recorrido (lineal)",
              "u=%.4f w=%.4f rot=%.2f", cur->u, cur->w, cur->rotDeg);
        CHECK(cur->texId == texId && cur->layer == 2 &&
              cur->blend == RLTX_BLEND_ALPHA && cur->visible,
              "anim: campos fijos salen del keyframe A", "");

        /* 0.25 s mas: x=0.5 -> triangulo 1.0 -> keyframe B exacto */
        RLTX_AnimTick(0.25f);
        cur = RLTX_GetDecal(dec);
        CHECK(fabsf(cur->u - 0.8f) < 1e-5f && fabsf(cur->rotDeg - 90.0f) < 1e-4f,
              "anim: medio ciclo = keyframe B exacto",
              "u=%.4f rot=%.2f", cur->u, cur->rotDeg);

        /* 0.5 s mas: ciclo completo -> vuelve a A */
        RLTX_AnimTick(0.5f);
        cur = RLTX_GetDecal(dec);
        CHECK(fabsf(cur->u - 0.2f) < 1e-5f,
              "anim: ciclo completo = ping-pong de vuelta a A",
              "u=%.4f", cur->u);

        /* easing smooth: canal nuevo, x=0.1 -> tri=0.2 -> smooth=0.104 */
        RLTX_Anim an2 = an;
        an2.ease = RLTX_EASE_SMOOTH;
        RLTX_Decal dA = RLTX_GetDecal(dec) ? *RLTX_GetDecal(dec) : base;
        (void)dA;
        an2.a = base;
        int aid2 = RLTX_AddAnim(&an2);
        /* ponemos el decal en A manualmente para medir solo el canal 2 */
        RLTX_SetDecal(dec, &base);
        RLTX_AnimTick(0.1f);
        cur = RLTX_GetDecal(dec);
        float pexp = 0.2f * 0.2f * (3.0f - 2.0f * 0.2f);
        float uexp = base.u + (an2.b.u - base.u) * pexp;
        CHECK(fabsf(cur->u - uexp) < 1e-4f,
              "anim: easing smooth = smoothstep del triangulo",
              "u=%.4f esp=%.4f", cur->u, uexp);

        /* pausa: sin avance (se pausan TODOS los canales del decal) */
        an2.playing = false;
        RLTX_SetAnim(aid2, &an2);
        RLTX_Anim paused = an; paused.playing = false;
        RLTX_SetAnim(aid, &paused);
        float uBefore = RLTX_GetDecal(dec)->u;
        RLTX_AnimTick(0.3f);
        CHECK(fabsf(RLTX_GetDecal(dec)->u - uBefore) < 1e-6f,
              "anim: pausado no avanza", "");

        /* determinismo: dos band�as identicas = posiciones bit a bit */
        RLTX_Anim an3 = { .decalId = dec, .a = base, .b = an.b,
                          .duration = 1.0f,
                          .ease = RLTX_EASE_LINEAR, .playing = true };
        RLTX_SetAnim(aid2, &an3);
        RLTX_SetDecal(dec, &base);
        RLTX_AnimTick(0.37f);
        float u1 = RLTX_GetDecal(dec)->u;
        RLTX_SetAnim(aid2, &an3);
        RLTX_SetDecal(dec, &base);
        RLTX_AnimTick(0.37f);
        float u2 = RLTX_GetDecal(dec)->u;
        CHECK(u1 == u2, "anim: coreografia repetida bit a bit", "");

        /* honestidad: NULL, duration<=0, ease invalido, id invalido,
         * decalId invalido (no-op), remove */
        CHECK(RLTX_AddAnim(0) == -1, "anim: NULL rechazado", "");
        RLTX_Anim bad = an3; bad.duration = 0.0f;
        CHECK(RLTX_AddAnim(&bad) == -1, "anim: duration 0 rechazada", "");
        bad = an3; bad.ease = (RLTX_Ease)7;
        CHECK(RLTX_AddAnim(&bad) == -1, "anim: ease invalido rechazado", "");
        RLTX_SetAnim(-1, &an3); RLTX_SetAnim(99, &an3);
        RLTX_RemoveAnim(-1); RLTX_RemoveAnim(99);
        RLTX_Anim ghost = an3; ghost.decalId = 42;
        int gid = RLTX_AddAnim(&ghost);
        RLTX_AnimTick(0.1f);
        CHECK(gid >= 0, "anim: decalId invalido = canal dormido (no crashea)", "");
        RLTX_RemoveAnim(gid); RLTX_RemoveAnim(aid2); RLTX_RemoveAnim(aid);
        CHECK(RLTX_AnimCount() == 0, "anim: remove limpia", "");

        /* presupuesto: 16 canales por AnimTick <= 0.01 ms */
        RLTX_Anim many = an3;
        for (int i = 0; i < 16; i++) RLTX_AddAnim(&many);
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLTX_AnimTick(1.0f / 60.0f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.01, "presupuesto: 16 canales por AnimTick <= 0.01 ms",
              "%.5f ms (min de 10)", best);

        RLTX_Shutdown();
    }

    /* ---------- atlas dinamico (v0.7) ---------- */
    {
        RLTX_Init(1);
        /* 3 texturas de distintos tamanos y colores planos */
        enum { A = 64, B = 32, C = 48 };
        static uint8_t tA[A * A * 4], tB[B * B * 4], tC[C * C * 4];
        memset(tA, 200, sizeof(tA));   /* rojo-ish canal 0 */
        memset(tB, 90, sizeof(tB));
        memset(tC, 45, sizeof(tC));
        for (int i = 0; i < A * A; i++) { tA[i*4+0] = 200; tA[i*4+3] = 255; }
        for (int i = 0; i < B * B; i++) { tB[i*4+1] = 90;  tB[i*4+3] = 255; }
        for (int i = 0; i < C * C; i++) { tC[i*4+2] = 45;  tC[i*4+3] = 255; }
        int ia = RLTX_AddTexture(tA, A, A);
        int ib = RLTX_AddTexture(tB, B, B);
        int icc = RLTX_AddTexture(tC, C, C);
        CHECK(ia == 0 && ib == 1 && icc == 2, "atlas: texturas registradas",
              "%d,%d,%d", ia, ib, icc);

        CHECK(RLTX_AtlasBuild() == 0, "atlas: build ok", "");
        CHECK(RLTX_AtlasPixels() != 0 && RLTX_AtlasSize() == 512,
              "atlas: buffer y tamano", "size=%d", RLTX_AtlasSize());

        /* regiones: dentro de limites, sin solape, tamano exacto */
        float u0, v0, w, h;
        float ru[3][4];
        for (int i = 0; i < 3; i++) {
            CHECK(RLTX_AtlasRegion(i, &u0, &v0, &w, &h) == 0,
                  "atlas: region ok", "i=%d", i);
            ru[i][0] = u0; ru[i][1] = v0; ru[i][2] = w; ru[i][3] = h;
            CHECK(u0 >= 0 && v0 >= 0 && u0 + w <= 1.0f && v0 + h <= 1.0f,
                  "atlas: region dentro de limites", "i=%d", i);
        }
        CHECK(fabsf(ru[0][2] - 64.0f / 512.0f) < 1e-6f &&
              fabsf(ru[1][2] - 32.0f / 512.0f) < 1e-6f &&
              fabsf(ru[2][2] - 48.0f / 512.0f) < 1e-6f,
              "atlas: tamano de region exacto", "");
        int overlap = 0;
        for (int i = 0; i < 3 && !overlap; i++)
            for (int j = i + 1; j < 3; j++) {
                float ax0 = ru[i][0], ay0 = ru[i][1], ax1 = ax0 + ru[i][2], ay1 = ay0 + ru[i][3];
                float bx0 = ru[j][0], by0 = ru[j][1], bx1 = bx0 + ru[j][2], by1 = by0 + ru[j][3];
                if (ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1) { overlap = 1; break; }
            }
        CHECK(!overlap, "atlas: regiones SIN solape", "");

        /* pixeles: origen y centro de cada region = textura fuente */
        const uint8_t *at = RLTX_AtlasPixels();
        int ok_px = 1;
        int srcs[3] = { ia, ib, icc };
        int dims[3][2] = { { A, A }, { B, B }, { C, C } };
        for (int i = 0; i < 3 && ok_px; i++) {
            int px0 = (int)(ru[i][0] * 512), py0 = (int)(ru[i][1] * 512);
            const uint8_t *src = RLTX_TexturePixels(srcs[i]);
            int tw = dims[i][0], th = dims[i][1];
            for (int k = 0; k < 4; k++) {
                if (at[((size_t)py0 * 512 + px0) * 4 + k] != src[k]) ok_px = 0;
                int mx = tw / 2, my = th / 2;
                if (at[((size_t)(py0 + my) * 512 + px0 + mx) * 4 + k]
                    != src[((size_t)my * tw + mx) * 4 + k]) ok_px = 0;
            }
        }
        CHECK(ok_px, "atlas: pixeles de cada region = fuente (origen y centro)", "");

        /* determinismo: rebuild = mismos bytes */
        static uint8_t snap[512 * 512 * 4];
        memcpy(snap, at, sizeof(snap));
        RLTX_AtlasBuild();
        CHECK(memcmp(snap, RLTX_AtlasPixels(), sizeof(snap)) == 0,
              "atlas: rebuild determinista bit a bit", "");

        /* honestidad: sin texturas / id invalido / sin build */
        CHECK(RLTX_AtlasRegion(-1, &u0, &v0, &w, &h) == -1 &&
              RLTX_AtlasRegion(99, &u0, &v0, &w, &h) == -1,
              "atlas: id invalido honesto", "");
        RLTX_Shutdown();
        CHECK(RLTX_AtlasBuild() == -1 && RLTX_AtlasPixels() == 0,
              "atlas: bandeja vacia = -1", "");
        RLTX_Init(1);

        /* presupuesto: 8 texturas de 128x128 (2 shelves) <= 1 ms */
        static uint8_t big[128 * 128 * 4];
        memset(big, 7, sizeof(big));
        for (int i = 0; i < 8; i++) RLTX_AddTexture(big, 128, 128);
        RLTX_AtlasBuild();
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLTX_AtlasBuild();
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 1.0, "presupuesto: atlas 8x128x128 <= 1 ms",
              "%.4f ms (min de 10)", best);

        RLTX_Shutdown();
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
