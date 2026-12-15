/* gui — oráculo del módulo 4. Sin ventana, sin dependencias.
 *
 * Cubre: jerarquía con anclas+offset (resolución padres→hijos en una
 * pasada, viewport para raíces), visibilidad en cadena, hit-testing puro
 * con entrada inyectable (hover/down/clicked, z-order por declaración,
 * invisible no recibe), 9-slice con rects correctos, atlas, texto con
 * métricas inyectables (medir, partir por palabras, '\n', palabra más
 * larga que el ancho desborda honesta), easing (curvas conocidas en
 * puntos concretos), tweens (avanzan en Tick, done, kill, presupuesto),
 * transición de planos, pila de clips con intersección, canvas 3D
 * (proyectar y des-proyectar), localización (fallback y faltantes
 * contados) y costes (Resolve 256 widgets ≤ 0.05 ms, WrapText ≤ 0.02 ms).
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gui.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static GUIRect rect(float x, float y, float w, float h) {
    GUIRect r = {x, y, w, h};
    return r;
}

/* ---------------- jerarquía y layout ------------------------------------ */

static void test_layout(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    /* menú raíz a media pantalla + botón anclado a su centro */
    GUIDef menu = {"menu", -1, 0.25f, 0.25f, 0.75f, 0.75f, 0, 0, 0, 0, 0.5f,
                   0.5f};
    GUIDef titulo = {"titulo", 0, 0.0f, 0.0f, 1.0f, 0.0f, 0, 0, 0, 24, 0.5f,
                     0.5f};
    GUIDef btn = {"jugar", 0, 0.5f, 0.5f, 0.5f, 0.5f, -50, 10, 50, 34, 0.5f,
                  0.5f};
    CHECK(GUI_Define(&menu) == 0);
    CHECK(GUI_Define(&titulo) == 1);
    CHECK(GUI_Define(&btn) == 2);

    GUI_Resolve(800, 600);
    GUIRect rm = GUI_Rect(0);
    CHECK(nearf(rm.x, 200, 1e-4f) && nearf(rm.y, 150, 1e-4f) &&
          nearf(rm.w, 400, 1e-4f) && nearf(rm.h, 300, 1e-4f));
    GUIRect rt = GUI_Rect(1); /* tira superior del menú */
    CHECK(nearf(rt.x, 200, 1e-4f) && nearf(rt.y, 150, 1e-4f) &&
          nearf(rt.h, 24, 1e-4f) && nearf(rt.w, 400, 1e-4f));
    GUIRect rb = GUI_Rect(2); /* centrado con offset: 400x300 del menú */
    CHECK(nearf(rb.x, 350, 1e-4f) && nearf(rb.y, 310, 1e-4f) &&
          nearf(rb.w, 100, 1e-4f) && nearf(rb.h, 24, 1e-4f));

    /* el layout es relativo: otra resolución, mismas fracciones */
    GUI_Resolve(1920, 1080);
    rm = GUI_Rect(0);
    CHECK(nearf(rm.w, 960, 1e-3f) && nearf(rm.h, 540, 1e-3f));

    /* visibilidad: padre oculto oculta la cadena entera */
    CHECK(GUI_SetVisible(0, false) == GUI_OK);
    CHECK(GUI_Visible(1) == true && GUI_Visible(0) == false);
    CHECK(GUI_SetVisible(99, true) == GUI_ERR_ARG);

    /* errores de schema */
    GUIDef duplicado = menu;
    CHECK(GUI_Define(&duplicado) == -1 && GUI_GetError() == GUI_ERR_ARG);
    GUIDef huerfano = {"x", 99, 0, 0, 1, 1, 0, 0, 0, 0, 0.5f, 0.5f};
    CHECK(GUI_Define(&huerfano) == -1);
    GUIDef sinNombre = {"", -1, 0, 0, 1, 1, 0, 0, 0, 0, 0.5f, 0.5f};
    CHECK(GUI_Define(&sinNombre) == -1);
    CHECK(GUI_DefineAll(NULL, 0) == -1);

    CHECK(GUI_GetStats()->resolves >= 2);
    CHECK(GUI_Count() == 3);
    CHECK(strcmp(GUI_Name(2), "jugar") == 0);
    CHECK(GUI_Parent(2) == 0 && GUI_Parent(0) == -1);

    CHECK(GUI_Rect(99).w == 0); /* id malo: rect vacío, no crash */

    GUI_Shutdown();
}

