// demo.c — demo de Representacion 3D (7): "el valle".
// De UNA IMAGEN (heightmap grayscale, o datos crudos) a un terreno 3D
// navegable con una ruta Catmull-Rom que lo recorre.
//   --png ruta   importa una imagen GRAYSCALE como heightmap (0=negro)
//   F2/F3/F4     LOD del terreno (2x2 / 16x16 / 32x32 verts efectivos)
//   ESPACIO      sacudida de camara (trauma por API de Camara (3))
//   CLIC         recoloca la ruta por 4 waypoints sobre el terreno
// Medicion con Telemetria (14): scope rlr3_terrain, gauge verts.

#include "rlr3.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "rlc.h"
#include "rlc_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "r3 v0.1.0"
#define TW 64
#define TH 64

/* heightmap procedural (el mismo valle siempre: determinista) */
static void makeValley(uint8_t *hm, int w, int h) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float u = x / (float)w - 0.5f, v = y / (float)h - 0.5f;
            float r = sqrtf(u*u + v*v) * 2.0f;
            float val = 0.55f + 0.35f*sinf(x*0.21f)*cosf(y*0.17f)
                      - 0.45f*expf(-r*r*3.0f);       /* el valle central */
            if (val < 0) val = 0;
            hm[y*w+x] = (uint8_t)(val * 255.0f);
        }
}

