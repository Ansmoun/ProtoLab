/* gevent — verificación de gestos sobre ginput (módulo 12) por API pública.
 *
 * NO forma parte del oráculo headless (que es puro por diseño, ver
 * Makefile): esta es la verificación de la receta de docs/API.md con la
 * dependencia declarada. El gesto vive ENCIMA de los bordes: ginput
 * detecta el pulso, el juego emite al bus, el trigger declarativo cuenta
 * ocurrencias en ventana. gevent no sabe qué es un mando.
 *
 * Uso: make gesto
 */
#define _POSIX_C_SOURCE 199309L

#include <stdbool.h>
#include <stdio.h>

#include "gevent.h"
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

static int g_dobles;

static void cb_doble(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_dobles++;
}

/* Un frame de juego: borde de ginput -> emisión al bus -> Tick fijo. */
static void frame(int fuente, bool down, float ms) {
    GI_SetButton(fuente, 0, down);
    GI_Update();
    if (GI_Pressed("golpe")) GEV_Emit("golpe", NULL, 0);
    GEV_Tick(ms);
}

int main(void) {
    printf("gestos sobre ginput (integración, API pública):\n");

    /* DOBLE-TAP: trigger veces=2 ventana=400 sobre el borde del botón */
    GEV_Init(NULL);
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 8, 0);
    CHECK(tec >= 0);
    CHECK(GI_AddAction("golpe") >= 0);
    CHECK(GI_Bind(GI_FindAction("golpe"), tec, 0, false) == GIN_OK);
    GEVTriggerDef dt = {0};
    dt.entrada = "golpe";
    dt.salida = "doble_golpe";
    dt.veces = 2;
    dt.ventanaMs = 400;
    int id_dt = GEV_Trigger(&dt);
    CHECK(id_dt >= 0);
    CHECK(GEV_On("doble_golpe", cb_doble, NULL, 0) >= 0);

    frame(tec, true, 16.6f);
    frame(tec, false, 16.6f);
    frame(tec, true, 16.6f);  /* segundo tap dentro de la ventana */
    frame(tec, false, 16.6f); /* el disparo ocurre en este tick */
    GEV_Tick(0.0f);           /* la salida se despacha en el tick siguiente */
    CHECK(g_dobles == 1);

    /* ventana vencida: dos taps separados por pausa larga NO disparan */
    CHECK(GEV_TriggerOff(id_dt) == GEV_OK);
    id_dt = GEV_Trigger(&dt);
    CHECK(id_dt >= 0);
    g_dobles = 0;
    frame(tec, true, 16.6f);
    frame(tec, false, 450.0f); /* la ventana expira entre taps */
    frame(tec, true, 16.6f);
    frame(tec, false, 16.6f);
    GEV_Tick(0.0f);
    CHECK(g_dobles == 0);

    /* HOLD: no es conteo — mantener 10 frames emite UN solo borde
     * (trigger fresco: el tap anterior dejó 1 ocurrencia en ventana) */
    CHECK(GEV_TriggerOff(id_dt) == GEV_OK);
    id_dt = GEV_Trigger(&dt);
    CHECK(id_dt >= 0);
    g_dobles = 0;
    for (int i = 0; i < 10; i++) frame(tec, true, 16.6f);
    GI_SetButton(tec, 0, false);
    GI_Update();
    GEV_Tick(0.0f);
    CHECK(g_dobles == 0); /* un hold nunca es doble-tap */

    GI_Shutdown();
    GEV_Shutdown();

    printf("gestos integración: %d/%d checks ok\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