static void test_input(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);
    GUIDef a = {"btn_a", -1, 0, 0, 0, 0, 0, 0, 100, 40, 0.5f, 0.5f};
    GUIDef b = {"btn_b", -1, 0, 0, 0, 0, 50, 0, 150, 40, 0.5f, 0.5f};
    CHECK(GUI_Define(&a) == 0);
    CHECK(GUI_Define(&b) == 1);
    GUI_Resolve(800, 600);
    /* b (50..150) solapa a (0..100) en 50..100: b gana por declaración */

    GUI_Pointer(60, 20, false);
    GUI_Tick(0.016f);
    CHECK(GUI_Hover("btn_b") == true && GUI_Hover("btn_a") == false);
    CHECK(GUI_Clicked("btn_b") == false);

    GUI_Pointer(60, 20, true);
    GUI_Tick(0.016f);
    CHECK(GUI_Down("btn_b") == true);
    CHECK(GUI_Clicked("btn_b") == true); /* press de este frame */
    CHECK(GUI_Clicked("btn_a") == false);

    /* mantener: no re-clickea */
    GUI_Tick(0.016f);
    CHECK(GUI_Down("btn_b") == true && GUI_Clicked("btn_b") == false);

    /* soltar fuera: nada */
    GUI_Pointer(500, 500, false);
    GUI_Tick(0.016f);
    CHECK(GUI_Down("btn_b") == false && GUI_Hover("btn_b") == false);

    /* invisible no recibe input */
    GUI_SetVisible(1, false);
    GUI_Pointer(60, 20, true);
    GUI_Tick(0.016f);
    CHECK(GUI_Clicked("btn_b") == false);

    /* nombres inexistentes */
    CHECK(GUI_Hover("fantasma") == false && GUI_Clicked("fantasma") == false);

    GUI_Shutdown();
}

static void test_nine_slice_atlas(void) {
    GUI_Init(NULL);
    GUIRect out[9];
    CHECK(GUI_NineSlice(rect(10, 10, 100, 50), 8, out) == 9);
    /* esquinas exactas */
    CHECK(nearf(out[0].x, 10, 1e-5f) && nearf(out[0].w, 8, 1e-5f));
    CHECK(nearf(out[8].x, 102, 1e-5f) && nearf(out[8].y, 52, 1e-5f));
    /* centro estira, bordes no */
    CHECK(nearf(out[4].x, 18, 1e-5f) && nearf(out[4].w, 84, 1e-5f));
    CHECK(nearf(out[1].w, 84, 1e-5f) && nearf(out[1].h, 8, 1e-5f));
    /* border inválido */
    CHECK(GUI_NineSlice(rect(0, 0, 10, 10), 6, out) == 0);
    CHECK(GUI_NineSlice(rect(0, 0, 10, 10), 0, NULL) == 0);

    /* atlas 4x2: índice 5 = col 1, fila 2 */
    GUIRect uv = GUI_AtlasRect(4, 2, 5);
    CHECK(nearf(uv.x, 0.25f, 1e-6f) && nearf(uv.y, 0.5f, 1e-6f) &&
          nearf(uv.w, 0.25f, 1e-6f) && nearf(uv.h, 0.5f, 1e-6f));
    CHECK(GUI_AtlasRect(4, 2, 99).w == 0); /* fuera de rango */
    GUI_Shutdown();
}

