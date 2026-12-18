/* test_core.c — oráculo de Texturas/decals (5) sobre gtest (framework de
 * la casa). Migración F0: mismos escenarios que el oráculo clásico,
 * contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode decide).
 * NUEVO en F0: golden byte a byte de un Compose en disco + presupuestos
 * con GT_Budget (límite duro). Determinista, sin reloj en la lógica. */
#include "../src/rltx.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* bajo ASan/UBSan los tiempos se multiplican ~x7: límites x2 (holgura
 * documentada en docs/DISENO.md y ultima_corrida.log) */
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 2
#else
#define ASAN_X 1
#endif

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
    GTTester* t = GT_New("texturas oraculo");
    uint8_t tex[8*8*4];
    makeTex8(tex);

    /* ---------- 1. texturas: alta, tamano, pixeles ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        GT_CheckEqI64(t, texid, 0, "importar textura RGBA 8x8");
        int w = 0, h = 0;
        RLTX_TextureSize(texid, &w, &h);
        GT_Check(t, w == 8 && h == 8, "tamaño registrado 8x8");
        GT_CheckEqI64(t, RLTX_TexturePixels(texid)[4], 220, "píxeles intactos");
        GT_CheckEqI64(t, RLTX_AddTexture(tex, 200, 8), -1,
                      "rechaza textura > MAX_TEXSIZE");
    }

    /* ---------- 2. decal: alta y transform en vivo ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = texid, .u = 0.5f, .v = 0.5f,
                         .w = 0.25f, .h = 0.25f, .rotDeg = 0,
                         .layer = 1, .blend = RLTX_BLEND_ALPHA, .visible = true };
        int id = RLTX_AddDecal(&d);
        GT_CheckEqI64(t, id, 0, "alta de decal");
        RLTX_Decal e = d; e.rotDeg = 45; e.w = 0.5f;
        RLTX_SetDecal(id, &e);
        GT_Check(t, fabsf(RLTX_GetDecal(id)->rotDeg - 45.0f) < 1e-6f &&
                    fabsf(RLTX_GetDecal(id)->w - 0.5f) < 1e-6f,
                 "transform editado EN VIVO");
        e.texId = 99;
        RLTX_SetDecal(id, &e);
        GT_Check(t, RLTX_GetDecal(id)->texId != 99,
                 "rechaza textura inexistente");
    }

    /* ---------- 3. picking: el mas alto gana, rotacion cuenta ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal a = { .texId = texid, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                         .rotDeg = 0, .layer = 1, .blend = 0, .visible = true };
        RLTX_Decal b = a; b.layer = 5; b.u = 0.55f;
        int ia = RLTX_AddDecal(&a), ib = RLTX_AddDecal(&b);
        GT_CheckEqI64(t, RLTX_Pick(0.55f, 0.5f), ib, "picking: capa más alta");
        GT_CheckEqI64(t, RLTX_Pick(0.37f, 0.5f), ia,
                      "picking: fuera del segundo, el primero");
        GT_CheckEqI64(t, RLTX_Pick(0.1f, 0.1f), -1, "picking: vacío");
        b.visible = false;
        RLTX_SetDecal(ib, &b);
        GT_CheckEqI64(t, RLTX_Pick(0.55f, 0.5f), ia, "invisible no se pica");
        RLTX_Decal c = a; c.w = 0.4f; c.h = 0.1f; c.rotDeg = 90;
        int ic = RLTX_AddDecal(&c);
        GT_CheckEqI64(t, RLTX_Pick(0.5f, 0.5f + 0.15f), ic,
                      "picking: rotación 90 aplica al hit");
        (void)ic;
    }

    /* ---------- 4. compositor: pinta donde debe, blending ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = texid, .u = 0.5f, .v = 0.5f, .w = 0.5f, .h = 0.5f,
                         .rotDeg = 0, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                         .visible = true };
        RLTX_AddDecal(&d);
        uint8_t cv[64*64*4];
        memset(cv, 0, sizeof(cv));
        RLTX_Compose(cv, 64, 64);
        int centro = (32*64+32)*4, esquina = (2*64+2)*4;
        GT_Check(t, cv[centro+0] == 220 && cv[centro+1] == 40,
                 "compose: centro pintado del decal");
        GT_Check(t, cv[esquina+0] == 0 && cv[esquina+1] == 0,
                 "compose: esquina del lienzo intacta");
        RLTX_Decal e = d; e.blend = RLTX_BLEND_ADD;
        RLTX_SetDecal(0, &e);
        uint8_t cv2[64*64*4];
        for (int i = 0; i < 64*64*4; i += 4) {
            cv2[i]=100; cv2[i+1]=100; cv2[i+2]=100; cv2[i+3]=255;
        }
        RLTX_Compose(cv2, 64, 64);
        GT_Check(t, cv2[centro+0] == 255 && cv2[centro+1] == 140,
                 "compose: blending ADITIVO suma (100+220, 100+40)");
    }

    /* ---------- 5. persistencia: Save/Load idempotente ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = texid, .u = 0.3f, .v = 0.7f, .w = 0.2f, .h = 0.4f,
                         .rotDeg = 33.5f, .layer = 7,
                         .blend = RLTX_BLEND_MUL, .visible = true };
        int id = RLTX_AddDecal(&d);
        GT_CheckEqI64(t, RLTX_Save("/tmp/rltx_test.bin"), 0, "Save = 0");
        uint8_t before[64*64*4];
        memset(before, 7, sizeof(before));
        RLTX_Compose(before, 64, 64);
        RLTX_Init(2);
        GT_CheckEqI64(t, RLTX_DecalCount(), 0, "reinicio limpia la bandeja");
        GT_CheckEqI64(t, RLTX_Load("/tmp/rltx_test.bin"), 0, "Load = 0");
        const RLTX_Decal *r = RLTX_GetDecal(id);
        GT_Check(t, r && fabsf(r->rotDeg - 33.5f) < 1e-5f && r->layer == 7
                     && r->blend == RLTX_BLEND_MUL && fabsf(r->u - 0.3f) < 1e-5f,
                 "transform restaurado EXACTO");
        GT_Check(t, RLTX_TextureCount() == 1 && RLTX_TextureSize(0, 0, 0) == 0,
                 "textura importada persiste");
        uint8_t after[64*64*4];
        memset(after, 7, sizeof(after));
        RLTX_Compose(after, 64, 64);
        GT_CheckBytes(t, before, after, sizeof(before),
                      "compose igual antes y después del Load");
        GT_CheckEqI64(t, RLTX_Load("/tmp/rltx_noexiste.bin"), -1,
                      "archivo ausente = -1");
        FILE *f = fopen("/tmp/rltx_test.bin", "r+b");
        if (f) { fseek(f, 0, SEEK_SET); fputc('X', f); fclose(f); }
        GT_CheckEqI64(t, RLTX_Load("/tmp/rltx_test.bin"), -2,
                      "magic corrupto = -2");
        remove("/tmp/rltx_test.bin");
    }

    /* ---------- 6. presupuesto: compose con GT_Budget (límite duro) --- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        for (int i = 0; i < 16; i++) {
            RLTX_Decal d = { .texId = texid, .u = 0.2f + 0.05f*(i%8),
                             .v = 0.2f + 0.06f*(i/8),
                             .w = 0.22f, .h = 0.22f, .rotDeg = 10.0f*i,
                             .layer = i, .blend = RLTX_BLEND_ALPHA, .visible = true };
            RLTX_AddDecal(&d);
        }
        uint8_t cv[128*128*4];
        memset(cv, 0, sizeof(cv));
        double per = 1e9;
        for (int r = 0; r < 5; r++) { /* min de 5 tandas (método de la casa) */
            double t0 = GT_NowMs();
            for (int i = 0; i < 200; i++) RLTX_Compose(cv, 128, 128);
            double ms = (GT_NowMs() - t0) / 200.0;
            if (ms < per)
                per = ms;
        }
        GT_Budget(t, "compose 16 decals 128x128", per, 0.12 * ASAN_X);
        printf("presupuesto: compose 16 decals 128x128 = %.5f ms (<= 0.12)\n",
               per);
        RLTX_SetQuality(0);
        double t0 = GT_NowMs();
        for (int i = 0; i < 500; i++) RLTX_Compose(cv, 128, 128);
        double ms0 = (GT_NowMs() - t0) / 500.0;
        GT_Check(t, ms0 <= per * 1.2f,
                 "calidad 0 no cuesta más que calidad 3");
        RLTX_Shutdown();
    }

    /* ---------- 7. limites ---------- */
    {
        RLTX_Init(1);
        int texid = RLTX_AddTexture(tex, 8, 8);
        RLTX_Decal d = { .texId = texid, .u = .5f, .v = .5f, .w = .1f, .h = .1f,
                         .rotDeg = 0, .layer = 0, .blend = 0, .visible = true };
        int last = 0;
        for (int i = 0; i < RLTX_MAX_DECALS; i++) last = RLTX_AddDecal(&d);
        GT_Check(t, last == RLTX_MAX_DECALS-1 && RLTX_AddDecal(&d) == -1,
                 "sin malloc: rechaza decal extra");
        d.texId = 99;
        GT_CheckEqI64(t, RLTX_AddDecal(&d), -1,
                      "rechaza decal con textura inexistente");
        GT_Check(t, RLTX_GetDecal(RLTX_MAX_DECALS+2) == 0,
                 "GetDecal fuera de rango seguro");
        RLTX_SetDecal(RLTX_MAX_DECALS+2, &d);
        RLTX_RemoveDecal(RLTX_MAX_DECALS+2);
        RLTX_Pick(2.0f, -1.0f);
        RLTX_Compose(0, 0, 0);
        GT_Check(t, true, "operaciones fuera de rango no crashean");
        RLTX_Shutdown();
        RLTX_Compose(0, 0, 0);
        RLTX_Pick(0.5f, 0.5f);
        GT_Check(t, true, "shutdown: operaciones post-shutdown no crashean");
    }

    /* ---- modo envolver (wrap toroidal) ---- */
    {
        RLTX_Init(7);
        uint8_t w1px[4] = { 255, 255, 255, 255 };
        int tid = RLTX_AddTexture(w1px, 1, 1);
        GT_Check(t, tid >= 0, "wrap: textura 1x1 blanca añadida");

        int W = 64, H = 64;
        static uint8_t cvA[64 * 64 * 4], cvB[64 * 64 * 4];

        RLTX_Decal in = { .texId = tid, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                          .rotDeg = 30, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                          .visible = true, .wrap = false };
        RLTX_AddDecal(&in);
        RLTX_Decal inW = in; inW.wrap = true;
        RLTX_AddDecal(&inW);
        memset(cvA, 0, sizeof(cvA)); memset(cvB, 0, sizeof(cvB));
        RLTX_Compose(cvA, W, H);
        static uint8_t cvOnly[64 * 64 * 4], cvOnlyW[64 * 64 * 4];
        RLTX_SetDecal(1, &(RLTX_Decal){ .visible = false });
        memset(cvOnly, 0, sizeof(cvOnly));
        RLTX_Compose(cvOnly, W, H);
        RLTX_SetDecal(0, &(RLTX_Decal){ .visible = false });
        RLTX_SetDecal(1, &inW);
        memset(cvOnlyW, 0, sizeof(cvOnlyW));
        RLTX_Compose(cvOnlyW, W, H);
        GT_CheckBytes(t, cvOnly, cvOnlyW, sizeof(cvOnly),
                      "wrap: quad dentro del lienzo = identidad bit a bit");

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
        GT_Check(t, litB > litA,
                 "wrap: el decal fuera del borde pinta MÁS que el recortado");
        GT_Check(t, opCorner > 8,
                 "wrap: la parte sobrante aparece en la esquina opuesta");

        int row0 = 0, rowLast = 0;
        for (int x = 0; x < 8; x++) {
            if (cvB[((size_t)0 * W + x) * 4] == 255) row0++;
            if (cvB[((size_t)(H - 1) * W + x) * 4] == 255) rowLast++;
        }
        GT_Check(t, row0 > 0 && rowLast > 0,
                 "wrap: toroidal real (primer y último borde tocados)");

        static uint8_t cvC[64 * 64 * 4];
        memset(cvC, 0, sizeof(cvC));
        RLTX_Compose(cvC, W, H);
        GT_CheckBytes(t, cvB, cvC, sizeof(cvB),
                      "wrap: compose determinista bit a bit");

        /* F0: golden byte a byte del compose con wrap en disco */
        GT_Golden(t, "tests/golden/compose_wrap_v1.bin", cvB, sizeof(cvB));

        RLTX_Shutdown();
    }

    /* ---------- anim: canales de animacion por capas ---------- */
    {
        RLTX_Init(1);
        uint8_t texA[8 * 8 * 4];
        memset(texA, 200, sizeof(texA));
        int texId = RLTX_AddTexture(texA, 8, 8);
        RLTX_Decal base = { .texId = texId, .u = 0.2f, .v = 0.3f,
                            .w = 0.10f, .h = 0.20f, .rotDeg = 0.0f,
                            .layer = 2, .blend = RLTX_BLEND_ALPHA,
                            .visible = true };
        int dec = RLTX_AddDecal(&base);
        GT_CheckEqI64(t, dec, 0, "anim: decal base creado");

        RLTX_Anim an = { .decalId = dec, .a = base, .b = base,
                         .duration = 1.0f,
                         .ease = RLTX_EASE_LINEAR, .playing = true };
        an.b.u = 0.8f; an.b.w = 0.30f; an.b.rotDeg = 90.0f;
        int aid = RLTX_AddAnim(&an);
        GT_Check(t, aid == 0 && RLTX_AnimCount() == 1, "anim: canal creado");

        RLTX_AnimTick(0.25f);
        const RLTX_Decal *cur = RLTX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.5f) < 1e-5f &&
                    fabsf(cur->w - 0.20f) < 1e-5f &&
                    fabsf(cur->rotDeg - 45.0f) < 1e-4f,
                 "anim: 1/4 de ciclo = mitad exacta (lineal)");
        GT_Check(t, cur->texId == texId && cur->layer == 2 &&
                    cur->blend == RLTX_BLEND_ALPHA && cur->visible,
                 "anim: campos fijos salen del keyframe A");

        RLTX_AnimTick(0.25f);
        cur = RLTX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.8f) < 1e-5f && fabsf(cur->rotDeg - 90.0f) < 1e-4f,
                 "anim: medio ciclo = keyframe B exacto");

        RLTX_AnimTick(0.5f);
        cur = RLTX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.2f) < 1e-5f,
                 "anim: ciclo completo = ping-pong de vuelta a A");

        RLTX_Anim an2 = an;
        an2.ease = RLTX_EASE_SMOOTH;
        an2.a = base;
        int aid2 = RLTX_AddAnim(&an2);
        RLTX_SetDecal(dec, &base);
        RLTX_AnimTick(0.1f);
        cur = RLTX_GetDecal(dec);
        float pexp = 0.2f * 0.2f * (3.0f - 2.0f * 0.2f);
        float uexp = base.u + (an2.b.u - base.u) * pexp;
        GT_Check(t, fabsf(cur->u - uexp) < 1e-4f,
                 "anim: easing smooth = smoothstep del triángulo");

        an2.playing = false;
        RLTX_SetAnim(aid2, &an2);
        RLTX_Anim paused = an; paused.playing = false;
        RLTX_SetAnim(aid, &paused);
        float uBefore = RLTX_GetDecal(dec)->u;
        RLTX_AnimTick(0.3f);
        GT_Check(t, fabsf(RLTX_GetDecal(dec)->u - uBefore) < 1e-6f,
                 "anim: pausado no avanza");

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
        GT_Check(t, u1 == u2, "anim: coreografía repetida bit a bit");

        GT_CheckEqI64(t, RLTX_AddAnim(0), -1, "anim: NULL rechazado");
        RLTX_Anim bad = an3; bad.duration = 0.0f;
        GT_CheckEqI64(t, RLTX_AddAnim(&bad), -1, "anim: duration 0 rechazada");
        bad = an3; bad.ease = (RLTX_Ease)7;
        GT_CheckEqI64(t, RLTX_AddAnim(&bad), -1, "anim: ease inválido rechazado");
        RLTX_SetAnim(-1, &an3); RLTX_SetAnim(99, &an3);
        RLTX_RemoveAnim(-1); RLTX_RemoveAnim(99);
        RLTX_Anim ghost = an3; ghost.decalId = 42;
        int gid = RLTX_AddAnim(&ghost);
        RLTX_AnimTick(0.1f);
        GT_Check(t, gid >= 0,
                 "anim: decalId inválido = canal dormido (no crashea)");
        RLTX_RemoveAnim(gid); RLTX_RemoveAnim(aid2); RLTX_RemoveAnim(aid);
        GT_CheckEqI64(t, RLTX_AnimCount(), 0, "anim: remove limpia");

        /* presupuesto: 16 canales por AnimTick con GT_Budget */
        RLTX_Anim many = an3;
        for (int i = 0; i < 16; i++) RLTX_AddAnim(&many);
        double t0 = GT_NowMs();
        for (int r = 0; r < 100; r++)
            RLTX_AnimTick(1.0f / 60.0f);
        double best = (GT_NowMs() - t0) / 100.0;
        GT_Budget(t, "AnimTick 16 canales", best, 0.01 * ASAN_X);
        printf("presupuesto: AnimTick 16 canales = %.5f ms (<= 0.01)\n", best);

        RLTX_Shutdown();
    }

    /* ---------- atlas dinamico (v0.7) ---------- */
    {
        RLTX_Init(1);
        enum { A = 64, B = 32, C = 48 };
        static uint8_t tA[A * A * 4], tB[B * B * 4], tC[C * C * 4];
        for (int i = 0; i < A * A; i++) { tA[i*4+0] = 200; tA[i*4+3] = 255; }
        for (int i = 0; i < B * B; i++) { tB[i*4+1] = 90;  tB[i*4+3] = 255; }
        for (int i = 0; i < C * C; i++) { tC[i*4+2] = 45;  tC[i*4+3] = 255; }
        int ia = RLTX_AddTexture(tA, A, A);
        int ib = RLTX_AddTexture(tB, B, B);
        int icc = RLTX_AddTexture(tC, C, C);
        GT_Check(t, ia == 0 && ib == 1 && icc == 2, "atlas: texturas registradas");

        GT_CheckEqI64(t, RLTX_AtlasBuild(), 0, "atlas: build ok");
        GT_Check(t, RLTX_AtlasPixels() != 0 && RLTX_AtlasSize() == 512,
                 "atlas: buffer y tamaño");

        float u0, v0, w, h;
        float ru[3][4];
        for (int i = 0; i < 3; i++) {
            GT_CheckEqI64(t, RLTX_AtlasRegion(i, &u0, &v0, &w, &h), 0,
                          "atlas: region ok");
            ru[i][0] = u0; ru[i][1] = v0; ru[i][2] = w; ru[i][3] = h;
            GT_Check(t, u0 >= 0 && v0 >= 0 && u0 + w <= 1.0f && v0 + h <= 1.0f,
                     "atlas: region dentro de límites");
        }
        GT_Check(t, fabsf(ru[0][2] - 64.0f / 512.0f) < 1e-6f &&
                    fabsf(ru[1][2] - 32.0f / 512.0f) < 1e-6f &&
                    fabsf(ru[2][2] - 48.0f / 512.0f) < 1e-6f,
                 "atlas: tamaño de región exacto");
        int overlap = 0;
        for (int i = 0; i < 3 && !overlap; i++)
            for (int j = i + 1; j < 3; j++) {
                float ax0 = ru[i][0], ay0 = ru[i][1], ax1 = ax0 + ru[i][2], ay1 = ay0 + ru[i][3];
                float bx0 = ru[j][0], by0 = ru[j][1], bx1 = bx0 + ru[j][2], by1 = by0 + ru[j][3];
                if (ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1) { overlap = 1; break; }
            }
        GT_Check(t, !overlap, "atlas: regiones SIN solape");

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
        GT_Check(t, ok_px,
                 "atlas: píxeles de cada región = fuente (origen y centro)");

        static uint8_t snap[512 * 512 * 4];
        memcpy(snap, at, sizeof(snap));
        RLTX_AtlasBuild();
        GT_CheckBytes(t, snap, RLTX_AtlasPixels(), sizeof(snap),
                      "atlas: rebuild determinista bit a bit");

        GT_Check(t, RLTX_AtlasRegion(-1, &u0, &v0, &w, &h) == -1 &&
                    RLTX_AtlasRegion(99, &u0, &v0, &w, &h) == -1,
                 "atlas: id inválido honesto");
        RLTX_Shutdown();
        GT_Check(t, RLTX_AtlasBuild() == -1 && RLTX_AtlasPixels() == 0,
                 "atlas: bandeja vacía = -1");
        RLTX_Init(1);

        /* presupuesto: 8 texturas de 128x128 (2 shelves) con GT_Budget */
        static uint8_t big[128 * 128 * 4];
        memset(big, 7, sizeof(big));
        for (int i = 0; i < 8; i++) RLTX_AddTexture(big, 128, 128);
        RLTX_AtlasBuild();
        double t0 = GT_NowMs();
        for (int r = 0; r < 50; r++)
            RLTX_AtlasBuild();
        double bms = (GT_NowMs() - t0) / 50.0;
        GT_Budget(t, "atlas 8x128x128", bms, 1.0 * ASAN_X);
        printf("presupuesto: atlas 8x128x128 = %.4f ms (<= 1.0)\n", bms);

        RLTX_Shutdown();
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
