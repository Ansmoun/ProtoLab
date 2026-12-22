/* hooks — validación OPCIONAL contra raylib REAL (no stub).
 *
 * Requiere raylib 6 rlsw + ventana (Xvfb del cuartel). NO forma parte del
 * oráculo headless: se invoca a mano con
 *   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Qué prueba: la salida 2D del núcleo (GH_Get2D) pintada en una ventana
 * real cae donde toca — hospedador + ancla hija con offset, y el offset
 * ROTADO 90° cuando el hospedador gira (quaternions verificados a píxel).
 */
#include "raylib.h"

#include "../../modules/hooks/src/hooks.h"

#include <stdio.h>

static Color bg = {20, 30, 60, 255};
static Color cHost = {80, 200, 90, 255};
static Color cCanon = {230, 160, 40, 255};

/* igualdad de píxel con AUTODETECCIÓN de quirks: GL estándar nace derecho
 * y RGB; el software RLSW del cuartel nace volteado y BGRA. Acepta RGB
 * directo o R/B invertidos. */
static int px_eq(Color read, Color esperado) {
    if (read.r == esperado.r && read.g == esperado.g &&
        read.b == esperado.b)
        return 1;
    return read.b == esperado.r && read.g == esperado.g &&
           read.r == esperado.b;
}

static void draw_and_verify(Vector2 host, Vector2 canon, int* fails) {
    BeginDrawing();
    ClearBackground(bg);
    DrawCircleV(host, 3.0f, cHost);
    DrawCircleV(canon, 3.0f, cCanon);
    EndDrawing();

    Image shot = LoadImageFromScreen();
    Color pH = GetImageColor(shot, (int)host.x, (int)host.y);
    if (!px_eq(pH, cHost)) {
        /* orientación alternativa (quirk RLSW): probar volteado */
        ImageFlipVertical(&shot);
        pH = GetImageColor(shot, (int)host.x, (int)host.y);
    }
    Color pC = GetImageColor(shot, (int)canon.x, (int)canon.y);
    Color pFree = GetImageColor(shot, 6, 6);
    UnloadImage(shot);
    if (!px_eq(pH, cHost)) (*fails)++;
    if (!px_eq(pC, cCanon)) (*fails)++;
    if (!px_eq(pFree, bg)) (*fails)++;
    printf("rlcheck: host(%.0f,%.0f) canon(%.0f,%.0f) fallos=%d\n", host.x,
           host.y, canon.x, canon.y, *fails);
}

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 200, "hooks rlcheck");

    GH_Init(NULL);

    GHDef vehiculo = {0};
    vehiculo.name = "vehiculo";
    vehiculo.parent = -1;
    int idV = GH_Define(&vehiculo);
    if (idV < 0) fails++;

    GHDef canon = {0};
    canon.name = "canon";
    canon.parent = idV;
    canon.pos.x = 60.0f;
    canon.pos.y = 30.0f;
    int idC = GH_Define(&canon);
    if (idC < 0) fails++;

    /* caso 1: hospedador en (100,100) sin rotación -> canon en (160,130) */
    GHTransform world = {0};
    world.pos.x = 100.0f;
    world.pos.y = 100.0f;
    world.rot.w = 1.0f; /* identidad */
    world.scale.x = world.scale.y = world.scale.z = 1.0f;
    GH_SetHostTransform(idV, &world);
    GH_Resolve(0.016f);
    float x, y, rot, esc;
    GH_Get2D(idV, &x, &y, &rot, &esc);
    Vector2 host = {x, y};
    GH_Get2D(idC, &x, &y, &rot, &esc);
    Vector2 canonPos = {x, y};
    if (canonPos.x != 160.0f || canonPos.y != 130.0f) fails++;
    draw_and_verify(host, canonPos, &fails);

    /* caso 2: el hospedador gira 90° -> el offset (60,30) pasa a (-30,60):
     * canon en (70,160). El quaternion del núcleo, verificado a píxel. */
    GHQuat qz = GH_QuatFromZRot(PI / 2.0f);
    world.rot = qz;
    GH_SetHostTransform(idV, &world);
    GH_Resolve(0.016f);
    GH_Get2D(idV, &x, &y, &rot, &esc);
    host.x = x; host.y = y;
    GH_Get2D(idC, &x, &y, &rot, &esc);
    canonPos.x = x; canonPos.y = y;
    if (canonPos.x != 70.0f || canonPos.y != 160.0f) fails++;
    draw_and_verify(host, canonPos, &fails);

    CloseWindow();
    GH_Shutdown();
    printf("hooks rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
