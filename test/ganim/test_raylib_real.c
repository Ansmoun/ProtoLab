/* ganim — validación OPCIONAL contra raylib REAL (no stub).
 *
 * Requiere raylib 6 rlsw + ventana (Xvfb del cuartel). NO forma parte del
 * oráculo headless: se invoca a mano con
 *   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Qué prueba: la pose mundial compuesta por GAN_Tick (hueso raíz + hijo con
 * offset local) pintada en una ventana real cae a píxel exacto donde el
 * esqueleto dice — el puente pose->render, no solo los números.
 */
#include "raylib.h"

#include "../../modulos/ganim/src/ganim.h"

#include <stdio.h>

static Color bg = {20, 30, 60, 255};
static Color cHueso = {90, 200, 120, 255};
static Color cHijo = {230, 160, 40, 255};

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 200, "ganim rlcheck");

    GAN_Init(NULL);

    int hips = GAN_DefineBone("hips", -1, GAN_H_HIPS);
    int torso = GAN_DefineBone("torso", hips, GAN_H_SPINE);
    if (hips < 0 || torso < 0) fails++;

    GANTransform rest = {0};
    rest.pos.x = 160.0f;
    rest.pos.y = 150.0f;
    rest.rot.w = 1.0f;
    rest.scale.x = rest.scale.y = rest.scale.z = 1.0f;
    if (GAN_SetRest(hips, &rest) != GAN_OK) fails++;

    GANTransform local = {0};
    local.pos.y = -30.0f; /* el torso sube 30 px respecto de la cadera */
    local.rot.w = 1.0f;
    local.scale.x = local.scale.y = local.scale.z = 1.0f;
    if (GAN_SetRest(torso, &local) != GAN_OK) fails++;

    GAN_Tick(0.016f);
    const GANTransform* wHips = GAN_GetWorld(hips);
    const GANTransform* wTorso = GAN_GetWorld(torso);
    if (!wHips || !wTorso) fails++;
    if (wTorso->pos.x != 160.0f || wTorso->pos.y != 120.0f) fails++;

    BeginDrawing();
    ClearBackground(bg);
    DrawCircleV((Vector2){wHips->pos.x, wHips->pos.y}, 3.0f, cHueso);
    DrawCircleV((Vector2){wTorso->pos.x, wTorso->pos.y}, 3.0f, cHijo);
    EndDrawing();

    Image shot = LoadImageFromScreen();
    ImageFlipVertical(&shot); /* el framebuffer GL nace abajo-izquierda */
    Color pH = GetImageColor(shot, (int)wHips->pos.x, (int)wHips->pos.y);
    Color pT = GetImageColor(shot, (int)wTorso->pos.x, (int)wTorso->pos.y);
    Color pLibre = GetImageColor(shot, 6, 6);
    UnloadImage(shot);
    /* quirk del renderer software RLSW: framebuffer BGRA (R/B invertidos) */
    if (pH.b != cHueso.r || pH.g != cHueso.g || pH.r != cHueso.b) fails++;
    if (pT.b != cHijo.r || pT.g != cHijo.g || pT.r != cHijo.b) fails++;
    if (pLibre.b != bg.r || pLibre.g != bg.g || pLibre.r != bg.b) fails++;
    printf("rlcheck: hips(%.0f,%.0f) torso(%.0f,%.0f) fallos=%d\n",
           (double)wHips->pos.x, (double)wHips->pos.y,
           (double)wTorso->pos.x, (double)wTorso->pos.y, fails);

    CloseWindow();
    GAN_Shutdown();
    printf("ganim rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
