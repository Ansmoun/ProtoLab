/* ginput — verificación de persistencia de perfiles sobre gsave (módulo 13)
 * por API pública.
 *
 * NO forma parte del oráculo headless (que es puro por diseño, ver
 * Makefile): verifica la promesa "bindings como datos persistibles" con la
 * dependencia declarada. El perfil viaja como BLOQUE VERSIONADO de gsave:
 * atómico + CRC + espejo son trabajo de gsave, ginput no sabe qué es un
 * archivo. "Re-bind en caliente + re-Load" es toda la receta.
 *
 * Uso: make persist
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>

#include "ginput.h"
#include "gsave.h"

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

#define SAVE_PATH "/tmp/ginput_persist_oracle.bin"

int main(void) {
    printf("perfiles persistentes sobre gsave (integración, API pública):\n");

    /* SESIÓN 1: mando remapeado, perfil a bloque versionado */
    CHECK(GI_Init(NULL) == GIN_OK);
    int tec = GI_AddSource("teclado", 256, 0);
    int pad = GI_AddSource("gamepad1", 16, 2);
    CHECK(tec >= 0 && pad >= 0);
    CHECK(GI_AddAction("saltar") == 0);
    CHECK(GI_AddAction("mover_x") == 1);
    CHECK(GI_Bind(0, tec, 32, false) == GIN_OK);  /* espacio -> saltar */
    CHECK(GI_Bind(1, pad, 0, true) == GIN_OK);    /* stick X -> mover_x */

    static uint8_t profile[4096];
    uint32_t n = GI_SerializeBindings(profile, sizeof profile);
    CHECK(n > 0);

    GSvConfig cfg = {0};
    cfg.path = SAVE_PATH;
    cfg.integrity = GSV_INTEGRITY_MIRROR;
    CHECK(GSv_Init(&cfg) == GSV_OK);
    CHECK(GSv_Load() == GSV_OK || GSv_Load() == GSV_ERR_NO_ARCHIVE);
    CHECK(GSv_PutBlock("bindings", 1, profile, n) == GSV_OK);
    CHECK(GSv_Commit() == GSV_OK);
    GSv_Shutdown();

    /* "se apaga el proceso": ni input ni gsave viven */
    GI_Shutdown();
    CHECK(!GI_Down("saltar")); /* sin módulo: consulta honesta, false */

    /* SESIÓN 2: fuentes y acciones se recrean, bindings vuelven del bloque */
    CHECK(GI_Init(NULL) == GIN_OK);
    int tec2 = GI_AddSource("teclado", 256, 0);
    int pad2 = GI_AddSource("gamepad1", 16, 2);
    CHECK(tec2 >= 0 && pad2 >= 0);
    CHECK(GI_AddAction("saltar") == 0);
    CHECK(GI_AddAction("mover_x") == 1);
    CHECK(GI_GetStats()->bindings == 0); /* sin bindings: la ley del schema */

    CHECK(GSv_Init(&cfg) == GSV_OK);
    CHECK(GSv_Load() == GSV_OK);
    uint16_t ver = 0;
    uint32_t blen = 0;
    const void* blk = GSv_GetBlock("bindings", &ver, &blen);
    CHECK(blk != NULL && ver == 1 && blen == n);
    CHECK(GI_LoadBindings((const uint8_t*)blk, blen) == GIN_OK);
    CHECK(GI_GetStats()->bindings == 2);
    GSv_Shutdown();

    /* el juego remapeado FUNCIONA igual que antes del apagón */
    GI_SetButton(tec2, 32, true);
    GI_Update();
    CHECK(GI_Down("saltar"));
    CHECK(GI_Pressed("saltar"));
    GI_SetButton(tec2, 32, false);
    GI_Update();
    CHECK(!GI_Down("saltar"));
    GI_SetAxis(pad2, 0, 0.8f);
    GI_Update();
    CHECK(GI_Value("mover_x") > 0.5f);

    GI_Shutdown();

    printf("persistencia integración: %d/%d checks ok\n", g_pass,
           g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