static void test_texto(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    /* tabla de la era: anchos por glifo, inyectada a mano */
    static float anchos[96]; /* ASCII 32..127 */
    for (int i = 0; i < 96; i++) anchos[i] = 6.0f;
    anchos['i' - 32] = 2.0f;
    anchos['l' - 32] = 2.0f;
    anchos['M' - 32] = 9.0f;
    GUIFont f = {12.0f, 9.0f, 32, 96, anchos, 6.0f};
    GUI_SetFont(&f);

    float h = 0;
    CHECK(nearf(GUI_MeasureText("iii", &h), 6.0f, 1e-5f));
    CHECK(nearf(h, 12.0f, 1e-5f));
    CHECK(nearf(GUI_MeasureText("MMM", NULL), 27.0f, 1e-5f));

    /* partir por palabras: ancho máximo 30 px */
    const char* txt = "hola mundo cruel";
    GUILine lines[8];
    int n = GUI_WrapText(txt, 30.0f, lines, 8);
    /* "hola " = 30 no cabe con 'mundo'... cada palabra 24-30 px */
    CHECK(n >= 2);
    CHECK(n == 3); /* hola(24) mundo(30) cruel(30): de una en una */
    CHECK(lines[0].len == 4 && strncmp(lines[0].start, "hola", 4) == 0);
    CHECK(nearf(lines[0].width, 20.0f, 1e-5f)); /* hola: l=2 en la tabla */
    CHECK(lines[2].len == 5);

    /* '\n' respeta líneas vacías */
    n = GUI_WrapText("a\n\nb", 100.0f, lines, 8);
    CHECK(n == 3 && lines[1].len == 0);

    /* palabra más larga que maxW: desborda honesta, entera (sin cortar) */
    n = GUI_WrapText("MMMMMMMMMM", 10.0f, lines, 8);
    CHECK(n == 1 && lines[0].len == 10 && nearf(lines[0].width, 90, 1e-4f));

    /* solo contar (maxW=1: cada palabra ocupa su línea) */
    CHECK(GUI_WrapText("uno dos tres", 1.0f, NULL, 0) == 3);

    /* sin fuente: monospace por defecto */
    GUI_SetFont(NULL);
    CHECK(nearf(GUI_MeasureText("abcd", NULL), 24.0f, 1e-5f));
    CHECK(GUI_WrapText(NULL, 10, NULL, 0) == -1);

    GUI_Shutdown();
}

static void test_easing_tweens(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    /* curvas conocidas en puntos concretos */
    CHECK(nearf(GUI_Ease(GUI_EASE_LINEAR, 0.5f), 0.5f, 1e-5f));
    CHECK(nearf(GUI_Ease(GUI_EASE_QUAD_IN, 0.5f), 0.25f, 1e-5f));
    CHECK(nearf(GUI_Ease(GUI_EASE_QUAD_OUT, 0.5f), 0.75f, 1e-5f));
    CHECK(nearf(GUI_Ease(GUI_EASE_CUBIC_OUT, 1.0f), 1.0f, 1e-5f));
    CHECK(nearf(GUI_Ease(GUI_EASE_EXPO_OUT, 1.0f), 1.0f, 1e-5f));
    CHECK(GUI_Ease(GUI_EASE_ELASTIC_LITE, 0.75f) > 0.9f); /* rebota pasado */
    CHECK(nearf(GUI_Ease(GUI_EASE_LINEAR, -1), 0, 1e-5f));
    CHECK(nearf(GUI_Ease(GUI_EASE_LINEAR, 2), 1, 1e-5f));

    /* tween: avanza en Tick, no en consulta */
    int tw = GUI_Tween(0, 100, 1.0f, GUI_EASE_LINEAR);
    CHECK(tw == 0);
    CHECK(nearf(GUI_TweenValue(tw), 0.0f, 1e-5f));
    GUI_Tick(0.5f);
    CHECK(nearf(GUI_TweenValue(tw), 50.0f, 1e-4f));
    CHECK(!GUI_TweenDone(tw));
    GUI_Tick(0.5f);
    CHECK(nearf(GUI_TweenValue(tw), 100.0f, 1e-4f));
    CHECK(GUI_TweenDone(tw));
    GUI_Tick(0.5f);
    CHECK(nearf(GUI_TweenValue(tw), 100.0f, 1e-4f)); /* queda en 'to' */

    /* kill */
    int tk = GUI_Tween(0, 10, 1.0f, GUI_EASE_LINEAR);
    GUI_Tick(0.1f);
    CHECK(GUI_TweenKill(tk) == GUI_OK && GUI_TweenDone(tk));
    CHECK(GUI_TweenKill(99) == GUI_ERR_NOT_FOUND);

    /* argumento inválido */
    CHECK(GUI_Tween(0, 1, -1, GUI_EASE_LINEAR) == -1);
    CHECK(GUI_Tween(0, 1, 1, (GUIEase)42) == -1);

    /* presupuesto */
    GUIConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxTweens = 2;
    CHECK(GUI_Init(&cfg) == GUI_OK);
    CHECK(GUI_Tween(0, 1, 1, GUI_EASE_LINEAR) == 0);
    CHECK(GUI_Tween(0, 1, 1, GUI_EASE_LINEAR) == 1);
    CHECK(GUI_Tween(0, 1, 1, GUI_EASE_LINEAR) == -1 &&
          GUI_GetError() == GUI_ERR_FULL);

    GUI_Shutdown();
}

