// telemetry.h — tablon de telemetria para los demos de rlight (solo cabecera).
//   F1: mostrar/ocultar el tablon
//   F2: alternar limite de FPS (60 / libre)
//   F3: alternar lightmap suave (bilinear) / bloques retro
//
// Es un utilitario del DEMO, no del motor: usa solo GetFPS/GetFrameTime.

#ifndef RL_TELEMETRY_H
#define RL_TELEMETRY_H

#include "raylib.h"
#include <stdio.h>

typedef struct {
    int visible;
    int unlocked;   // 0 = limitado a 60; 1 = libre
    int smooth;     // 1 = lightmap bilinear; 0 = bloques retro
    char extra[160];
    char extra2[160]; // desglose del motor por subsistema
    char extra3[160]; // 3a linea libre (resto del frame)
} RLTelemetry;

static inline void RLT_Init(RLTelemetry *tl)
{
    tl->visible = true;
    tl->unlocked = 0;
    tl->smooth = 1;
    tl->extra[0] = 0;
    tl->extra2[0] = 0;
    tl->extra3[0] = 0;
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

    char lineas[8][96];
    snprintf(lineas[0], 96, "RLIGHT TELEMETRIA  (F1 cierra | F2 fps | F3 filtro)");
    snprintf(lineas[1], 96, "FPS: %d    frame: %.2f ms", GetFPS(), GetFrameTime() * 1000.0f);
    snprintf(lineas[2], 96, "limite: %s    filtro: %s",
             tl->unlocked ? "LIBRE" : "60 fps", tl->smooth ? "bilinear" : "bloques");
    snprintf(lineas[3], 96, "luces activas: %d    rejilla: %s", luces, celdas > 0 ? "activa" : "off");
    snprintf(lineas[4], 96, "%s", tl->extra);
    snprintf(lineas[5], 96, "%s", tl->extra2);
    snprintf(lineas[6], 96, "%s", tl->extra3);
    snprintf(lineas[7], 96, "raylib %s", RAYLIB_VERSION);

    int w = 560, h = 20 + 8 * 22 + 10;
    DrawRectangle(10, 10, w, h, (Color){ 8, 8, 12, 210 });
    DrawRectangleLinesEx((Rectangle){ 10, 10, w, h }, 1, (Color){ 90, 200, 255, 255 });
    for (int i = 0; i < 8; i++) {
        Color c = (i == 1) ? (Color){ 120, 255, 140, 255 } : (Color){ 210, 210, 220, 255 };
        DrawText(lineas[i], 20, 18 + i * 22, 18, c);
    }
}

#endif // RL_TELEMETRY_H
