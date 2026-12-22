/* demo_gtiles_visual.c — demo visual autónoma de gtiles (protocolo de
 * madurez): el mapa de plataformas de la demo headless ("8 fases")
 * RENDERIZADO — suelo de tierra con coronación de hierba por autotile,
 * plataforma flotante, foso con agua animada y jugador apoyado.
 * Sin textura de atlas: cada quad del cull se pinta con el color de su
 * tile (el módulo decide QUÉ se ve y DÓNDE; esto solo pinta).
 * Determinista: paso fijo 60 Hz, cámara en paseo lineal, tiempo inyectado.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "gtiles.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAP_W 256
#define MAP_H 64
#define TS    16
#define WIN_W 960
#define WIN_H 540

static Color colorOfTile(uint16_t tile, uint16_t terrain, uint16_t grass,
                         uint16_t water0, uint16_t water1, uint16_t bridge)
{
    if (tile == grass) return (Color){ 72, 168, 72, 255 };
    if (tile == terrain) return (Color){ 122, 88, 62, 255 };
    if (tile == water0)  return (Color){ 64, 120, 220, 255 };
    if (tile == water1)  return (Color){ 96, 150, 240, 255 };
    if (tile == bridge) return (Color){ 200, 180, 120, 255 };
    return (Color){ 160, 160, 160, 255 };
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    GTLWorld *w;
    {
        GTLConfig cfg = {0};
        cfg.mapW = MAP_W; cfg.mapH = MAP_H; cfg.layerCount = 2;
        cfg.texId = 1; cfg.tileW = TS; cfg.tileH = TS;
        cfg.margin = 0; cfg.spacing = 0; cfg.atlasW = 512; cfg.atlasH = 512;
        w = GTL_New(&cfg);
    }
    uint16_t terrain = GTL_AddTile(w, 0, 0);
    uint16_t grass = GTL_AddTile(w, 1, 0);
    uint16_t water0  = GTL_AddTile(w, 0, 1);
    uint16_t water1  = GTL_AddTile(w, 1, 1);
    uint16_t bridge = GTL_AddTile(w, 2, 0);
    GTL_SetSolid(w, terrain, true, false);
    GTL_SetSolid(w, grass, true, false);
    uint16_t fr[2] = { water0, water1 };
    GTL_SetAnim(w, water0, 2.0f, fr, 2);
    GTL_SetTerrain(w, terrain, 1, 0xFF);
    GTL_SetTerrain(w, grass, 1, 0xFF & ~(1u << 0));

    /* el mapa de la demo headless: dos pisos, foso, plataforma flotante */
    GTL_Fill(w, 0, 0, 42, MAP_W - 1, 44, terrain, 0);
    GTL_Fill(w, 0, 60, 42, 65, 44, GTL_EMPTY, 0);
    GTL_Fill(w, 0, 30, 34, 38, 34, grass, 0);
    GTL_Autotile(w, 0, 0, 42, MAP_W - 1, 42, 1);
    GTL_Fill(w, 1, 60, 43, 65, 44, water0, 0);

    /* jugador apoyado sobre el suelo (x=34 tiles, bajo la plataforma
     * flotante), visible durante TODO el paseo de cámara (320..480) */
    float px = 34.0f * TS;
    float py = 42.0f * TS - 14.0f;
    if (!GTL_SolidRect(w, 0, &(GTLRect){ px, py + 14.0f, 12.0f, 1.0f }))
        py = 43.0f * TS;

    SetTraceLogLevel(LOG_ERROR);
    SetTargetFPS(0);
    InitWindow(WIN_W, WIN_H, "gtiles: el mapa jugado");
    double time = 0.0;
    int frame = 0;
    int quadsVistos = 0;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        float camX = 320.0f + (float)frame * (160.0f / (float)frames);
        float camY = 34.0f * TS - 40.0f;
        GTLRect view = { camX, camY, (float)WIN_W, (float)WIN_H };

        BeginDrawing();
        ClearBackground((Color){ 24, 26, 34, 255 });
        GTLQuad quads[2048];
        int total = 0;
        for (uint8_t layer = 0; layer < 2; layer++) {
            int n = GTL_Cull(w, layer, &view, time, quads, 2048);
            for (int i = 0; i < n; i++) {
                DrawRectangle((int)(quads[i].x - camX), (int)(quads[i].y - camY),
                              (int)quads[i].w, (int)quads[i].h,
                              colorOfTile(quads[i].tile, terrain, grass,
                                          water0, water1, bridge));
            }
            total += n;
        }
        quadsVistos = total;
        DrawRectangle((int)(px - camX), (int)(py - camY), 12, 14,
                      (Color){ 240, 200, 70, 255 });
        DrawText(TextFormat("gtiles  quads: %d  t: %.2f", quadsVistos, time),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("culling por camara + autotile + agua animada (16 px/tile)",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        EndDrawing();

        time += 1.0 / 60.0;
        frame++;
    }

    GTL_Free(w);
    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    if (shot) printf("captura: %s (quads %d)\n", shotPath, quadsVistos);
    return 0;
}
