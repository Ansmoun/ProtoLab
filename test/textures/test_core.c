/* test_core.c — oráculo de Texturas/decals (5) sobre gtest (framework de
 * la casa). Migración F0: mismos escenarios que el oráculo clásico,
 * contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode decide).
 * NUEVO en F0: golden byte a byte de un Compose en disco + presupuestos
 * con GT_Budget (límite duro). Determinista, sin reloj en la lógica. */
#include "../../modules/textures/src/rl_tex.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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
    GTTester* t = GT_New("textures oracle");
    uint8_t tex[8*8*4];
    makeTex8(tex);

    /* ---------- 1. textures: alta, tamano, pixeles ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        GT_CheckEqI64(t, texid, 0, "importar textura RGBA 8x8");
        int w = 0, h = 0;
        RL_TEX_TextureSize(texid, &w, &h);
        GT_Check(t, w == 8 && h == 8, "tamaño registrado 8x8");
        GT_CheckEqI64(t, RL_TEX_TexturePixels(texid)[4], 220, "píxeles intactos");
        GT_CheckEqI64(t, RL_TEX_AddTexture(tex, 200, 8), -1,
                      "rechaza textura > MAX_TEXSIZE");
    }

    /* ---------- 2. decal: alta y transform en vivo ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        RL_TEX_Decal d = { .texId = texid, .u = 0.5f, .v = 0.5f,
                         .w = 0.25f, .h = 0.25f, .rotDeg = 0,
                         .layer = 1, .blend = RL_TEX_BLEND_ALPHA, .visible = true };
        int id = RL_TEX_AddDecal(&d);
        GT_CheckEqI64(t, id, 0, "alta de decal");
        RL_TEX_Decal e = d; e.rotDeg = 45; e.w = 0.5f;
        RL_TEX_SetDecal(id, &e);
        GT_Check(t, fabsf(RL_TEX_GetDecal(id)->rotDeg - 45.0f) < 1e-6f &&
                    fabsf(RL_TEX_GetDecal(id)->w - 0.5f) < 1e-6f,
                 "transform editado EN VIVO");
        e.texId = 99;
        RL_TEX_SetDecal(id, &e);
        GT_Check(t, RL_TEX_GetDecal(id)->texId != 99,
                 "rechaza textura inexistente");
    }

    /* ---------- 3. picking: el mas alto gana, rotacion cuenta ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        RL_TEX_Decal a = { .texId = texid, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                         .rotDeg = 0, .layer = 1, .blend = 0, .visible = true };
        RL_TEX_Decal b = a; b.layer = 5; b.u = 0.55f;
        int ai = RL_TEX_AddDecal(&a), ib = RL_TEX_AddDecal(&b);
        GT_CheckEqI64(t, RL_TEX_Pick(0.55f, 0.5f), ib, "picking: capa más alta");
        GT_CheckEqI64(t, RL_TEX_Pick(0.37f, 0.5f), ai,
                      "picking: fuera del segundo, el primero");
        GT_CheckEqI64(t, RL_TEX_Pick(0.1f, 0.1f), -1, "picking: vacío");
        b.visible = false;
        RL_TEX_SetDecal(ib, &b);
        GT_CheckEqI64(t, RL_TEX_Pick(0.55f, 0.5f), ai, "invisible no se pica");
        RL_TEX_Decal c = a; c.w = 0.4f; c.h = 0.1f; c.rotDeg = 90;
        int ic = RL_TEX_AddDecal(&c);
        GT_CheckEqI64(t, RL_TEX_Pick(0.5f, 0.5f + 0.15f), ic,
                      "picking: rotación 90 aplica al hit");
        (void)ic;
    }

    /* ---------- 4. compositor: pinta donde debe, blending ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        RL_TEX_Decal d = { .texId = texid, .u = 0.5f, .v = 0.5f, .w = 0.5f, .h = 0.5f,
                         .rotDeg = 0, .layer = 1, .blend = RL_TEX_BLEND_ALPHA,
                         .visible = true };
        RL_TEX_AddDecal(&d);
        uint8_t cv[64*64*4];
        memset(cv, 0, sizeof(cv));
        RL_TEX_Compose(cv, 64, 64);
        int center = (32*64+32)*4, esquina = (2*64+2)*4;
        GT_Check(t, cv[center+0] == 220 && cv[center+1] == 40,
                 "compose: centro pintado del decal");
        GT_Check(t, cv[esquina+0] == 0 && cv[esquina+1] == 0,
                 "compose: esquina del lienzo intacta");
        RL_TEX_Decal e = d; e.blend = RL_TEX_BLEND_ADD;
        RL_TEX_SetDecal(0, &e);
        uint8_t cv2[64*64*4];
        for (int i = 0; i < 64*64*4; i += 4) {
            cv2[i]=100; cv2[i+1]=100; cv2[i+2]=100; cv2[i+3]=255;
        }
        RL_TEX_Compose(cv2, 64, 64);
        GT_Check(t, cv2[center+0] == 255 && cv2[center+1] == 140,
                 "compose: blending ADITIVO suma (100+220, 100+40)");
    }

    /* ---------- 5. persistencia: Save/Load idempotente ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        RL_TEX_Decal d = { .texId = texid, .u = 0.3f, .v = 0.7f, .w = 0.2f, .h = 0.4f,
                         .rotDeg = 33.5f, .layer = 7,
                         .blend = RL_TEX_BLEND_MUL, .visible = true };
        int id = RL_TEX_AddDecal(&d);
        GT_CheckEqI64(t, RL_TEX_Save("/tmp/rl_tex_test.bin"), 0, "Save = 0");
        uint8_t before[64*64*4];
        memset(before, 7, sizeof(before));
        RL_TEX_Compose(before, 64, 64);
        RL_TEX_Init(2);
        GT_CheckEqI64(t, RL_TEX_DecalCount(), 0, "reinicio limpia la bandeja");
        GT_CheckEqI64(t, RL_TEX_Load("/tmp/rl_tex_test.bin"), 0, "Load = 0");
        const RL_TEX_Decal *r = RL_TEX_GetDecal(id);
        GT_Check(t, r && fabsf(r->rotDeg - 33.5f) < 1e-5f && r->layer == 7
                     && r->blend == RL_TEX_BLEND_MUL && fabsf(r->u - 0.3f) < 1e-5f,
                 "transform restaurado EXACTO");
        GT_Check(t, RL_TEX_TextureCount() == 1 && RL_TEX_TextureSize(0, 0, 0) == 0,
                 "textura importada persiste");
        uint8_t after[64*64*4];
        memset(after, 7, sizeof(after));
        RL_TEX_Compose(after, 64, 64);
        GT_CheckBytes(t, before, after, sizeof(before),
                      "compose igual antes y después del Load");
        GT_CheckEqI64(t, RL_TEX_Load("/tmp/rl_tex_noexiste.bin"), -1,
                      "archivo ausente = -1");
        FILE *f = fopen("/tmp/rl_tex_test.bin", "r+b");
        if (f) { fseek(f, 0, SEEK_SET); fputc('X', f); fclose(f); }
        GT_CheckEqI64(t, RL_TEX_Load("/tmp/rl_tex_test.bin"), -2,
                      "magic corrupto = -2");
        remove("/tmp/rl_tex_test.bin");
    }

    /* ---------- 6. presupuesto: compose con GT_Budget (límite duro) --- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        for (int i = 0; i < 16; i++) {
            RL_TEX_Decal d = { .texId = texid, .u = 0.2f + 0.05f*(i%8),
                             .v = 0.2f + 0.06f*(i/8),
                             .w = 0.22f, .h = 0.22f, .rotDeg = 10.0f*i,
                             .layer = i, .blend = RL_TEX_BLEND_ALPHA, .visible = true };
            RL_TEX_AddDecal(&d);
        }
        uint8_t cv[128*128*4];
        memset(cv, 0, sizeof(cv));
        double per = 1e9;
        for (int r = 0; r < 5; r++) { /* min de 5 tandas (método de la casa) */
            double t0 = GT_NowMs();
            for (int i = 0; i < 200; i++) RL_TEX_Compose(cv, 128, 128);
            double ms = (GT_NowMs() - t0) / 200.0;
            if (ms < per)
                per = ms;
        }
        GT_Budget(t, "compose 16 decals 128x128", per, 0.12);
        printf("presupuesto: compose 16 decals 128x128 = %.5f ms (<= 0.12)\n",
               per);
        RL_TEX_SetQuality(0);
        double t0 = GT_NowMs();
        for (int i = 0; i < 500; i++) RL_TEX_Compose(cv, 128, 128);
        double ms0 = (GT_NowMs() - t0) / 500.0;
        GT_Check(t, ms0 <= per * 1.2f,
                 "calidad 0 no cuesta más que calidad 3");
        RL_TEX_Shutdown();
    }

    /* ---------- 7. limites ---------- */
    {
        RL_TEX_Init(1);
        int texid = RL_TEX_AddTexture(tex, 8, 8);
        RL_TEX_Decal d = { .texId = texid, .u = .5f, .v = .5f, .w = .1f, .h = .1f,
                         .rotDeg = 0, .layer = 0, .blend = 0, .visible = true };
        int last = 0;
        for (int i = 0; i < RL_TEX_MAX_DECALS; i++) last = RL_TEX_AddDecal(&d);
        GT_Check(t, last == RL_TEX_MAX_DECALS-1 && RL_TEX_AddDecal(&d) == -1,
                 "sin malloc: rechaza decal extra");
        d.texId = 99;
        GT_CheckEqI64(t, RL_TEX_AddDecal(&d), -1,
                      "rechaza decal con textura inexistente");
        GT_Check(t, RL_TEX_GetDecal(RL_TEX_MAX_DECALS+2) == 0,
                 "GetDecal fuera de rango seguro");
        RL_TEX_SetDecal(RL_TEX_MAX_DECALS+2, &d);
        RL_TEX_RemoveDecal(RL_TEX_MAX_DECALS+2);
        RL_TEX_Pick(2.0f, -1.0f);
        RL_TEX_Compose(0, 0, 0);
        GT_Check(t, true, "operaciones fuera de rango no crashean");
        RL_TEX_Shutdown();
        RL_TEX_Compose(0, 0, 0);
        RL_TEX_Pick(0.5f, 0.5f);
        GT_Check(t, true, "shutdown: operaciones post-shutdown no crashean");
    }

    /* ---- modo envolver (wrap toroidal) ---- */
    {
        RL_TEX_Init(7);
        uint8_t w1px[4] = { 255, 255, 255, 255 };
        int tid = RL_TEX_AddTexture(w1px, 1, 1);
        GT_Check(t, tid >= 0, "wrap: textura 1x1 blanca añadida");

        int W = 64, H = 64;
        static uint8_t cvA[64 * 64 * 4], cvB[64 * 64 * 4];

        RL_TEX_Decal in = { .texId = tid, .u = 0.5f, .v = 0.5f, .w = 0.3f, .h = 0.3f,
                          .rotDeg = 30, .layer = 1, .blend = RL_TEX_BLEND_ALPHA,
                          .visible = true, .wrap = false };
        RL_TEX_AddDecal(&in);
        RL_TEX_Decal inW = in; inW.wrap = true;
        RL_TEX_AddDecal(&inW);
        memset(cvA, 0, sizeof(cvA)); memset(cvB, 0, sizeof(cvB));
        RL_TEX_Compose(cvA, W, H);
        static uint8_t cvOnly[64 * 64 * 4], cvOnlyW[64 * 64 * 4];
        RL_TEX_SetDecal(1, &(RL_TEX_Decal){ .visible = false });
        memset(cvOnly, 0, sizeof(cvOnly));
        RL_TEX_Compose(cvOnly, W, H);
        RL_TEX_SetDecal(0, &(RL_TEX_Decal){ .visible = false });
        RL_TEX_SetDecal(1, &inW);
        memset(cvOnlyW, 0, sizeof(cvOnlyW));
        RL_TEX_Compose(cvOnlyW, W, H);
        GT_CheckBytes(t, cvOnly, cvOnlyW, sizeof(cvOnly),
                      "wrap: quad dentro del lienzo = identidad bit a bit");

        RL_TEX_Decal cor = { .texId = tid, .u = 0.0f, .v = 0.0f, .w = 0.4f, .h = 0.4f,
                           .rotDeg = 0, .layer = 1, .blend = RL_TEX_BLEND_ALPHA,
                           .visible = true, .wrap = false };
        RL_TEX_SetDecal(0, &cor);
        RL_TEX_SetDecal(1, &(RL_TEX_Decal){ .visible = false });
        memset(cvA, 0, sizeof(cvA));
        RL_TEX_Compose(cvA, W, H);
        int litA = 0;
        for (size_t i = 0; i < sizeof(cvA); i += 4)
            if (cvA[i] == 255) litA++;

        RL_TEX_Decal corW = cor; corW.wrap = true;
        RL_TEX_SetDecal(0, &corW);
        memset(cvB, 0, sizeof(cvB));
        RL_TEX_Compose(cvB, W, H);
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
        RL_TEX_Compose(cvC, W, H);
        GT_CheckBytes(t, cvB, cvC, sizeof(cvB),
                      "wrap: compose determinista bit a bit");

        /* F0: golden byte a byte del compose con wrap en disco */
        GT_Golden(t, "../../test/textures/golden/compose_wrap_v1.bin", cvB, sizeof(cvB));

        RL_TEX_Shutdown();
    }

    /* ---------- anim: canales de animacion por capas ---------- */
    {
        RL_TEX_Init(1);
        uint8_t texA[8 * 8 * 4];
        memset(texA, 200, sizeof(texA));
        int texId = RL_TEX_AddTexture(texA, 8, 8);
        RL_TEX_Decal base = { .texId = texId, .u = 0.2f, .v = 0.3f,
                            .w = 0.10f, .h = 0.20f, .rotDeg = 0.0f,
                            .layer = 2, .blend = RL_TEX_BLEND_ALPHA,
                            .visible = true };
        int dec = RL_TEX_AddDecal(&base);
        GT_CheckEqI64(t, dec, 0, "anim: decal base creado");

        RL_TEX_Anim an = { .decalId = dec, .a = base, .b = base,
                         .duration = 1.0f,
                         .ease = RL_TEX_EASE_LINEAR, .playing = true };
        an.b.u = 0.8f; an.b.w = 0.30f; an.b.rotDeg = 90.0f;
        int aid = RL_TEX_AddAnim(&an);
        GT_Check(t, aid == 0 && RL_TEX_AnimCount() == 1, "anim: canal creado");

        RL_TEX_AnimTick(0.25f);
        const RL_TEX_Decal *cur = RL_TEX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.5f) < 1e-5f &&
                    fabsf(cur->w - 0.20f) < 1e-5f &&
                    fabsf(cur->rotDeg - 45.0f) < 1e-4f,
                 "anim: 1/4 de ciclo = mitad exacta (lineal)");
        GT_Check(t, cur->texId == texId && cur->layer == 2 &&
                    cur->blend == RL_TEX_BLEND_ALPHA && cur->visible,
                 "anim: campos fijos salen del keyframe A");

        RL_TEX_AnimTick(0.25f);
        cur = RL_TEX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.8f) < 1e-5f && fabsf(cur->rotDeg - 90.0f) < 1e-4f,
                 "anim: medio ciclo = keyframe B exacto");

        RL_TEX_AnimTick(0.5f);
        cur = RL_TEX_GetDecal(dec);
        GT_Check(t, fabsf(cur->u - 0.2f) < 1e-5f,
                 "anim: ciclo completo = ping-pong de vuelta a A");

        RL_TEX_Anim an2 = an;
        an2.ease = RL_TEX_EASE_SMOOTH;
        an2.a = base;
        int aid2 = RL_TEX_AddAnim(&an2);
        RL_TEX_SetDecal(dec, &base);
        RL_TEX_AnimTick(0.1f);
        cur = RL_TEX_GetDecal(dec);
        float pexp = 0.2f * 0.2f * (3.0f - 2.0f * 0.2f);
        float uexp = base.u + (an2.b.u - base.u) * pexp;
        GT_Check(t, fabsf(cur->u - uexp) < 1e-4f,
                 "anim: easing smooth = smoothstep del triángulo");

        an2.playing = false;
        RL_TEX_SetAnim(aid2, &an2);
        RL_TEX_Anim paused = an; paused.playing = false;
        RL_TEX_SetAnim(aid, &paused);
        float uBefore = RL_TEX_GetDecal(dec)->u;
        RL_TEX_AnimTick(0.3f);
        GT_Check(t, fabsf(RL_TEX_GetDecal(dec)->u - uBefore) < 1e-6f,
                 "anim: pausado no avanza");

        RL_TEX_Anim an3 = { .decalId = dec, .a = base, .b = an.b,
                          .duration = 1.0f,
                          .ease = RL_TEX_EASE_LINEAR, .playing = true };
        RL_TEX_SetAnim(aid2, &an3);
        RL_TEX_SetDecal(dec, &base);
        RL_TEX_AnimTick(0.37f);
        float u1 = RL_TEX_GetDecal(dec)->u;
        RL_TEX_SetAnim(aid2, &an3);
        RL_TEX_SetDecal(dec, &base);
        RL_TEX_AnimTick(0.37f);
        float u2 = RL_TEX_GetDecal(dec)->u;
        GT_Check(t, u1 == u2, "anim: coreografía repetida bit a bit");

        GT_CheckEqI64(t, RL_TEX_AddAnim(0), -1, "anim: NULL rechazado");
        RL_TEX_Anim bad = an3; bad.duration = 0.0f;
        GT_CheckEqI64(t, RL_TEX_AddAnim(&bad), -1, "anim: duration 0 rechazada");
        bad = an3; bad.ease = (RL_TEX_Ease)7;
        GT_CheckEqI64(t, RL_TEX_AddAnim(&bad), -1, "anim: ease inválido rechazado");
        RL_TEX_SetAnim(-1, &an3); RL_TEX_SetAnim(99, &an3);
        RL_TEX_RemoveAnim(-1); RL_TEX_RemoveAnim(99);
        RL_TEX_Anim ghost = an3; ghost.decalId = 42;
        int gid = RL_TEX_AddAnim(&ghost);
        RL_TEX_AnimTick(0.1f);
        GT_Check(t, gid >= 0,
                 "anim: decalId inválido = canal dormido (no crashea)");
        RL_TEX_RemoveAnim(gid); RL_TEX_RemoveAnim(aid2); RL_TEX_RemoveAnim(aid);
        GT_CheckEqI64(t, RL_TEX_AnimCount(), 0, "anim: remove limpia");

        /* presupuesto: 16 canales por AnimTick con GT_Budget */
        RL_TEX_Anim many = an3;
        for (int i = 0; i < 16; i++) RL_TEX_AddAnim(&many);
        double t0 = GT_NowMs();
        for (int r = 0; r < 100; r++)
            RL_TEX_AnimTick(1.0f / 60.0f);
        double best = (GT_NowMs() - t0) / 100.0;
        GT_Budget(t, "AnimTick 16 canales", best, 0.01);
        printf("presupuesto: AnimTick 16 canales = %.5f ms (<= 0.01)\n", best);

        RL_TEX_Shutdown();
    }

    /* ---------- atlas dinamico (v0.7) ---------- */
    {
        RL_TEX_Init(1);
        enum { A = 64, B = 32, C = 48 };
        static uint8_t tA[A * A * 4], tB[B * B * 4], tC[C * C * 4];
        for (int i = 0; i < A * A; i++) { tA[i*4+0] = 200; tA[i*4+3] = 255; }
        for (int i = 0; i < B * B; i++) { tB[i*4+1] = 90;  tB[i*4+3] = 255; }
        for (int i = 0; i < C * C; i++) { tC[i*4+2] = 45;  tC[i*4+3] = 255; }
        int ai = RL_TEX_AddTexture(tA, A, A);
        int ib = RL_TEX_AddTexture(tB, B, B);
        int icc = RL_TEX_AddTexture(tC, C, C);
        GT_Check(t, ai == 0 && ib == 1 && icc == 2, "atlas: textures registradas");

        GT_CheckEqI64(t, RL_TEX_AtlasBuild(), 0, "atlas: build ok");
        GT_Check(t, RL_TEX_AtlasPixels() != 0 && RL_TEX_AtlasSize() == 512,
                 "atlas: buffer y tamaño");

        float u0, v0, w, h;
        float ru[3][4];
        for (int i = 0; i < 3; i++) {
            GT_CheckEqI64(t, RL_TEX_AtlasRegion(i, &u0, &v0, &w, &h), 0,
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

        const uint8_t *at = RL_TEX_AtlasPixels();
        int ok_px = 1;
        int srcs[3] = { ai, ib, icc };
        int dims[3][2] = { { A, A }, { B, B }, { C, C } };
        for (int i = 0; i < 3 && ok_px; i++) {
            int px0 = (int)(ru[i][0] * 512), py0 = (int)(ru[i][1] * 512);
            const uint8_t *src = RL_TEX_TexturePixels(srcs[i]);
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
        RL_TEX_AtlasBuild();
        GT_CheckBytes(t, snap, RL_TEX_AtlasPixels(), sizeof(snap),
                      "atlas: rebuild determinista bit a bit");

        GT_Check(t, RL_TEX_AtlasRegion(-1, &u0, &v0, &w, &h) == -1 &&
                    RL_TEX_AtlasRegion(99, &u0, &v0, &w, &h) == -1,
                 "atlas: id inválido honesto");
        RL_TEX_Shutdown();
        GT_Check(t, RL_TEX_AtlasBuild() == -1 && RL_TEX_AtlasPixels() == 0,
                 "atlas: bandeja vacía = -1");
        RL_TEX_Init(1);

        /* presupuesto: 8 textures de 128x128 (2 shelves) con GT_Budget */
        static uint8_t big[128 * 128 * 4];
        memset(big, 7, sizeof(big));
        for (int i = 0; i < 8; i++) RL_TEX_AddTexture(big, 128, 128);
        RL_TEX_AtlasBuild();
        double t0 = GT_NowMs();
        for (int r = 0; r < 50; r++)
            RL_TEX_AtlasBuild();
        double bms = (GT_NowMs() - t0) / 50.0;
        GT_Budget(t, "atlas 8x128x128", bms, 1.0);
        printf("presupuesto: atlas 8x128x128 = %.4f ms (<= 1.0)\n", bms);

        RL_TEX_Shutdown();
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
