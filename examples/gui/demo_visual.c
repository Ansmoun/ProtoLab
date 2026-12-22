/* gui — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gui/captura_final.png --frames 240
 *
 * Escena: menú anclado (HUD inferior con 3 botones y puntero simulado
 * encima de "Jugar" -> hover), panel 9-slice con texto partido por
 * GUI_WrapText, banner con tween elástico (ping-pong, determinista por
 * frame), lista con clip (último ítem cortado por el borde) y versión.
 */
#include "raylib.h"

#include "../../modules/gui/src/gui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static float g_anchos[96];
static GUIFont g_font;

static void fuente_raylib(void) {
    Font f = GetFontDefault();
    for (int i = 0; i < 96; i++) {
        int gi = GetGlyphIndex(f, 32 + i);
        g_anchos[i] = f.recs[gi].width > 0.0f ? f.recs[gi].width : 6.0f;
    }
    g_font.lineHeight = 12.0f;
    g_font.baseline = 9.0f;
    g_font.first = 32;
    g_font.count = 96;
    g_font.widths = g_anchos;
    g_font.defaultWidth = 6.0f;
    GUI_SetFont(&g_font);
}

static void draw_wrapped(const char* s, float x, float y, float maxW,
                         Color c) {
    GUILine lines[16];
    int n = GUI_WrapText(s, maxW, lines, 16);
    for (int i = 0; i < n; i++)
        DrawText(TextFormat("%.*s", (int)lines[i].len, lines[i].start),
                 (int)x, (int)(y + i * g_font.lineHeight), 10, c);
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gui_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(800, 480, "gui demo visual");
    if (shot) SetTargetFPS(0);

    GUI_Init(NULL);
    fuente_raylib();

    /* HUD inferior anclado + 3 botones */
    GUIDef hud = {0};
    hud.nombre = "hud"; hud.parent = -1;
    hud.ax0 = 0.0f; hud.ay0 = 0.8f; hud.ax1 = 1.0f; hud.ay1 = 1.0f;
    int idHud = GUI_Define(&hud);

    GUIDef bJugar = {0};
    bJugar.nombre = "btn_jugar"; bJugar.parent = idHud;
    bJugar.ax0 = 0.05f; bJugar.ay0 = 0.25f; bJugar.ax1 = 0.25f; bJugar.ay1 = 0.75f;
    int idJugar = GUI_Define(&bJugar);

    GUIDef bOpc = {0};
    bOpc.nombre = "btn_opciones"; bOpc.parent = idHud;
    bOpc.ax0 = 0.30f; bOpc.ay0 = 0.25f; bOpc.ax1 = 0.50f; bOpc.ay1 = 0.75f;
    int idOpc = GUI_Define(&bOpc);

    GUIDef bSalir = {0};
    bSalir.nombre = "btn_salir"; bSalir.parent = idHud;
    bSalir.ax0 = 0.55f; bSalir.ay0 = 0.25f; bSalir.ax1 = 0.75f; bSalir.ay1 = 0.75f;
    int idSalir = GUI_Define(&bSalir);

    /* panel con 9-slice arriba-izquierda + lista con clip a la derecha */
    GUIDef panel = {0};
    panel.nombre = "panel"; panel.parent = -1;
    panel.ax0 = 0.03f; panel.ay0 = 0.06f; panel.ax1 = 0.42f; panel.ay1 = 0.70f;
    int idPanel = GUI_Define(&panel);

    GUIDef lista = {0};
    lista.nombre = "lista"; lista.parent = -1;
    lista.ax0 = 0.55f; lista.ay0 = 0.10f; lista.ax1 = 0.93f; lista.ay1 = 0.62f;
    int idLista = GUI_Define(&lista);

    /* tween elástico ping-pong para el banner */
    int tw = GUI_Tween(0.0f, 1.0f, 1.2f, GUI_EASE_ELASTIC_LITE);

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        float t = (float)frame / 60.0f;
        float fase = t / 1.2f;
        float ciclo = fase - 2.0f * (float)((int)(fase / 2.0f));
        if (GUI_TweenDone(tw) && ciclo < 1.0f) {
            GUI_TweenKill(tw);
            tw = GUI_Tween(0.0f, 1.0f, 1.2f, GUI_EASE_ELASTIC_LITE);
        }

        /* puntero simulado: quieto sobre "Jugar" (hover estable) */
        GUI_Resolve(800.0f, 480.0f);
        GUIRect rJugar = GUI_Rect(idJugar);
        GUI_Pointer(rJugar.x + rJugar.w * 0.5f, rJugar.y + rJugar.h * 0.5f,
                    false);
        GUI_Tick(1.0f / 60.0f);

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        /* banner con tween elástico (x = valor 0..1 -> 40..640) */
        float v = GUI_TweenValue(tw);
        GUIRect banner = {40.0f + 600.0f * v, 44.0f, 160.0f, 26.0f};
        DrawRectangleRec((Rectangle){banner.x, banner.y, banner.w, banner.h},
                         (Color){235, 190, 90, 255});
        DrawText("ELASTIC", (int)banner.x + 44, (int)banner.y + 8, 10,
                 (Color){30, 24, 12, 255});

        /* panel 9-slice + texto partido */
        GUIRect rp = GUI_Rect(idPanel);
        GUIRect s9[9];
        GUI_NineSlice(rp, 10.0f, s9);
        for (int i = 0; i < 9; i++) {
            Color c = (Color){60, 64, 78, 255};
            if (i == 4) c = (Color){44, 48, 60, 255};
            else if (i % 2 == 0) c = (Color){72, 76, 92, 255};
            DrawRectangleRec((Rectangle){s9[i].x, s9[i].y, s9[i].w, s9[i].h},
                             c);
        }
        draw_wrapped("El motor de UI mide y parte el texto por palabras: "
                     "una palabra que no cabe desborda ENTERA, sin cortarse "
                     "a medias.", rp.x + 18.0f, rp.y + 20.0f,
                     rp.w - 36.0f, (Color){220, 224, 232, 255});

        /* lista con clip: el ítem 6 queda cortado por el borde */
        GUIRect rl = GUI_Rect(idLista);
        GUI_PushClip(rl);
        for (int i = 0; i < 8; i++) {
            GUIRect item = {rl.x, rl.y + i * 26.0f, rl.w, 24.0f};
            DrawRectangleRec((Rectangle){item.x, item.y, item.w, item.h},
                             (Color){34, 38, 48, 255});
            DrawText(TextFormat("item %d", i), (int)item.x + 8,
                     (int)item.y + 7, 10, (Color){160, 170, 190, 255});
        }
        GUI_PopClip();
        DrawRectangleLinesEx((Rectangle){rl.x, rl.y, rl.w, rl.h}, 1.0f,
                             (Color){90, 96, 112, 255});

        /* HUD + botones con estado real del módulo */
        GUIRect rh = GUI_Rect(idHud);
        DrawRectangleRec((Rectangle){rh.x, rh.y, rh.w, rh.h},
                         (Color){40, 44, 56, 255});
        const char* nombres[3] = {"btn_jugar", "btn_opciones", "btn_salir"};
        const char* etiquetas[3] = {"Jugar", "Opciones", "Salir"};
        int ids[3] = {idJugar, idOpc, idSalir};
        for (int i = 0; i < 3; i++) {
            GUIRect rb = GUI_Rect(ids[i]);
            Color c = GUI_Hover(nombres[i])
                          ? (Color){200, 120, 40, 255}
                          : (Color){90, 96, 112, 255};
            DrawRectangleRec((Rectangle){rb.x, rb.y, rb.w, rb.h}, c);
            DrawText(etiquetas[i],
                     (int)(rb.x + rb.w * 0.5f -
                           MeasureText(etiquetas[i], 10) * 0.5f),
                     (int)(rb.y + rb.h * 0.5f - 5.0f), 10,
                     (Color){240, 240, 244, 255});
        }
        DrawText("GUI_Hover(btn_jugar) = 1 (puntero simulado)", 12, 452, 10,
                 (Color){120, 200, 140, 255});
        DrawText(TextFormat("gui %s  frame %d", GUI_VERSION, frame), 12, 466,
                 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GUI_Shutdown();
    CloseWindow();
    printf("captura: %s\n", shotPath);
    return 0;
}
