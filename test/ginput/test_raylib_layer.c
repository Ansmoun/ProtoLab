/* ginput — validación de la capa fina raylib contra stub (sin ventana).
 * La capa ginput_raylib.h es SOLO traducción: aquí se prueba que la
 * traducción entrega las señales correctas al núcleo. */
#include "stub_raylib.h" /* ANTES: hace de raylib.h */

#include "../../modulos/ginput/src/ginput_raylib.h"

#include <stdio.h>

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

int main(void) {
    GI_Init(NULL);

    int tec = GI2_ConnectKeyboard();
    int pad = GI2_ConnectGamepad(0, "gamepad1");
    CHECK(tec >= 0 && pad >= 0);
    CHECK(GI2_ConnectKeyboard() == tec);  /* idempotente */
    CHECK(GI2_ConnectGamepad(0, "x") == pad);

    int saltar = GI_AddAction("saltar");
    int mx = GI_AddAction("mover_x");
    GI_Bind(saltar, tec, 32, false); /* KEY_SPACE = 32 en raylib */
    GI_Bind(mx, pad, 0, true);       /* GAMEPAD_AXIS_LEFT_X = 0 */

    /* frame con espacio pulsado y stick a la derecha */
    stub_keys[32] = true;
    stub_padAxisCount[0] = 4;
    stub_padAxis[0][0] = 0.75f;
    GI2_Poll();
    GI_Update();
    CHECK(GI_Down("saltar"));
    CHECK(GI_Pressed("saltar"));
    CHECK(GI_Value("mover_x") > 0.7f && GI_Value("mover_x") < 0.8f);

    /* frame siguiente: todo suelto (el doble Poll no rompe los bordes) */
    stub_keys[32] = false;
    stub_padAxis[0][0] = 0.0f;
    GI2_Poll();
    GI_Update();
    CHECK(!GI_Down("saltar"));
    CHECK(GI_Released("saltar"));
    CHECK(GI_Value("mover_x") == 0.0f);

    /* botón de pad binario también llega */
    int disparar = GI_AddAction("disparar");
    GI_Bind(disparar, pad, 0, false); /* GAMEPAD_BUTTON_RIGHT_FACE_DOWN */
    stub_padDown[0][0] = true;
    GI2_Poll();
    GI_Update();
    CHECK(GI_Down("disparar"));

    printf("ginput capa raylib (stub): %d/%d checks ok\n", g_pass,
           g_pass + g_fail);
    GI_Shutdown();
    return g_fail == 0 ? 0 : 1;
}
