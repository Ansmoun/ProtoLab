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

static Color colorDeTile(uint16_t tile, uint16_t tierra, uint16_t hierba,
                         uint16_t agua0, uint16_t agua1, uint16_t puente)
{
    if (tile == hierba) return (Color){ 72, 168, 72, 255 };
    if (tile == tierra) return (Color){ 122, 88, 62, 255 };
    if (tile == agua0)  return (Color){ 64, 120, 220, 255 };
    if (tile == agua1)  return (Color){ 96, 150, 240, 255 };
    if (tile == puente) return (Color){ 200, 180, 120, 255 };
    return (Color){ 160, 160, 160, 255 };
}

/* modo --wang (F0): lago por autotile wang + rocas weighted randomize.
 * Devuelve alfa 0 si el tile no es de los nuevos (el llamador conserva
 * el color base).                                                       */
static Color colorWang(uint16_t tile, uint16_t lagoC, uint16_t lagoN,
                       uint16_t lagoS, uint16_t lagoNO, uint16_t lagoNE,
                       uint16_t lagoSO, uint16_t lagoSE,
                       uint16_t roca1, uint16_t roca2)
{
    if (tile == lagoC)  return (Color){ 70, 190, 235, 255 };
    if (tile == lagoN)  return (Color){ 110, 210, 245, 255 };
    if (tile == lagoS)  return (Color){ 50, 180, 225, 255 };
    if (tile == lagoNO || tile == lagoNE
        || tile == lagoSO || tile == lagoSE)
        return (Color){ 90, 195, 240, 255 };
    if (tile == roca1)  return (Color){ 155, 150, 140, 255 };
    if (tile == roca2)  return (Color){ 65, 60, 55, 255 };
    return (Color){ 0, 0, 0, 0 };
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240, modoWang = 0;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--wang")) modoWang = 1;
    }

    GTLWorld *w;
    {
        GTLConfig cfg = {0};
        cfg.mapW = MAP_W; cfg.mapH = MAP_H; cfg.layerCount = 2;
        cfg.texId = 1; cfg.tileW = TS; cfg.tileH = TS;
        cfg.margin = 0; cfg.spacing = 0; cfg.atlasW = 512; cfg.atlasH = 512;
        w = GTL_New(&cfg);
    }
    uint16_t tierra = GTL_AddTile(w, 0, 0);
    uint16_t hierba = GTL_AddTile(w, 1, 0);
    uint16_t agua0  = GTL_AddTile(w, 0, 1);
    uint16_t agua1  = GTL_AddTile(w, 1, 1);
    uint16_t puente = GTL_AddTile(w, 2, 0);
    GTL_SetSolid(w, tierra, true, false);
    GTL_SetSolid(w, hierba, true, false);
    uint16_t fr[2] = { agua0, agua1 };
    GTL_SetAnim(w, agua0, 2.0f, fr, 2);
    GTL_SetTerrain(w, tierra, 1, 0xFF);
    GTL_SetTerrain(w, hierba, 1, 0xFF & ~(1u << 0));

    /* el mapa de la demo headless: dos pisos, foso, plataforma flotante */
    GTL_Fill(w, 0, 0, 42, MAP_W - 1, 44, tierra, 0);
    GTL_Fill(w, 0, 60, 42, 65, 44, GTL_EMPTY, 0);
    GTL_Fill(w, 0, 30, 34, 38, 34, hierba, 0);
    GTL_Autotile(w, 0, 0, 42, MAP_W - 1, 42, 1);
    GTL_Fill(w, 1, 60, 43, 65, 44, agua0, 0);

    /* jugador apoyado sobre el suelo (x=34 tiles, bajo la plataforma
     * flotante), visible durante TODO el paseo de cámara (320..480) */
    float px = 34.0f * TS;
    float py = 42.0f * TS - 14.0f;
    if (!GTL_SolidRect(w, 0, &(GTLRect){ px, py + 14.0f, 12.0f, 1.0f }))
        py = 43.0f * TS;

    /* modo --wang (F0): lago por autotile wang en el suelo visible del
     * paseo (tiles 36..45 x 39..42) y rocas por WeightedRandomize (fila
     * 42, tiles 50..57). La captura SIN el flag queda idéntica.         */
    uint16_t lagoC = 0, lagoN = 0, lagoS = 0, lagoNO = 0, lagoNE = 0,
             lagoSO = 0, lagoSE = 0, roca1 = 0, roca2 = 0;
    if (modoWang) {
        lagoC  = GTL_AddTile(w, 0, 2);
        lagoN  = GTL_AddTile(w, 1, 2);
        lagoS  = GTL_AddTile(w, 2, 2);
        lagoNO = GTL_AddTile(w, 3, 2);
        lagoNE = GTL_AddTile(w, 4, 2);
        lagoSO = GTL_AddTile(w, 5, 2);
        lagoSE = GTL_AddTile(w, 6, 2);
        roca1  = GTL_AddTile(w, 7, 2);
        roca2  = GTL_AddTile(w, 8, 2);
        uint8_t wC[8]  = { 1, 1, 1, 1, 1, 1, 1, 1 };
        uint8_t wN[8]  = { 0, 0, 1, 1, 1, 1, 1, 0 };
        uint8_t wS[8]  = { 1, 1, 1, 0, 0, 0, 1, 1 };
        uint8_t wNO[8] = { 0, 0, 1, 1, 1, 0, 0, 0 };
        uint8_t wNE[8] = { 0, 0, 0, 0, 1, 1, 1, 0 };
        uint8_t wSO[8] = { 1, 1, 1, 0, 0, 0, 0, 0 };
        uint8_t wSE[8] = { 0, 0, 0, 0, 1, 0, 0, 0 };
        GTL_SetWang(w, lagoC, wC);
        GTL_SetWang(w, lagoN, wN);
        GTL_SetWang(w, lagoS, wS);
        GTL_SetWang(w, lagoNO, wNO);
        GTL_SetWang(w, lagoNE, wNE);
        GTL_SetWang(w, lagoSO, wSO);
        GTL_SetWang(w, lagoSE, wSE);
        GTL_Fill(w, 0, 36, 39, 45, 42, lagoC, 0);
        int lagos = GTL_AutotileWang(w, 0, 36, 39, 45, 42);

        GTLWeight rocas[2] = { { roca1, 1 }, { roca2, 3 } };
        uint32_t rng = 20261218;
        int rocasN = GTL_WeightedRandomize(w, 0, 50, 42, 57, 42,
                                           rocas, 2, &rng);
        printf("wang: lago %d celdas, rocas %d\n", lagos, rocasN);
    }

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
                Color col = colorDeTile(quads[i].tile, tierra, hierba,
                                        agua0, agua1, puente);
                if (modoWang) {
                    Color cw = colorWang(quads[i].tile, lagoC, lagoN, lagoS,
                                         lagoNO, lagoNE, lagoSO, lagoSE,
                                         roca1, roca2);
                    if (cw.a != 0)
                        col = cw;
                }
                DrawRectangle((int)(quads[i].x - camX), (int)(quads[i].y - camY),
                              (int)quads[i].w, (int)quads[i].h, col);
            }
            total += n;
        }
        quadsVistos = total;
        DrawRectangle((int)(px - camX), (int)(py - camY), 12, 14,
                      (Color){ 240, 200, 70, 255 });
        DrawText(TextFormat("gtiles  quads: %d  t: %.2f", quadsVistos, time),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText(modoWang
                 ? "lago wang (autotile por colores) + rocas weighted (16 px/tile)"
                 : "culling por camara + autotile + agua animada (16 px/tile)",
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