static void test_planos_clips_canvas(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    /* planos PS2: en t=0 las capas están fuera; en t=1 en su sitio */
    float ox, sc;
    GUI_PlaneTransform(1, 0.0f, &ox, &sc);
    CHECK(nearf(ox, 400.0f, 1e-4f));
    GUI_PlaneTransform(1, 1.0f, &ox, &sc);
    CHECK(nearf(ox, 0.0f, 1e-4f) && nearf(sc, 1.0f, 1e-5f));
    GUI_PlaneTransform(0, 0.5f, &ox, &sc);
    CHECK(nearf(ox, 0.0f, 1e-4f)); /* la capa delante no se mueve */

    /* clips: pila con intersección */
    CHECK(GUI_PushClip(rect(0, 0, 100, 100)) == GUI_OK);
    CHECK(GUI_PushClip(rect(50, 50, 100, 100)) == GUI_OK);
    GUIRect c = GUI_ClipRect();
    CHECK(nearf(c.x, 50, 1e-5f) && nearf(c.w, 50, 1e-5f));
    CHECK(GUI_PopClip() == GUI_OK && GUI_PopClip() == GUI_OK);
    CHECK(GUI_PopClip() == GUI_ERR_ARG);
    c = GUI_ClipRect(); /* sin clip: enorme */
    CHECK(c.w > 1e8f);

    /* canvas 3D: proyectar y volver */
    GUICanvas3D cv;
    cv.origin = (GUIVec3){1, 2, 0};
    cv.right = (GUIVec3){2, 0, 0};
    cv.up = (GUIVec3){0, 2, 0};
    cv.w = 100;
    cv.h = 50;
    GUIVec3 p = GUI_Canvas3DProject(&cv, 50, 25);
    CHECK(nearf(p.x, 2.0f, 1e-5f) && nearf(p.y, 3.0f, 1e-5f));
    float px, py;
    CHECK(GUI_Canvas3DUnproject(&cv, p, &px, &py) == true);
    CHECK(nearf(px, 50, 1e-4f) && nearf(py, 25, 1e-4f));
    GUIVec3 fuera = {99, 99, 99};
    CHECK(GUI_Canvas3DUnproject(&cv, fuera, &px, &py) == false);
    CHECK(GUI_Canvas3DProject(NULL, 1, 1).x == 0);

    GUI_Shutdown();
}

