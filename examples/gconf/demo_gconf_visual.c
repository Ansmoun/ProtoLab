/* demo_gconf_visual.c — demo visual autónoma de gconf (protocolo de
 * madurez): el MENÚ DE AJUSTES del schema, jugado en vivo. Lo que se ve
 * es el estado REAL del núcleo por API: cambios que validan y aplican
 * (verde), un valor FUERA de límites que el schema CLAMPEA (rojo), el
 * hot-reload con callback contando disparos, y la persistencia de los
 * overrides con Dump/LoadOverrides (cian). Determinista: paso fijo
 * 60 Hz, guion por frames, sin reloj del sistema.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "gconf.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 960
#define WIN_H 540

static int g_changes = 0;
static void al_cambiar(const char *name, void *ud)
{
    (void)name; (void)ud;
    g_changes++;
}

typedef struct {
    const char *label;
    int id;
    int64_t value;
    bool clampeado;
    int fila;
} Fila;

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    GCConfig cfg = { 0 };
    if (GC_Init(&cfg) != GC_OK) return 1;
    GC_Define("audio.volumen", GC_INT, 80, NULL, 0, 100);
    GC_Define("video.ancho", GC_INT, 1280, NULL, 320, 3840);
    GC_Define("video.pantalla", GC_INT, 0, NULL, 0, 1);
    GC_Define("juego.dificultad", GC_INT, 1, NULL, 0, 2);
    GC_OnChange("audio.volumen", al_cambiar, NULL);
    GC_OnChange("video.ancho", al_cambiar, NULL);

    Fila filas[4] = {
        { "audio.volumen",     -1, 0, false, 0 },
        { "video.ancho",       -1, 0, false, 1 },
        { "video.pantalla",    -1, 0, false, 2 },
        { "juego.dificultad",  -1, 0, false, 3 },
    };
    for (int i = 0; i < 4; i++) filas[i].id = GC_Id(filas[i].label);

    const Color C_GREEN = { 90, 200, 120, 255 };
    const Color C_RED  = { 200, 80, 80, 255 };
    const Color C_CYAN  = { 80, 170, 220, 255 };
    char notice[96] = "";
    Color cNotice = C_GREEN;
    bool persistido = false;
    uint8_t blob[4096];
    uint32_t blobLen = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "gconf: ajustes con schema");
    SetTargetFPS(0);
    int frame = 0;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        frame++;
        notice[0] = '\0';
        if (frame == 30) {
            GC_SetInt(filas[0].id, 55);          /* dentro de límites: aplica */
            snprintf(notice, sizeof notice, "SET audio.volumen=55 (valido)", g_changes);
        }
        if (frame == 70) {
            GC_SetInt(filas[1].id, 2560);
            snprintf(notice, sizeof notice, "SET video.ancho=2560 (valido)");
        }
        if (frame == 110) {
            GC_SetInt(filas[0].id, 500);         /* fuera de límites: CLAMP a 100 */
            snprintf(notice, sizeof notice, "SET audio.volumen=500 -> CLAMP a 100");
            cNotice = C_RED;
        }
        if (frame == 150) {
            blobLen = GC_DumpOverrides(blob, sizeof blob);
            GC_ResetAll();
            GC_LoadOverrides(blob, blobLen);     /* los overrides sobreviven */
            persistido = true;
            snprintf(notice, sizeof notice, "OVERRIDES persistidos y recargados (%u B)", blobLen);
            cNotice = C_CYAN;
        }
        for (int i = 0; i < 4; i++) {
            filas[i].value = GC_GetInt(filas[i].id, -1);
            filas[i].clampeado = GC_IsOverridden(filas[i].id) &&
                                 (i == 0 && filas[i].value == 100);
        }

        BeginDrawing();
        ClearBackground((Color){ 22, 24, 32, 255 });
        DrawText("gconf — ajustes (schema = la ley)", 60, 36, 24,
                 (Color){ 200, 220, 255, 255 });
        for (int i = 0; i < 4; i++) {
            int y = 90 + i * 56;
            DrawRectangle(60, y, 840, 44, (Color){ 52, 58, 74, 255 });
            DrawText(filas[i].label, 76, y + 13, 17, (Color){ 220, 225, 235, 255 });
            if (i == 0) {
                /* barra de volumen con el valor vigente del núcleo */
                DrawRectangle(560, y + 16, 200, 12, (Color){ 40, 44, 56, 255 });
                int v = (int)filas[i].value;
                if (v < 0) v = 0; if (v > 100) v = 100;
                DrawRectangle(560, y + 16, 2 * v, 12, (Color){ 80, 170, 220, 255 });
                DrawText(TextFormat("%d", (int)filas[i].value), 775, y + 12, 17,
                         filas[i].clampeado ? C_RED : (Color){ 220, 225, 235, 255 });
                if (filas[i].clampeado)
                    DrawText("CLAMP", 820, y + 13, 15, C_RED);
            } else {
                const char *txt = (i == 2)
                    ? (filas[i].value ? "SI" : "NO")
                    : TextFormat("%d", (int)filas[i].value);
                if (i == 3)
                    txt = (filas[i].value == 0) ? "facil"
                        : (filas[i].value == 1) ? "normal" : "dificil";
                DrawText(txt, 760, y + 13, 17,
                         GC_IsOverridden(filas[i].id) ? C_GREEN
                                                      : (Color){ 150, 160, 190, 255 });
            }
        }
        if (notice[0])
            DrawText(TextFormat(">> %s", notice), 60, 330, 17, cNotice);
        DrawText(TextFormat("hot-reload: callback disparado %d veces", g_changes),
                 60, 356, 16, (Color){ 150, 160, 190, 255 });
        if (persistido)
            DrawText("OVERRIDES EN VIGOR (Dump/LoadOverrides)", 60, 382, 16, C_CYAN);
        DrawText("clamp en frontera · hot-reload explícito · overrides O(1) por id",
                 60, WIN_H - 26, 15, (Color){ 130, 140, 160, 255 });
        EndDrawing();
    }

    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    GC_Shutdown();
    if (shot) printf("captura: %s (cambios %d)\n", shotPath, g_changes);
    return 0;
}
