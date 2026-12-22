/* ginput_raylib.h — capa fina de adaptación a raylib (módulo 12).
 *
 * SOLO traduce raylib -> señales crudas de ginput: el juego sigue hablando
 * de acciones, no de teclas (docs/MOTOR.md §1). Header-only: incluye
 * "raylib.h" ANTES que este archivo. El núcleo ginput no depende de raylib:
 * sin ventana, los tests validan el núcleo con su propio stub.
 *
 *   GI2_ConnectKeyboard()                    -> fuente "teclado" (350 teclas)
 *   GI2_ConnectGamepad(pad, "nombre")        -> fuente (24 botones, ejes reales)
 *   GI2_Poll()                               -> entrega señales de TODAS las
 *                                               fuentes conectadas (1 call/frame)
 */
#ifndef GINPUT_RAYLIB_H
#define GINPUT_RAYLIB_H

#include "ginput.h"

#define GI2_KEYS 350
#define GI2_PAD_BUTTONS 24
#define GI2_PAD_AXES 6

static int gi2_keyboard = -1;
static int gi2_pads[4] = {-1, -1, -1, -1};

static int GI2_ConnectKeyboard(void) {
    if (gi2_keyboard < 0) gi2_keyboard = GI_AddSource("teclado", GI2_KEYS, 0);
    return gi2_keyboard;
}

static int GI2_ConnectGamepad(int pad, const char* nombre) {
    if (pad < 0 || pad > 3) return -1;
    if (gi2_pads[pad] < 0)
        gi2_pads[pad] = GI_AddSource(nombre, GI2_PAD_BUTTONS, GI2_PAD_AXES);
    return gi2_pads[pad];
}

/* UNA llamada por frame, DESPUÉS de leer raylib y ANTES de GI_Update(). */
static void GI2_Poll(void) {
    if (gi2_keyboard >= 0) {
        for (int k = 32; k < GI2_KEYS; k++)
            GI_SetButton(gi2_keyboard, (uint32_t)k, IsKeyDown(k));
    }
    for (int p = 0; p < 4; p++) {
        int src = gi2_pads[p];
        if (src < 0) continue;
        for (int b = 0; b < GI2_PAD_BUTTONS; b++)
            GI_SetButton(src, (uint32_t)b, IsGamepadButtonDown(p, b));
        int axes = GetGamepadAxisCount(p);
        if (axes > GI2_PAD_AXES) axes = GI2_PAD_AXES;
        for (int a = 0; a < axes; a++)
            GI_SetAxis(src, (uint32_t)a, GetGamepadAxisMovement(p, a));
    }
}

#endif /* GINPUT_RAYLIB_H */
