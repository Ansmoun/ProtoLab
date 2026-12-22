// telemetry.h — tablon de telemetria para los demos de rlight (solo cabecera).
//   F1: mostrar/ocultar el tablon
//   F2: alternar limite de FPS (60 / libre)
//   F3: alternar lightmap suave (bilinear) / bloques retro
//
// Es un utilitario del DEMO, no del motor: usa solo GetFPS/GetFrameTime.
// El ancho del panel se calcula con MeasureText: ninguna linea se recorta.

#ifndef RL_TELEMETRY_H
#define RL_TELEMETRY_H

#include "raylib.h"
#include <stdio.h>
#include <string.h>

#define RLT_EXTRA_N 5

typedef struct {
    int visible;
    int unlocked;   // 0 = limitado a 60; 1 = libre
    int smooth;     // 1 = lightmap bilinear; 0 = bloques retro
    char extra[RLT_EXTRA_N][160]; // lineas libres del demo
    char help[160]; // leyenda de teclas del demo (vacia = no se dibuja)
} RLTelemetry;

static inline void RLT_Init(RLTelemetry *tl)
{
    tl->visible = true;
    tl->unlocked = 0;
    tl->smooth = 1;
    for (int i = 0; i < RLT_EXTRA_N; i++) tl->extra[i][0] = 0;
    tl->help[0] = 0;
}

static inline void RLT_Update(RLTelemetry *tl, int luces, int celdas)
{
    if (IsKeyPressed(KEY_F1)) tl->visible = !tl->visible;
    if (IsKeyPressed(KEY_F2)) {
        tl->unlocked = !tl->unlocked;
        SetTargetFPS(tl->unlocked ? 0 : 60);
    }
    if (IsKeyPressed(KEY_F3)) tl->smooth = !tl->smooth;
    if (!tl->visible) return;

    char lineas[10][96];
    snprintf(lineas[0], 96, "RLIGHT TELEMETRIA  (F1 cierra | F2 fps | F3 filtro)");
    snprintf(lineas[1], 96, "FPS: %d   frame: %.2f ms   limite: %s   filtro: %s",
             GetFPS(), GetFrameTime() * 1000.0f,
             tl->unlocked ? "LIBRE" : "60 fps", tl->smooth ? "bilinear" : "bloques");
    snprintf(lineas[2], 96, "luces activas: %d   rejilla: %s", luces,
             celdas > 0 ? "activa" : "off");
    for (int i = 0; i < RLT_EXTRA_N; i++)
        snprintf(lineas[3 + i], 96, "%s", tl->extra[i]);
    int n = 3 + RLT_EXTRA_N;
    if (tl->help[0]) snprintf(lineas[n++], 96, "%s", tl->help);
    snprintf(lineas[n++], 96, "raylib %s", RAYLIB_VERSION);

    int filas = 0;
    for (int i = 0; i < n; i++)
        if (i >= 3 && i < 3 + RLT_EXTRA_N && !lineas[i][0]) continue; else filas++;
    int w = 400;
    for (int i = 0; i < n; i++) {
        int lw = MeasureText(lineas[i], 18) + 20;
        if (lw > w) w = lw;
    }
    int h = 20 + filas * 22 + 10;
    DrawRectangle(10, 10, w, h, (Color){ 8, 8, 12, 210 });
    DrawRectangleLinesEx((Rectangle){ 10, 10, w, h }, 1, (Color){ 90, 200, 255, 255 });
    int y = 18;
    for (int i = 0; i < n; i++) {
        if (i >= 3 && i < 3 + RLT_EXTRA_N && !lineas[i][0]) continue;
        Color c = (i == 1) ? (Color){ 120, 255, 140, 255 } : (Color){ 210, 210, 220, 255 };
        DrawText(lineas[i], 20, y, 18, c);
        y += 22;
    }
}

#endif // RL_TELEMETRY_H
