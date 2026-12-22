/* gui — demo del módulo 4 (sin ventana: una UI es matemática y estado;
 * la demo demuestra el ciclo completo que un juego necesita, con el dedo
 * simulado).
 *
 * Fases:
 *   1. jerarquía: menú + título + botones anclados, layout relativo a dos
 *      resoluciones distintas
 *   2. input inyectado: el dedo recorre y pulsa "Jugar" (hover/down/click)
 *   3. 9-slice: un panel escalado con esquinas intactas + atlas para el icono
 *   4. fuentes: tabla de métricas de la era, texto medido y partido por
 *      palabras en la descripción del botón
 *   5. easing: el panel entra con ELASTIC_LITE y el botón late con EXPO_OUT
 *   6. planos: transición PS2 entre el menú y la pantalla de opciones
 *   7. localización: ES/EN en caliente + canvas 3D (UI sobre un cubo)
 *
 * make demo && build/demo_gui
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gui.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static GUIRect rect(float x, float y, float w, float h) {
    GUIRect r = {x, y, w, h};
    return r;
}

/* tabla de métricas de la era: anchos por glifo, a mano */
static float g_widths[96];
static GUIFont g_font;

static void source_era(void) {
    for (int i = 0; i < 96; i++) g_widths[i] = 6.0f;
    g_widths['i' - 32] = 2.0f;
    g_widths['l' - 32] = 2.0f;
    g_widths['M' - 32] = 9.0f;
    g_font.lineHeight = 12.0f;
    g_font.baseline = 9.0f;
    g_font.first = 32;
    g_font.count = 96;
    g_font.widths = g_widths;
    g_font.defaultWidth = 6.0f;
    GUI_SetFont(&g_font);
}

