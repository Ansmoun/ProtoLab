/* ginput — oráculo del módulo 12. Sin ventana, sin dependencias.
 *
 * El stub de fuentes ES el adaptador de tests: entrega señales crudas a la
 * misma API que usará el adaptador de raylib. Cubre: fuentes, bindings OR,
 * dead zone escalada, curvas, sensibilidad/inversión, bordes, umbral,
 * presupuestos, re-bind en caliente, serialización de perfiles y coste.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ginput.h"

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

static void test_sources_and_acciones(void) {
    GI_Init(NULL);
    CHECK(GI_AddSource("teclado", 256, 0) == 0);
    CHECK(GI_AddSource("gamepad1", 16, 4) == 1);
    CHECK(GI_FindSource("gamepad1") == 1);
    CHECK(GI_FindSource("mouse") == -1);
    CHECK(GI_AddSource("", 1, 0) == -1); /* nombre inválido: error explícito */
    CHECK(GI_AddAction("saltar") == 0);
    CHECK(GI_AddAction("mover_x") == 1);
    CHECK(GI_FindAction("saltar") == 0);
    CHECK(GI_AddAction("saltar") == -1); /* duplicada: error explícito */
    CHECK(GI_Bind(0, 0, 32, false) == GIN_OK);    /* espacio */
    CHECK(GI_Bind(0, 1, 0, false) == GIN_OK);     /* botón A del pad */
    CHECK(GI_Bind(0, 1, 99, false) == GIN_ERR_ARG); /* fuera de rango */
    CHECK(GI_Bind(99, 0, 0, false) == GIN_ERR_NOT_FOUND);
    CHECK(GI_GetStats()->bindings == 2);
    GI_Shutdown();
}

static void test_binario_and_bordes(void) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int s = GI_AddAction("saltar");
    GI_Bind(s, tec, 32, false);

    /* frame 1: sin pulsar */
    GI_Update();
    CHECK(!GI_Down("saltar"));
    CHECK(!GI_Pressed("saltar"));
    CHECK(!GI_Released("saltar"));
    /* frame 2: pulso */
    GI_SetButton(tec, 32, true);
    GI_Update();
    CHECK(GI_Down("saltar"));
    CHECK(GI_Pressed("saltar"));
    CHECK(!GI_Released("saltar"));
    /* frame 3: sigue pulsado (el borde NO se repite) */
    GI_Update();
    CHECK(GI_Down("saltar"));
    CHECK(!GI_Pressed("saltar"));
    /* frame 4: suelta */
    GI_SetButton(tec, 32, false);
    GI_Update();
    CHECK(!GI_Down("saltar"));
    CHECK(GI_Released("saltar"));

    /* OR de bindings: tecla O gamepad */
    int pad = GI_AddSource("gamepad1", 16, 4);
    GI_Bind(s, pad, 0, false);
    GI_SetButton(pad, 0, true);
    GI_Update();
    CHECK(GI_Down("saltar")); /* el pad dispara aunque la tecla esté arriba */
    GI_SetButton(pad, 0, false);
    GI_Update();
    CHECK(!GI_Down("saltar"));

    /* hot-path por id: mismo resultado, sin búsqueda */
    bool v;
    GI_DownId(s, &v);
    CHECK(!v);
    GI_Shutdown();
}

