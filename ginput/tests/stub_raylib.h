/* stub mínimo de raylib para validar la capa fina SIN ventana.
 * Igual que la validación de Telemetría: compila, enlaza y CORRE contra
 * un doble de raylib; la GPU real se confirma en la máquina del admin. */
#ifndef STUB_RAYLIB_H
#define STUB_RAYLIB_H

#include <stdbool.h>

/* estado falso que el test llena a mano */
static bool stub_keys[512];
static bool stub_padDown[4][24];
static float stub_padAxis[4][6];
static int stub_padAxisCount[4];

static bool IsKeyDown(int key) {
    return key >= 0 && key < 512 ? stub_keys[key] : false;
}
static bool IsGamepadButtonDown(int pad, int button) {
    if (pad < 0 || pad > 3 || button < 0 || button > 23) return false;
    return stub_padDown[pad][button];
}
static float GetGamepadAxisMovement(int pad, int axis) {
    if (pad < 0 || pad > 3 || axis < 0 || axis > 5) return 0.0f;
    return stub_padAxis[pad][axis];
}
static int GetGamepadAxisCount(int pad) {
    if (pad < 0 || pad > 3) return 0;
    return stub_padAxisCount[pad];
}

#endif /* STUB_RAYLIB_H */