int main(void) {
    printf("== gui %s — demo ==\n\n", GUI_VERSION);

    /* ---- fase 1: jerarquía y layout ----------------------------------- */
    GUI_Init(NULL);
    source_era();
    GUIDef defs[] = {
        {"menu", -1, 0.25f, 0.2f, 0.75f, 0.8f, 0, 0, 0, 0, 0.5f, 0.5f},
        {"titulo", 0, 0, 0, 1, 0, 0, 0, 0, 24, 0.5f, 0.5f},
        {"btn_jugar", 0, 0.5f, 0.3f, 0.5f, 0.3f, -60, 0, 60, 28, 0.5f, 0.5f},
        {"btn_salir", 0, 0.5f, 0.3f, 0.5f, 0.3f, -60, 40, 60, 68, 0.5f, 0.5f},
    };
    bool f1 = GUI_DefineAll(defs, 4) == 0 && GUI_Count() == 4;
    GUI_Resolve(1280, 720);
    GUIRect rj = GUI_Rect(GUI_Id("btn_jugar"));
    f1 = f1 && nearf(rj.x, 580, 1e-3f) && nearf(rj.w, 120, 1e-3f);
    GUI_Resolve(640, 360); /* otra resolución, mismas fracciones */
    rj = GUI_Rect(GUI_Id("btn_jugar"));
    f1 = f1 && nearf(rj.x, 260, 1e-3f) && nearf(rj.w, 120, 1e-3f);
    GUI_Resolve(1280, 720);
    phase("1. jerarquia: layout relativo al padre, dos resoluciones", f1);

    /* ---- fase 2: input inyectado --------------------------------------- */
    /* btn_jugar: y 273.6..301.6 a 1280x720; btn_salir: y 313.6..341.6 */
    GUI_Pointer(600, 290, false);
    GUI_Tick(0.016f);
    GUI_Pointer(600, 290, true); /* el dedo pulsa sobre "Jugar" */
    GUI_Tick(0.016f);
    bool pulso = GUI_Clicked("btn_jugar") && !GUI_Clicked("btn_salir");
    GUI_Pointer(600, 290, false);
    GUI_Tick(0.016f);
    GUI_Pointer(100, 100, true); /* lejos de los botones */
    GUI_Tick(0.016f);
    bool f2 = pulso && !GUI_Clicked("btn_jugar") && !GUI_Hover("btn_jugar");
    phase("2. input inyectado: hover/down/click puros, sin ventana", f2);

    /* ---- fase 3: 9-slice + atlas --------------------------------------- */
    GUIRect ns[9];
    int n9 = GUI_NineSlice(rect(0, 0, 200, 80), 12, ns);
    GUIRect uv = GUI_AtlasRect(4, 2, 5); /* icono del botón */
    bool f3 = n9 == 9 && nearf(ns[4].w, 176, 1e-4f) /* centro estira */ &&
              nearf(ns[0].w, 12, 1e-4f) /* esquina no */ &&
              nearf(uv.x, 0.25f, 1e-5f) && nearf(uv.y, 0.5f, 1e-5f);
    phase("3. 9-slice + atlas: esquinas fijas, centro estirado, UV de rejilla",
         f3);

    /* ---- fase 4: texto con métricas de la era -------------------------- */
    const char* desc = "Comienza una nueva partida en ProtoLab";
    GUILine lines[8];
    int nl = GUI_WrapText(desc, 100.0f, lines, 8);
    bool f4 = nl >= 3 && lines[0].len > 0 &&
              nearf(GUI_MeasureText("Play", NULL), 20.0f, 1e-5f);
    phase("4. fuentes: texto medido con tabla de anchos y partido por palabras",
         f4);

    /* ---- fase 5: easing ------------------------------------------------- */
    int tPanel = GUI_Tween(400, 0, 0.6f, GUI_EASE_ELASTIC_LITE);
    int tAlpha = GUI_Tween(0, 1, 0.3f, GUI_EASE_EXPO_OUT);
    float vAverage = -1;
    for (int i = 0; i < 60; i++) {
        GUI_Tick(1.0f / 60.0f);
        if (i == 15) vAverage = GUI_TweenValue(tPanel);
    }
    bool f5 = tPanel >= 0 && GUI_TweenDone(tPanel) &&
              nearf(GUI_TweenValue(tPanel), 0.0f, 1e-4f) &&
              vAverage < 80.0f /* el elastic ya pasó de largo y volvió */ &&
              GUI_TweenDone(tAlpha);
    phase("5. easing: ELASTIC_LITE entra con rebote, EXPO_OUT asienta", f5);

    /* ---- fase 6: transición de planos (PS2) ----------------------------- */
    float ox0a, sc0a, ox1a, sc1a, ox0b, sc0b;
    GUI_PlaneTransform(0, 0.0f, &ox0a, &sc0a);
    GUI_PlaneTransform(1, 0.0f, &ox1a, &sc1a);
    GUI_PlaneTransform(0, 1.0f, &ox0b, &sc0b);
    bool f6 = nearf(ox1a, 400, 1e-3f) && nearf(ox0a, 0, 1e-3f) &&
              nearf(ox0b, 0, 1e-3f) && nearf(sc0a, 1.0f, 1e-4f);
    phase("6. planos: capas deslizandose con perspectiva falsa, camino PS2",
         f6);

    /* ---- fase 7: localización + canvas 3D ------------------------------- */
    GUI_LocAdd("es", "menu.jugar", "Jugar");
    GUI_LocAdd("en", "menu.jugar", "Play");
    GUI_LocAdd("es", "menu.salir", "Salir");
    GUI_LocSet("es");
    bool is = strcmp(GUI_Loc("menu.jugar"), "Jugar") == 0;
    GUI_LocSet("en");
    bool in = strcmp(GUI_Loc("menu.jugar"), "Play") == 0;
    bool fb = strcmp(GUI_Loc("menu.salir"), "Salir") == 0; /* fallback */
    /* UI sobre un cubo: canvas en mundo, proyecta y vuelve */
    GUICanvas3D cv;
    cv.origin = (GUIVec3){0, 0, 1};
    cv.right = (GUIVec3){2, 0, 0};
    cv.up = (GUIVec3){0, 2, 0};
    cv.w = 100;
    cv.h = 100;
    GUIVec3 p = GUI_Canvas3DProject(&cv, 50, 50);
    float px, py;
    bool c3d = GUI_Canvas3DUnproject(&cv, p, &px, &py) &&
               nearf(px, 50, 1e-4f) && nearf(py, 50, 1e-4f);
    bool f7 = is && in && fb && c3d && GUI_LocMissing() == 0;
    phase("7. localizacion ES/EN en caliente + canvas 3D (UI sobre un cubo)",
         f7);

    GUI_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "" : "  <<< HAY FALLOS");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
