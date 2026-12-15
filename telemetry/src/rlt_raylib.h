// rlt_raylib.h — capa fina de Telemetria: overlay para raylib (solo cabecera).
//
// Lee del nucleo (rlt.h) y dibuja: texto plano primero (r_speeds), barras de
// presupuesto (stat de Unreal) y sparklines de historia (escalon 3, ImGui).
// ESCALONES DE CALIDAD (parametrizado, nada de todo-o-nada):
//   0 = apagado | 1 = linea de frame | 2 = +canales y presupuestos
//   3 = +sparklines de historia
// F1 conmuta el escalon en vivo (RLTO_Hotkeys); el consumidor decide si la llama.
// No toca el nucleo: es SOLO LECTURA. El coste del overlay es del overlay.

#ifndef RLT_RAYLIB_H
#define RLT_RAYLIB_H

#include "raylib.h"
#include "rlt.h"
#include <stdio.h>
#include <string.h>

#define RLTO_MAX_ROWS 48
#define RLTO_BAR_W 140.0f

typedef struct {
    int   quality;   // 0..3
    int   x, y;
    float scale;     // px por ms de las barras (defecto 10)
} RLTO_State;

static RLTO_State RLTO = { 2, 10, 10, 10.0f };

static inline void RLTO_SetQuality(int q) { RLTO.quality = q; if (RLTO.quality < 0) RLTO.quality = 0; if (RLTO.quality > 3) RLTO.quality = 3; }
static inline int  RLTO_GetQuality(void)  { return RLTO.quality; }
static inline void RLTO_SetPos(int x, int y) { RLTO.x = x; RLTO.y = y; }
static inline void RLTO_SetScale(float pxPerMs) { RLTO.scale = pxPerMs > 0.0f ? pxPerMs : 10.0f; }
static inline void RLTO_Hotkeys(void)     { if (IsKeyPressed(KEY_F1)) RLTO_SetQuality((RLTO.quality + 1) % 4); }

static inline void RLTO_bar(float x, float y, float w, float frac, int over)
{
    Color c = over ? (Color){ 235, 80, 70, 255 } : (Color){ 120, 220, 130, 255 };
    if (w > RLTO_BAR_W) w = RLTO_BAR_W;
    if (frac > 1.0f) frac = 1.0f;
    DrawRectangle((int)x, (int)y, (int)(RLTO_BAR_W), 8, (Color){ 255, 255, 255, 24 });
    DrawRectangle((int)x, (int)y, (int)(RLTO_BAR_W * frac), 8, c);
    DrawRectangleLinesEx((Rectangle){ x, y, RLTO_BAR_W, 8 }, 1, (Color){ 255, 255, 255, 40 });
}

static inline void RLTO_spark(float x, float y, const float *hist, int len, float maxV, int over)
{
    Color c = over ? (Color){ 235, 80, 70, 220 } : (Color){ 120, 220, 130, 220 };
    int n = len > (int)RLTO_BAR_W ? (int)RLTO_BAR_W : len;
    for (int i = 0; i < n; i++) {
        // del mas viejo (izquierda) al mas nuevo (derecha), anillo
        int idx = (len + len - n + i) % (len > 0 ? len : 1);
        float v = hist[idx];
        if (maxV < 0.0001f) maxV = 1.0f;
        float h = v / maxV * 14.0f;
        if (h > 14.0f) h = 14.0f;
        DrawRectangle((int)(x + i), (int)(y + 14.0f - h), 1, (int)(h < 1.0f ? 1.0f : h), c);
    }
    DrawLine((int)x, (int)(y + 14), (int)(x + RLTO_BAR_W), (int)(y + 14), (Color){ 255, 255, 255, 30 });
}

static inline void RLTO_Draw(void)
{
    if (RLTO.quality <= 0) return;

    char line[160];
    const int FS = 16, ROW = 18;
    int x = RLTO.x, y = RLTO.y;
    int w = 420;

    DrawRectangle(x, y, w, 26, (Color){ 8, 8, 12, 200 });
    snprintf(line, sizeof line, "TELEMETRIA  (F1 %s)", 
             RLTO.quality == 1 ? "canales" : RLTO.quality == 2 ? "historia" : "apagar");
    DrawText(line, x + 8, y + 6, FS, (Color){ 90, 200, 255, 255 });
    y += 26;

    // linea de frame (escalon 1): FPS, ms del frame, presupuesto global con barra
    double fm = RLT_FrameMs();
    int over = RLT_FrameOverBudget();
    snprintf(line, sizeof line, "FPS %d   frame %.2f ms%s", GetFPS(), fm, over ? "  [OVER]" : "");
    DrawRectangle(x, y, w, ROW + 6, (Color){ 8, 8, 12, 200 });
    DrawText(line, x + 8, y + 4, FS, over ? (Color){ 235, 80, 70, 255 } : (Color){ 120, 255, 140, 255 });
    if (fm > 0.0 && fm * RLTO.scale > 0.5f)
        RLTO_bar(x + 8 + MeasureText(line, FS) + 12, y + 7, fm * RLTO.scale, 1.0f, over);
    y += ROW + 6;

    if (RLTO.quality < 2) return;

    // canales ordenados por coste del frame (desc): una pasada simple
    RLT_Info rows[RLTO_MAX_ROWS];
    int n = RLT_N();
    if (n > RLTO_MAX_ROWS) n = RLTO_MAX_ROWS;
    for (int i = 0; i < n; i++) RLT_Get(i, &rows[i]);
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++)
            if (rows[j].ms > rows[i].ms) { RLT_Info t = rows[i]; rows[i] = rows[j]; rows[j] = t; }

    for (int i = 0; i < n; i++) {
        RLT_Info *r = &rows[i];
        if (r->type == RLT_SCOPE_CH) {
            float frac = r->budgetMs > 0.0 ? (float)(r->ms / r->budgetMs) : 0.0f;
            float bw = (float)(r->ms * RLTO.scale);
            snprintf(line, sizeof line, "%-14s %7.2f ms%s", r->name, r->ms, r->over ? " >pres" : "");
            DrawText(line, x + 8, y + 4, FS, r->over ? (Color){ 235, 80, 70, 255 } : (Color){ 210, 210, 220, 255 });
            RLTO_bar(x + 180, y + 8, bw, frac, r->over);
            if (RLTO.quality >= 3 && r->histLen > 1) {
                float maxV = (float)(r->maxMs > 0.0 ? r->maxMs : 1.0);
                RLTO_spark(x + 180 + (int)RLTO_BAR_W + 8, y + 4, r->history, r->histLen, maxV, r->over);
            }
        } else if (r->type == RLT_COUNT_CH) {
            snprintf(line, sizeof line, "%-14s x %ld", r->name, r->count);
            DrawText(line, x + 8, y + 4, FS, (Color){ 170, 190, 230, 255 });
        } else {
            snprintf(line, sizeof line, "%-14s = %.0f", r->name, r->ms);
            DrawText(line, x + 8, y + 4, FS, (Color){ 200, 170, 220, 255 });
            if (RLTO.quality >= 3 && r->histLen > 1)
                RLTO_spark(x + 180 + (int)RLTO_BAR_W + 8, y + 4, r->history, r->histLen,
                           (float)(r->maxMs > 0.0 ? r->maxMs : 1.0), 0);
        }
        y += ROW + 4;
    }

    snprintf(line, sizeof line, "raylib %s  |  nucleo RLT", RAYLIB_VERSION);
    DrawText(line, x + 8, y + 4, 13, (Color){ 130, 130, 140, 255 });
}

#endif // RLT_RAYLIB_H