static void test_analogico_dead_zone(void) {
    GI_Init(NULL);
    int pad = GI_AddSource("gamepad1", 16, 4);
    int mx = GI_AddAction("mover_x");
    GI_Bind(mx, pad, 0, true); /* stick X */

    GI_SetDeadZone(pad, 0, 0.2f);
    GI_SetAxis(pad, 0, 0.1f); /* dentro de la zona muerta */
    GI_Update();
    CHECK(GI_Value("mover_x") == 0.0f);
    CHECK(GI_RawValue("mover_x") == 0.0f);

    GI_SetAxis(pad, 0, 0.6f); /* fuera: ESCALADA (0.6-0.2)/0.8 = 0.5 */
    GI_Update();
    CHECK(GI_Value("mover_x") > 0.49f && GI_Value("mover_x") < 0.51f);

    GI_SetAxis(pad, 0, -0.6f);
    GI_Update();
    /* sin invertir, el negativo se satura a 0 en la acción (no hay signo) */
    CHECK(GI_Value("mover_x") == 0.0f);
    GI_SetAxis(pad, 0, 0.0f);
    GI_Update();

    /* curva BINARIA: analógico a digital de la era */
    GI_SetCurve(mx, GI_CURVE_BINARY);
    GI_SetAxis(pad, 0, 0.4f);
    GI_Update();
    CHECK(GI_Value("mover_x") == 0.0f);
    GI_SetAxis(pad, 0, 0.6f);
    GI_Update();
    CHECK(GI_Value("mover_x") == 1.0f);
    GI_SetCurve(mx, GI_CURVE_LINEAR);

    /* EXPO: a la mitad del recorrido el valor se reduce a 0.25 */
    GI_SetCurve(mx, GI_CURVE_EXPO);
    GI_Update();
    CHECK(GI_Value("mover_x") > 0.24f && GI_Value("mover_x") < 0.26f);
    GI_SetCurve(mx, GI_CURVE_LINEAR);
    GI_SetAxis(pad, 0, 0.0f);

    /* inversión: eje de cámara */
    int camY = GI_AddAction("cam_y");
    GI_Bind(camY, pad, 1, true);
    GI_SetInvert(camY, true);
    GI_SetAxis(pad, 1, -0.8f);
    GI_Update();
    /* invert niega la señal cruda: -(-0.8) = 0.8 -> dead zone escalada
     * (0.8-0.12)/0.88 = 0.7727 (el signo del eje queda a gusto del jugador) */
    CHECK(GI_Value("cam_y") > 0.76f && GI_Value("cam_y") < 0.78f);

    /* sensibilidad */
    GI_SetSensitivity(camY, 2.0f);
    GI_SetInvert(camY, false);
    GI_SetAxis(pad, 1, 0.3f);
    GI_Update();
    /* (0.3-0.12)/0.88*2 = 0.409: la sensibilidad escala, no satura de golpe */
    CHECK(GI_Value("cam_y") > 0.40f && GI_Value("cam_y") < 0.42f);
    GI_Shutdown();
}

static void test_umbral(void) {
    GI_Init(NULL);
    int pad = GI_AddSource("gamepad1", 16, 2);
    int gatillo = GI_AddAction("acelerar");
    GI_Bind(gatillo, pad, 0, true);
    GI_SetThreshold(gatillo, 0.7f);
    GI_SetDeadZone(pad, 0, 0.0f);
    GI_SetAxis(pad, 0, 0.6f);
    GI_Update();
    CHECK(!GI_Down("acelerar")); /* 0.6 < 0.7 */
    CHECK(GI_Value("acelerar") > 0.59f && GI_Value("acelerar") < 0.61f);
    GI_SetAxis(pad, 0, 0.8f);
    GI_Update();
    CHECK(GI_Down("acelerar"));
    CHECK(GI_Pressed("acelerar")); /* cruzó el umbral este frame */
    GI_SetAxis(pad, 0, 0.65f);
    GI_Update();
    CHECK(GI_Released("acelerar")); /* cayó bajo el umbral */
    GI_SetThreshold(gatillo, 1.5f); /* fuera de rango: error explícito */
    GI_Shutdown();
}

static void test_remap_in_hot(void) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int s = GI_AddAction("saltar");
    GI_Bind(s, tec, 32, false);
    GI_SetButton(tec, 32, true);
    GI_Update();
    CHECK(GI_Down("saltar"));
    /* el jugador remapea EN VIVO: espacio -> K */
    GI_UnbindAll(s);
    CHECK(GI_Bind(s, tec, 75, false) == GIN_OK);
    GI_Update();
    CHECK(!GI_Down("saltar")); /* espacio ya no dispara */
    GI_SetButton(tec, 32, false);
    GI_SetButton(tec, 75, true);
    GI_Update();
    CHECK(GI_Down("saltar")); /* K sí */
    GI_Shutdown();
}

