#define _POSIX_C_SOURCE 199309L
// demo.c — demo de Texturas (5): "la pared de pegatinas".
// Pegar, agarrar, escalar, rotar y GUARDAR pegatinas sobre una pared.
//   CLIC+ARRASTRE  agarrar/mover el decal de mas arriba (picking)
//   RUEDA          escalar el decal agarrado    Z/X  rotar
//   TAB            cambiar pegatina a pegar     N    pegar una nueva
//   ESPACIO        ciclo de blending (alfa/aditivo/multiplicativo)
//   W              envolver en el borde (wrap toroidal)
//   SUPR           quitar el decal agarrado     K/L  guardar/cargar bandeja
//   F2/F3/F4       escalones de calidad del compositor
// Importa PNGs con --png ruta (repetible; la textura entra como bytes
// RGBA, redimensionada a 128 max por lado).
// Medicion con Telemetria (14): scope rltx_compose, gauge decals.

#include "rltx.h"
#include "rltx_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define DEMO_VERSION "texturas v0.3.0"
#define CW 480
#define CH 270
#define SAVE_PATH "/tmp/rltx_demo_bandEja.bin"

/* pegatinas procedurales 32x32 (el nucleo solo ve bytes RGBA) */
static void texStar(uint8_t *px, int w, int h) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float dx = x - w/2.0f + 0.5f, dy = y - h/2.0f + 0.5f;
            float r = sqrtf(dx*dx + dy*dy);
            float ang = atan2f(dy, dx);
            float star = 10.0f + 8.0f * fabsf(cosf(2.5f * ang));
            int i = (y*w+x)*4;
            px[i+0] = 255; px[i+1] = 210; px[i+2] = 60;
            px[i+3] = (r < star && r > 3.0f) ? 255 : 0;
        }
}
static void texRing(uint8_t *px, int w, int h) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float dx = x - w/2.0f + 0.5f, dy = y - h/2.0f + 0.5f;
            float r = sqrtf(dx*dx + dy*dy);
            int i = (y*w+x)*4;
            px[i+0] = 90; px[i+1] = 200; px[i+2] = 255;
            px[i+3] = (r > w*0.28f && r < w*0.42f) ? 255 : 0;
        }
}
static void texFace(uint8_t *px, int w, int h) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float dx = x - w/2.0f + 0.5f, dy = y - h/2.0f + 0.5f;
            float r = sqrtf(dx*dx + dy*dy);
            int i = (y*w+x)*4;
            px[i+0] = 120; px[i+1] = 230; px[i+2] = 120;
            bool eye = (fabsf(dx + w*0.18f) < w*0.07f && fabsf(dy - h*0.12f) < h*0.07f)
                    || (fabsf(dx - w*0.18f) < w*0.07f && fabsf(dy - h*0.12f) < h*0.07f);
            bool mouth = fabsf(dy - h*0.25f) < h*0.06f && fabsf(dx) < w*0.25f;
            px[i+3] = (r < w*0.45f) ? (unsigned char)((eye || mouth) ? 30 : 255) : 0;
        }
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/texturas_shot.png";
    const char *pngPaths[8];
    int pngCount = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--png") && i + 1 < argc && pngCount < 8)
            pngPaths[pngCount++] = argv[++i];
    }

    RLTX_Init(20261215u);
    RLTX_SetQuality(3);

    // tres pegatinas de fabrica
    uint8_t px[32*32*4];
    texStar(px, 32, 32);  int texStarId  = RLTX_AddTexture(px, 32, 32);
    texRing(px, 32, 32);  int texRingId  = RLTX_AddTexture(px, 32, 32);
    texFace(px, 32, 32);  int texFaceId  = RLTX_AddTexture(px, 32, 32);
    int texSel = texStarId;

    // importar PNGs del usuario (la textura entra como bytes RGBA;
    // cada importado se pega ademas como decal en fila superior)
    int texImported = -1;
    int importedIds[8];
    int importedN = 0;
    for (int p = 0; p < pngCount; p++) {
        if (!FileExists(pngPaths[p])) continue;
        Image img = LoadImage(pngPaths[p]);
        if (!IsImageValid(img)) continue;
        if (img.width > 128 || img.height > 128)
            ImageResize(&img, img.width > img.height ? 128 : img.width,
                             img.height > img.width ? 128 : img.height);
        ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        int tid = RLTX_AddTexture((const uint8_t *)img.data,
                                  img.width, img.height);
        if (tid >= 0) {
            if (texImported < 0) texImported = tid;
            if (importedN < 8) importedIds[importedN++] = tid;
        }
        UnloadImage(img);
    }
    if (texImported >= 0) texSel = texImported;
    for (int p = 0; p < importedN; p++) {
        RLTX_Decal di = { .texId = importedIds[p],
                          .u = 0.14f + 0.13f * p, .v = 0.12f,
                          .w = 0.11f, .h = 0.11f, .rotDeg = 0,
                          .layer = 4 + p, .blend = RLTX_BLEND_ALPHA,
                          .visible = true };
        RLTX_AddDecal(&di);
    }

    // bandeja inicial: tres pegatinas ya pegadas
    RLTX_Decal d0 = { .texId = texStarId, .u = 0.30f, .v = 0.35f, .w = 0.20f,
                      .h = 0.20f, .rotDeg = 15, .layer = 1,
                      .blend = RLTX_BLEND_ALPHA, .visible = true };
    RLTX_Decal d1 = { .texId = texRingId, .u = 0.62f, .v = 0.40f, .w = 0.24f,
                      .h = 0.24f, .rotDeg = -10, .layer = 2,
                      .blend = RLTX_BLEND_ALPHA, .visible = true };
    RLTX_Decal d2 = { .texId = texFaceId, .u = 0.45f, .v = 0.70f, .w = 0.22f,
                      .h = 0.22f, .rotDeg = 0, .layer = 3,
                      .blend = RLTX_BLEND_ALPHA, .visible = true };
    RLTX_AddDecal(&d0); RLTX_AddDecal(&d1); RLTX_AddDecal(&d2);

    // canal de animacion sobre el pegatin 1 (oscilacion ping-pong)
    int animOn = 0, animId = -1;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--anim")) animOn = 1;
    if (animOn) {
        RLTX_Anim an0 = { .decalId = 1, .a = d1, .b = d1,
                          .duration = 2.0f,
                          .ease = RLTX_EASE_SMOOTH, .playing = true };
        an0.b.u = 0.30f; an0.b.rotDeg = 40.0f; an0.b.w = 0.34f;
        animId = RLTX_AddAnim(&an0);
    }

    RLT_Init(16.6);
    RLT_Budget("rltx_compose", 0.05f);

    InitWindow(960, 540, "ProtoLab texturas — " DEMO_VERSION " (la pared de pegatinas)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);
    int quality = shot ? 0 : 2;

    RLTX_Canvas cv;
    RLTX_CanvasInit(&cv, CW, CH);

    const char *blendNames[3] = { "ALFA", "ADITIVO", "MULTIPLICATIVO" };
    int grab = -1;
    float grabOffU = 0, grabOffV = 0;

    long frame = 0;
    struct timespec w0, w1;
    clock_gettime(CLOCK_MONOTONIC, &w0);
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();

        Vector2 m = GetMousePosition();
        float u = m.x / 960.0f, v = m.y / 540.0f;
        bool inBoard = u >= 0 && u <= 1 && v >= 0 && v <= 1;

        if (IsKeyPressed(KEY_TAB)) {
            int opts[4] = { texStarId, texRingId, texFaceId, texImported };
            int n = texImported >= 0 ? 4 : 3;
            int pos = 0;
            for (int i = 0; i < n; i++) if (opts[i] == texSel) pos = i;
            texSel = opts[(pos + 1) % n];
        }
        if (IsKeyPressed(KEY_N) && inBoard) {
            RLTX_Decal nd = { .texId = texSel, .u = u, .v = v, .w = 0.2f, .h = 0.2f,
                              .rotDeg = 0, .layer = RLTX_DecalCount() + 1,
                              .blend = RLTX_BLEND_ALPHA, .visible = true };
            grab = RLTX_AddDecal(&nd);
            grabOffU = grabOffV = 0;
        }
        if (inBoard) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                grab = RLTX_Pick(u, v), grabOffU = 0, grabOffV = 0;
            if (grab >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                RLTX_Decal d = *RLTX_GetDecal(grab);
                d.u = u; d.v = v;
                RLTX_SetDecal(grab, &d);
            }
            if (grab >= 0) {
                float wf = GetMouseWheelMove();
                if (wf != 0) {
                    RLTX_Decal d = *RLTX_GetDecal(grab);
                    d.w *= (wf > 0 ? 1.1f : 1/1.1f);
                    d.h *= (wf > 0 ? 1.1f : 1/1.1f);
                    RLTX_SetDecal(grab, &d);
                }
                if (IsKeyDown(KEY_Z) || IsKeyDown(KEY_X)) {
                    RLTX_Decal d = *RLTX_GetDecal(grab);
                    d.rotDeg += (IsKeyDown(KEY_Z) ? 90.0f : -90.0f) * GetFrameTime();
                    RLTX_SetDecal(grab, &d);
                }
                if (IsKeyPressed(KEY_SPACE)) {
                    RLTX_Decal d = *RLTX_GetDecal(grab);
                    d.blend = (RLTX_Blend)((d.blend + 1) % 3);
                    RLTX_SetDecal(grab, &d);
                }
                if (IsKeyPressed(KEY_W)) {
                    RLTX_Decal d = *RLTX_GetDecal(grab);
                    d.wrap = !d.wrap;
                    RLTX_SetDecal(grab, &d);
                }
                if (IsKeyPressed(KEY_DELETE)) {
                    RLTX_RemoveDecal(grab);
                    grab = -1;
                }
            }
        }
        if (IsKeyPressed(KEY_K)) RLTX_Save(SAVE_PATH);
        if (IsKeyPressed(KEY_L)) RLTX_Load(SAVE_PATH);
        if (IsKeyPressed(KEY_A)) {
            animOn = !animOn;
            if (animOn && animId < 0) {
                RLTX_Anim an = {
                    .decalId = 1, .a = d1,
                    .b = d1, .duration = 2.0f,
                    .ease = RLTX_EASE_SMOOTH, .playing = true };
                an.b.u = 0.30f; an.b.rotDeg = 40.0f; an.b.w = 0.34f;
                animId = RLTX_AddAnim(&an);
            } else if (animId >= 0) {
                RLTX_Anim an2 = { .decalId = 1, .a = d1, .b = d1,
                                  .duration = 2.0f,
                                  .ease = RLTX_EASE_SMOOTH,
                                  .playing = animOn };
                RLTX_SetAnim(animId, &an2);
            }
        }
        RLTX_AnimTick(GetFrameTime());
        if (IsKeyPressed(KEY_F2)) { RLTX_SetQuality(0); quality = 0; }
        if (IsKeyPressed(KEY_F3)) { RLTX_SetQuality(2); quality = 2; }
        if (IsKeyPressed(KEY_F4)) { RLTX_SetQuality(3); quality = 3; }

        RLT_FrameBegin();
        { RLT_SCOPE(z, "rltx_compose");
            RLTX_Compose(cv.px, CW, CH);
        RLT_ENDZ(z); }
        RLTX_CanvasUpload(&cv);

        RLT_Begin("render");
        ClearBackground((Color){ 14, 13, 18, 255 });
            Rectangle board = { 0, 0, 960, 540 };
            RLTX_CanvasDraw(&cv, board);
            if (grab >= 0) RLTX_DrawDecalFrame(grab, board, (Color){ 255, 230, 90, 220 });

        const char *texNames[4] = { "ESTRELLA", "ANILLO", "CARA", "PNG IMPORTADO" };
        int texNameSel = texSel == texStarId ? 0 : texSel == texRingId ? 1
                       : texSel == texFaceId ? 2 : 3;
        DrawText(TextFormat("pegatinas: %d   agarrada: %s   calidad: %d   fps: %d",
                 RLTX_DecalCount(), grab >= 0 ? "SI" : "no", quality, GetFPS()),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText(TextFormat("TAB pegatina: %s   ESPACIO blending   W wrap   K/L guardar/cargar",
                 texNames[texNameSel]),
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("decals_vivos", (double)RLTX_DecalCount());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLTX_CanvasShutdown(&cv);
    RLTX_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    clock_gettime(CLOCK_MONOTONIC, &w1);
    double wallMs = (w1.tv_sec - w0.tv_sec) * 1e3
                  + (w1.tv_nsec - w0.tv_nsec) / 1e6;
    printf("rendimiento: %ld frames en %.1f ms = %.3f ms/frame (%.1f fps medios)\n",
           frame, wallMs, frame > 0 ? wallMs / frame : 0.0,
           wallMs > 0 ? frame * 1000.0 / wallMs : 0.0);
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
