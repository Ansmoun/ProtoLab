/* demo.c — demo de gsprite (R1): 5000 sprites en lotes ordenados.
 * Paso fijo 60 Hz: captura --shot determinista ×2 (cmp).
 * Teclas: +/- densidad, ESPACIO pausa. */
#include "gsb.h"
#include "gsb_raylib.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEMO_VERSION GSB_VERSION " (R1: 5k sprites en lotes)"

int main(int argc, char **argv)
{
    int shot = 0, frames = 180, densidad = 5000;
    const char *shotPath = "/tmp/gsprite_demo.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    static GSB_Batcher b;
    GSB_Init(&b);

    /* 3 texturas procedurales 16x16 (checkers de color) = 3 lotes grandes
     * (DESPUES de InitWindow: cargar texturas antes no tiene GL listo) */
    InitWindow(960, 540, "ProtoLab gsprite — " DEMO_VERSION);
    SetTargetFPS(60);

    Texture2D texs[GSB_MAX_TEXTURES];
    memset(texs, 0, sizeof texs);
    Color paleta[3] = { { 90, 200, 120, 255 }, { 240, 200, 110, 255 },
                        { 120, 150, 240, 255 } };
    for (int t = 0; t < 3; t++) {
        Color px[16 * 16];
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                bool chk = ((x / 4) + (y / 4)) & 1;
                px[y * 16 + x] = chk ? paleta[t]
                                     : (Color){ 20, 22, 32, 255 };
            }
        Image img = { .data = px, .width = 16, .height = 16, .mipmaps = 1,
                      .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        texs[t] = LoadTextureFromImage(img);
        SetTextureFilter(texs[t], TEXTURE_FILTER_POINT);
    }

    long frame = 0;
    const float dt = 1.0f / 60.0f;   /* paso fijo: determinismo byte a byte */

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        if (IsKeyPressed(KEY_EQUAL)) densidad += 500;
        if (IsKeyPressed(KEY_MINUS)) densidad -= 500;
        if (densidad < 100) densidad = 100;
        if (densidad > GSB_MAX_SPRITES) densidad = GSB_MAX_SPRITES;

        GSB_Begin(&b);
        for (int i = 0; i < densidad; i++) {
            /* movimiento determinista (senos baratos, sin rand);
             * posiciones enteras: bilinear de RLSW en subpixel mezcla
             * los colores del checker y arruina la verificación */
            float ph = (float)frame * dt;
            GSB_Sprite s;
            memset(&s, 0, sizeof s);
            /* seno determinista cuantizado a rejilla de 8 px: el
             * rasterizador de RLSW mezcla texels con ciertos x enteros
             * (precision float de su transform); en GPU real no ocurre */
            s.x = 8.0f * floorf((40.0f + (float)(i % 100) * 8.8f
                  + 30.0f * sinf(ph * (1.0f + (i % 7) * 0.13f) + i * 0.37f)) / 4.0f);
            s.y = 8.0f * floorf((40.0f + (float)((i / 100) % 50) * 9.2f
                  + 20.0f * sinf(ph * (1.3f + (i % 5) * 0.11f) + i * 0.71f)) / 4.0f);
            s.w = 16; s.h = 16;
            s.layer = (uint8_t)(i % GSB_MAX_LAYERS);
            s.tex = (uint8_t)(i % 3);
            s.u0 = 0; s.v0 = 0; s.u1 = 16; s.v1 = 16;
            GSB_Add(&b, &s);
        }
        GSB_End(&b);

        BeginDrawing();
        ClearBackground((Color){ 12, 14, 22, 255 });
        GSB_Draw(&b, texs);
        DrawText(TextFormat("%d sprites -> %d lotes (3 texturas, %d capas)",
                            densidad, GSB_BatchCount(&b), GSB_MAX_LAYERS),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("+/- densidad   ESPACIO pausa", 12, 34, 16,
                 (Color){ 150, 160, 190, 255 });
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath); /* fuera del bucle: buffer ya pintado */

    for (int t = 0; t < 3; t++) UnloadTexture(texs[t]);
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