static void test_presupuestos(void) {
    GIConfig cfg = {0};
    cfg.maxActions = 2;
    cfg.maxBindings = 2;
    cfg.maxSources = 1;
    GI_Init(&cfg);
    CHECK(GI_AddAction("a") == 0);
    CHECK(GI_AddAction("b") == 1);
    CHECK(GI_AddAction("c") == -1); /* pool agotado: error explícito */
    int f = GI_AddSource("pad", 8, 2);
    CHECK(GI_Bind(0, f, 0, false) == GIN_OK);
    CHECK(GI_Bind(0, f, 1, false) == GIN_OK);
    CHECK(GI_Bind(0, f, 2, false) == GIN_ERR_FULL);
    CHECK(GI_AddSource("otro", 1, 0) == -1);
    GI_UnbindAll(0);
    CHECK(GI_Bind(0, f, 2, false) == GIN_OK); /* liberado por UnbindAll */
    GI_Shutdown();
}

static void test_perfiles_serializables(void) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int pad = GI_AddSource("gamepad1", 16, 4);
    GI_AddAction("saltar");
    GI_AddAction("disparar");
    GI_Bind(GI_FindAction("saltar"), tec, 32, false);
    GI_Bind(GI_FindAction("saltar"), pad, 0, false);
    GI_Bind(GI_FindAction("disparar"), tec, 74, false);

    static uint8_t buf[4096];
    uint32_t n = GI_SerializeBindings(buf, sizeof buf);
    CHECK(n > 0);
    CHECK(GI_SerializeBindings(buf, 4) == 0); /* no cabe: 0, honesto */

    /* nueva sesión vacía: los bindings renacen del bloque */
    GI_Shutdown();
    GI_Init(NULL);
    CHECK(GI_GetStats()->bindings == 0);
    CHECK(GI_AddSource("teclado", 256, 0) == 0);
    GI_AddAction("saltar");
    GI_AddAction("disparar");
    CHECK(GI_LoadBindings(buf, n) == GIN_OK);
    /* 3 serializados - 1 (gamepad1 no existe en esta sesión) = 2 */
    CHECK(GI_GetStats()->bindings == 2);
    GI_SetButton(0, 32, true);
    GI_Update();
    CHECK(GI_Down("saltar"));

    /* acción ausente en la sesión nueva: se salta, no aborta */
    GI_Shutdown();
    GI_Init(NULL);
    GI_AddSource("teclado", 256, 0);
    GI_AddAction("saltar"); /* "disparar" no existe aquí */
    CHECK(GI_LoadBindings(buf, n) == GIN_OK);
    CHECK(GI_GetStats()->bindings == 1);
    /* buffer corrupto: error explícito */
    CHECK(GI_LoadBindings(buf, 2) == GIN_ERR_DATA);
    GI_Shutdown();
}

static void test_coste(void) {
    /* contrato (docs/ENGINE.md §4): 16 acciones + 32 bindings <= 0.01 ms */
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 2);
    for (int i = 0; i < 16; i++) {
        char n[32];
        snprintf(n, sizeof n, "accion_%d", i);
        int a = GI_AddAction(n);
        CHECK(a >= 0);
        GI_Bind(a, tec, (uint32_t)i, false);
        GI_Bind(a, tec, 128 + (uint32_t)i, true);
    }
    GI_SetAxis(tec, 0, 0.5f);
    GI_SetAxis(tec, 1, -0.5f);
    double t0 = now_ms();
    for (int i = 0; i < 10000; i++) GI_Update();
    double t1 = now_ms();
    double average = (t1 - t0) / 10000.0 * (16.0 + 32.0) / 48.0;
    printf("      Update medio (16 acciones + 32 bindings): %.6f ms "
           "(restriccion <= 0.01)\n",
           (t1 - t0) / 10000.0);
    CHECK((t1 - t0) / 10000.0 < 0.01);
    (void)average;
    GI_Shutdown();
}

int main(void) {
    test_sources_and_acciones();
    test_binario_and_bordes();
    test_analogico_dead_zone();
    test_umbral();
    test_remap_in_hot();
    test_presupuestos();
    test_perfiles_serializables();
    test_coste();
    printf("ginput oráculo: %d/%d checks ok\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
