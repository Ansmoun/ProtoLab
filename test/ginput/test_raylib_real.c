/* ginput — validación OPCIONAL de la capa fina contra raylib REAL (no stub).
 *
 * Requiere raylib 6 rlsw + ventana (Xvfb del cuartel). NO forma parte del
 * oráculo headless: se invoca a mano con
 *   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Qué prueba: la capa ginput_raylib.h compila y corre contra el raylib real
 * (superficie usada: InitWindow/IsKeyDown/IsGamepadButtonDown/
 * GetGamepadAxisMovement/GetGamepadAxisCount), conecta teclado + gamepad,
 * sobrevive a frames completos de GI2_Poll + GI_Update dentro de una
 * ventana viva y cierra limpio.
 */
#include "raylib.h"

#include "../../modulos/ginput/src/ginput_raylib.h"

#include <stdio.h>

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 200, "ginput rlcheck");

    GI_Init(NULL);
    int tec = GI2_ConnectKeyboard();
    int pad = GI2_ConnectGamepad(0, "gamepad1");
    if (tec < 0 || pad < 0) fails++;
    if (GI2_ConnectKeyboard() != tec) fails++;      /* idempotente */
    if (GI2_ConnectGamepad(0, "x") != pad) fails++;

    for (int i = 0; i < 10; i++) {
        GI2_Poll();
        GI_Update();
        BeginDrawing();
        EndDrawing();
    }

    const GIStats* st = GI_GetStats();
    if (!st || st->sources != 2) fails++;
    if (!IsWindowReady()) fails++; /* la ventana real sigue viva aquí */

    printf("rlcheck: tec=%d pad=%d fuentes=%u fallos=%d\n", tec, pad,
           st ? st->sources : 0u, fails);

    CloseWindow();
    if (IsWindowReady()) fails++; /* tras CloseWindow no debe estar lista */

    GI_Shutdown();
    printf("ginput rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