/* altura bilinear del heightmap para apoyar la ruta */
static float sampleH(const uint8_t *hm, int w, int h, float x01, float y01) {
    float fx = x01 * (w - 1), fy = y01 * (h - 1);
    int x0 = (int)fx, y0 = (int)fy;
    int x1 = x0 + 1 < w ? x0 + 1 : w - 1;
    int y1 = y0 + 1 < h ? y0 + 1 : h - 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    float tx = fx - x0, ty = fy - y0;
    float a = hm[y0*w+x0], b = hm[y0*w+x1], c = hm[y1*w+x0], d = hm[y1*w+x1];
    return ((a*(1-tx) + b*tx) * (1-ty) + (c*(1-tx) + d*tx) * ty) / 255.0f;
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/r3_shot.png";
    const char *pngPath = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--png") && i + 1 < argc) pngPath = argv[++i];
    }

    RLR3_Init(20261215u);
    RLR3_SetQuality(3);

    /* los datos: imagen importada o el valle procedural */
    static uint8_t hm[TW*TH];
    const char *fuente = "valle procedural";
    if (pngPath && FileExists(pngPath)) {
        Image img = LoadImage(pngPath);
        if (IsImageValid(img)) {
            ImageResize(&img, TW, TH);
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
            memcpy(hm, img.data, TW*TH);
            UnloadImage(img);
            fuente = "PNG importado";
        } else makeValley(hm, TW, TH);
    } else makeValley(hm, TW, TH);

    RLR3_TerrainCfg cfg2 = { .heightScale = 8.0f, .gridStep = 0.5f, .step = 2 };
    int terrain = RLR3_TerrainFromBytes(hm, TW, TH, &cfg2);

    /* ruta: 4 waypoints sobre la superficie del valle */
    float wps[4*3];
    float wuv[4][2] = { {0.12f,0.12f}, {0.85f,0.2f}, {0.75f,0.85f}, {0.15f,0.8f} };
    for (int i = 0; i < 4; i++) {
        wps[i*3+0] = (wuv[i][0] - 0.5f) * TW * 0.5f;
        wps[i*3+1] = sampleH(hm, TW, TH, wuv[i][0], wuv[i][1]) * 8.0f + 0.4f;
        wps[i*3+2] = (wuv[i][1] - 0.5f) * TH * 0.5f;
    }
    int route = RLR3_AddRoute(wps, 4, 200);

    RLT_Init(16.6);
    RLT_Budget("rlr3_terrain", 0.05f);

    InitWindow(960, 540, "ProtoLab r3 — " DEMO_VERSION " (el valle)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);

    RLC_Init();
    RLC_SetShake(1.5f, 0.06f, 0.0f);
    float cpos[3] = { -22, 20, -22 }, ctgt[3] = { 0, 0, 0 };
    int camId = RLC_AddShot3D("valle", cpos, ctgt, 50.0f);
    RLC_Go(camId, 0);

    int gw = 0, gh = 0, cnt = 0;
    RLR3_MeshGrid(terrain, &gw, &gh);

    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();

        if (IsKeyPressed(KEY_F2)) { RLR3_SetLOD(terrain, 4);  RLR3_MeshGrid(terrain, &gw, &gh); }
        if (IsKeyPressed(KEY_F3)) { RLR3_SetLOD(terrain, 2);  RLR3_MeshGrid(terrain, &gw, &gh); }
        if (IsKeyPressed(KEY_F4)) { RLR3_SetLOD(terrain, 1);  RLR3_MeshGrid(terrain, &gw, &gh); }
        if (IsKeyPressed(KEY_SPACE)) RLC_Trauma(0.5f);
        if (IsKeyPressed(KEY_C) && !shot) {
            /* recolocar la ruta: 4 waypoints cerca del centro aleatorios
             * (semilla del sistema: determinista por frame count) */
            for (int i = 0; i < 4; i++) {
                float uu = 0.5f + 0.32f*sinf(frame*0.7f + i*2.1f);
                float vv = 0.5f + 0.32f*cosf(frame*0.9f + i*1.7f);
                wps[i*3+0] = (uu - 0.5f) * TW * 0.5f;
                wps[i*3+1] = sampleH(hm, TW, TH, uu, vv) * 8.0f + 0.4f;
                wps[i*3+2] = (vv - 0.5f) * TH * 0.5f;
            }
            RLR3_Shutdown();
            RLR3_Init(20261215u);
            RLR3_TerrainCfg c3 = { .heightScale = 8.0f, .gridStep = 0.5f, .step = 2 };
            { RLT_SCOPE(z, "rlr3_terrain");
                terrain = RLR3_TerrainFromBytes(hm, TW, TH, &c3);
            RLT_ENDZ(z); }
            route = RLR3_AddRoute(wps, 4, 200);
            RLR3_MeshGrid(terrain, &gw, &gh);
        }

        RLT_FrameBegin();
        RLC_Tick(GetFrameTime());

        RLT_Begin("render");
        float p[3], tg[3], fov;
        RLC_Get3D(p, tg, &fov);
        Camera3D camera = { 0 };
        camera.position = (Vector3){ p[0], p[1], p[2] };
        camera.target = (Vector3){ tg[0], tg[1], tg[2] };
        camera.up = (Vector3){ 0, 1, 0 };
        camera.fovy = fov;
        camera.projection = CAMERA_PERSPECTIVE;
        BeginMode3D(camera);
            ClearBackground((Color){ 14, 13, 18, 255 });
            /* terreno: wireframe por rejilla efectiva (LOD visible) */
            int vcount = 0;
            const float *v = RLR3_MeshVerts(terrain, &vcount);
            for (int j = 0; j < gh; j++)
                for (int i = 0; i < gw - 1; i++) {
                    int a = j*gw+i, b = a+1;
                    DrawLine3D((Vector3){v[a*3],v[a*3+1],v[a*3+2]},
                               (Vector3){v[b*3],v[b*3+1],v[b*3+2]},
                               (Color){ 90, 160, 120, 255 });
                }
            for (int i = 0; i < gw; i++)
                for (int j = 0; j < gh - 1; j++) {
                    int a = j*gw+i, b = a+gw;
                    DrawLine3D((Vector3){v[a*3],v[a*3+1],v[a*3+2]},
                               (Vector3){v[b*3],v[b*3+1],v[b*3+2]},
                               (Color){ 90, 160, 120, 255 });
                }
            /* la ruta flotando sobre el valle */
            int rc = 0;
            const float *rp = RLR3_RoutePts(route, &rc);
            for (int s = 0; s < rc - 1; s++)
                DrawLine3D((Vector3){rp[s*3],rp[s*3+1],rp[s*3+2]},
                           (Vector3){rp[(s+1)*3],rp[(s+1)*3+1],rp[(s+1)*3+2]},
                           (Color){ 255, 200, 60, 255 });
            for (int i = 0; i < 4; i++)
                DrawSphere((Vector3){wps[i*3],wps[i*3+1],wps[i*3+2]}, 0.3f,
                           (Color){ 255, 120, 60, 255 });
        EndMode3D();

        DrawText(TextFormat("fuente: %s   grid: %dx%d   verts: %d   LOD: F2/F3/F4",
                 fuente, gw, gh, vcount),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("ESPACIO trauma   C recoloca ruta", 12, 34, 16,
                 (Color){ 150, 160, 190, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("r3_verts", (double)vcount);
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLR3_Shutdown();
    RLC_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
