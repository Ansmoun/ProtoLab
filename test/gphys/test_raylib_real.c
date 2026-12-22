/* gphys — validación OPCIONAL contra raylib REAL (no stub).
 *
 * Requiere raylib 6 rlsw + ventana (Xvfb del cuartel). NO forma parte del
 * oráculo headless: se invoca a mano con
 *   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Qué prueba: una bola DINÁMICA que cae con gravedad y reposa sobre un
 * suelo ESTÁTICO pinta en ventana real donde la física dice: centro de la
 * bola y suelo verificados a píxel tras 2 segundos simulados.
 */
#include "raylib.h"

#include "../../modulos/gphys/src/gphys.h"

#include <stdio.h>

static Color bg = {20, 30, 60, 255};
static Color cSuelo = {90, 90, 100, 255};
static Color cBola = {230, 160, 40, 255};

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 200, "gphys rlcheck");

    GPWorld* w = GP_WorldNew(NULL); /* gravedad -9.8, fixedDt 1/120 */

    GPBodyDesc suelo = {0};
    suelo.shape = GP_SHAPE_BOX;
    suelo.type = GP_STATIC;
    suelo.hx = 160.0f;
    suelo.hy = 5.0f;
    suelo.x = 160.0f;
    suelo.y = -50.0f; /* top del suelo en y = -45 (down = -y en gphys) */
    GP_AddBody(w, &suelo);

    GPBodyDesc bola = {0};
    bola.shape = GP_SHAPE_CIRCLE;
    bola.type = GP_DYNAMIC;
    bola.hx = 10.0f; /* radio */
    bola.mass = 1.0f;
    bola.x = 100.0f;
    bola.y = 0.0f;
    bola.restitution = 0.2f;
    bola.friction = 0.8f;
    GPBody* pbola = GP_AddBody(w, &bola);
    if (!pbola) fails++;

    for (int i = 0; i < 300; i++) GP_Step(w, 1.0f / 60.0f); /* 5 s */

    /* mundo -> pantalla: y de pantalla = 120 - y de mundo (down = -y) */
    float reposo = pbola->y;
    int syBola = (int)(120.0f - reposo);
    printf("rlcheck: bola en reposo y=%.2f (esperado ~-35 = top -45 + radio 10) "
           "grounded=%d\n",
           (double)reposo, pbola->grounded);
    if (reposo < -37.0f || reposo > -33.0f) fails++;
    if (!pbola->grounded) fails++;

    BeginDrawing();
    ClearBackground(bg);
    DrawRectangle(0, 165, 320, 10, cSuelo);
    DrawCircleV((Vector2){pbola->x, 120.0f - pbola->y}, 10.0f, cBola);
    EndDrawing();

    Image shot = LoadImageFromScreen();
    ImageFlipVertical(&shot); /* el framebuffer GL nace abajo-izquierda */
    Color pBola = GetImageColor(shot, (int)pbola->x, syBola);
    Color pSuelo = GetImageColor(shot, 260, 170);
    Color pLibre = GetImageColor(shot, 6, 6);
    UnloadImage(shot);
    /* quirk del renderer software RLSW: framebuffer BGRA (R/B invertidos) */
    if (pBola.b != cBola.r || pBola.g != cBola.g || pBola.r != cBola.b)
        fails++;
    if (pSuelo.b != cSuelo.r || pSuelo.g != cSuelo.g ||
        pSuelo.r != cSuelo.b)
        fails++;
    if (pLibre.b != bg.r || pLibre.g != bg.g || pLibre.r != bg.b) fails++;
    printf("rlcheck: bola(%.0f,%d en pantalla) px(bola=%d,%d,%d "
           "suelo=%d,%d,%d) fallos=%d\n",
           (double)pbola->x, syBola, pBola.r, pBola.g, pBola.b,
           pSuelo.r, pSuelo.g, pSuelo.b, fails);

    GP_WorldFree(w);

    /* ESCENA 2 — rampa OBB a 45°: la bola cae, apoya en la cara girada y
     * DESLIZA cuesta abajo; el píxel bajo la bola es rampa (la normal de
     * la cara es (0.707, 0.707): superficie que baja hacia la derecha) */
    static Color cRampa = {120, 70, 40, 255};
    w = GP_WorldNew(NULL);
    GPBodyDesc rampa = {0};
    rampa.shape = GP_SHAPE_BOX;
    rampa.type = GP_STATIC;
    rampa.hx = 80.0f;
    rampa.hy = 6.0f;
    rampa.angle = -0.785398f; /* -45° */
    rampa.x = 100.0f;
    rampa.y = -80.0f;
    rampa.friction = 0.05f;
    GP_AddBody(w, &rampa);
    GPBodyDesc b2 = {0};
    b2.shape = GP_SHAPE_CIRCLE;
    b2.type = GP_DYNAMIC;
    b2.hx = 10.0f;
    b2.mass = 1.0f;
    b2.x = 60.0f;
    b2.y = 0.0f;
    b2.friction = 0.05f;
    GPBody* pb2 = GP_AddBody(w, &b2);
    if (!pb2) fails++;
    for (int i = 0; i < 240; i++) GP_Step(w, 1.0f / 60.0f); /* 4 s */
    float dist = (pb2->x - rampa.x) * 0.707107f +
                 (pb2->y - rampa.y) * 0.707107f; /* distancia firmada a la
                                                    cara superior (debe ser
                                                    hy + radio = 16) */
    printf("rlcheck: rampa OBB bola=(%.1f,%.1f) dist cara=%.2f (esperado 16) "
           "grounded=%d desliz=%.1f\n",
           (double)pb2->x, (double)pb2->y, (double)dist, pb2->grounded,
           (double)(pb2->x - b2.x));
    if (dist < 14.0f || dist > 18.0f) fails++;
    if (!pb2->grounded) fails++;
    if (pb2->x <= b2.x + 3.0f) fails++; /* deslizó cuesta abajo (+x) */

    BeginDrawing();
    ClearBackground(bg);
    for (float t = -80.0f; t <= 80.0f; t += 6.0f) {
        /* cara superior de la rampa: centro + u·t + normal·hy */
        float px = rampa.x + 0.707107f * t + 0.707107f * rampa.hy;
        float py = rampa.y - 0.707107f * t + 0.707107f * rampa.hy;
        DrawRectangle((int)px - 7, (int)(120.0f - py) - 7, 14, 14, cRampa);
    }
    DrawCircleV((Vector2){pb2->x, 120.0f - pb2->y}, 10.0f, cBola);
    EndDrawing();

    Image shot2 = LoadImageFromScreen();
    ImageFlipVertical(&shot2);
    /* punto de contacto: centro - normal·radio; en pantalla +7 px abajo;
     * se muestrea a 11 px (fuera del círculo dibujado de radio 10, dentro
     * de la banda de la cara) */
    Color pContacto = GetImageColor(shot2, (int)(pb2->x - 11.0f),
                                    (int)(120.0f - pb2->y + 11.0f));
    UnloadImage(shot2);
    if (pContacto.b != cRampa.r || pContacto.g != cRampa.g ||
        pContacto.r != cRampa.b)
        fails++;
    printf("rlcheck: px contacto(rampa=%d,%d,%d) fallos=%d\n", pContacto.r,
           pContacto.g, pContacto.b, fails);

    GP_WorldFree(w);
    CloseWindow();
    printf("gphys rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