static void test_localizacion(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    CHECK(GUI_LocAdd("es", "menu.jugar", "Jugar") == GUI_OK);
    CHECK(GUI_LocAdd("en", "menu.jugar", "Play") == GUI_OK);
    CHECK(GUI_LocAdd("es", "menu.salir", "Salir") == GUI_OK);
    CHECK(GUI_LocAdd("es", "menu.jugar", "otro") == GUI_ERR_ARG);
    CHECK(GUI_LocAdd("", "x", "y") == GUI_ERR_ARG);

    CHECK(GUI_LocSet("es") == GUI_OK);
    CHECK(strcmp(GUI_Loc("menu.jugar"), "Jugar") == 0);
    CHECK(GUI_LocSet("en") == GUI_OK);
    CHECK(strcmp(GUI_Loc("menu.jugar"), "Play") == 0);

    /* clave ausente en 'en': fallback al defecto ('' o cualquiera) */
    CHECK(strcmp(GUI_Loc("menu.salir"), "Salir") == 0);
    /* clave que no existe en ningún lado: la clave misma, contada */
    uint32_t antes = GUI_LocMissing();
    CHECK(strcmp(GUI_Loc("clave.fantasma"), "clave.fantasma") == 0);
    CHECK(GUI_LocMissing() == antes + 1);

    CHECK(GUI_GetStats()->entries == 3);

    GUI_Shutdown();
}

static void test_coste(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);

    char nombre[32];
    GUIDef d;
    d.nombre = nombre;
    d.parent = -1;
    d.ax0 = 0;
    d.ay0 = 0;
    d.ax1 = 0.1f;
    d.ay1 = 0.1f;
    d.ox0 = 1;
    d.oy0 = 1;
    d.ox1 = 10;
    d.oy1 = 10;
    d.pivotX = d.pivotY = 0.5f;
    for (int i = 0; i < 256; i++) {
        snprintf(nombre, sizeof nombre, "w%03d", i);
        CHECK(GUI_Define(&d) == i);
    }
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GUI_Resolve(1280, 720);
    double msRes = (now_ms() - t0) / REPS;

    static float anchos[96];
    for (int i = 0; i < 96; i++) anchos[i] = 6.0f;
    GUIFont f = {12.0f, 9.0f, 32, 96, anchos, 6.0f};
    GUI_SetFont(&f);
    static char texto[513];
    for (int i = 0; i < 512; i++) texto[i] = 'a' + (i % 26);
    texto[512] = '\0';
    static GUILine lines[64];
    t0 = now_ms();
    for (int i = 0; i < REPS; i++) GUI_WrapText(texto, 200.0f, lines, 64);
    double msWrap = (now_ms() - t0) / REPS;

    printf("coste: Resolve 256 widgets = %.4f ms (<= 0.05), WrapText 512 "
           "chars = %.4f ms (<= 0.02)\n",
           msRes, msWrap);
    CHECK(msRes <= 0.05);
    CHECK(msWrap <= 0.02);

    GUI_Shutdown();
}

static void test_reinit_limpio(void) {
    CHECK(GUI_Init(NULL) == GUI_OK);
    GUIDef d = {"x", -1, 0, 0, 1, 1, 0, 0, 0, 0, 0.5f, 0.5f};
    CHECK(GUI_Define(&d) == 0);
    CHECK(GUI_LocAdd("es", "k", "v") == GUI_OK);
    GUI_Init(NULL); /* re-init: presupuestos nuevos, sin estado viejo */
    CHECK(GUI_Count() == 0 && GUI_Id("x") == -1);
    CHECK(strcmp(GUI_Loc("k"), "k") == 0); /* sin tabla: clave misma */
    CHECK(GUI_LocMissing() == 1);
    GUI_Shutdown();
    CHECK(GUI_Define(&d) == -1);
}

int main(void) {
    test_layout();
    test_input();
    test_nine_slice_atlas();
    test_texto();
    test_easing_tweens();
    test_planos_clips_canvas();
    test_localizacion();
    test_coste();
    test_reinit_limpio();

    printf("\ngui oráculo: %d pasan, %d fallan\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
