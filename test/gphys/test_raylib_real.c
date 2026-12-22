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

#include "../../modules/gphys/src/gphys.h"

#include <stdio.h>

static Color bg = {20, 30, 60, 255};
static Color cGround = {90, 90, 100, 255};
static Color cBall = {230, 160, 40, 255};

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 200, "gphys rlcheck");

    GPWorld* w = GP_WorldNew(NULL); /* gravedad -9.8, fixedDt 1/120 */

    GPBodyDesc ground = {0};
    ground.shape = GP_SHAPE_BOX;
    ground.type = GP_STATIC;
    ground.hx = 160.0f;
    ground.hy = 5.0f;
    ground.x = 160.0f;
    ground.y = -50.0f; /* top del suelo en y = -45 (down = -y en gphys) */
    GP_AddBody(w, &ground);

    GPBodyDesc ball = {0};
    ball.shape = GP_SHAPE_CIRCLE;
    ball.type = GP_DYNAMIC;
    ball.hx = 10.0f; /* radio */
    ball.mass = 1.0f;
    ball.x = 100.0f;
    ball.y = 0.0f;
    ball.restitution = 0.2f;
    ball.friction = 0.8f;
    GPBody* pbola = GP_AddBody(w, &ball);
    if (!pbola) fails++;

    for (int i = 0; i < 300; i++) GP_Step(w, 1.0f / 60.0f); /* 5 s */

    /* mundo -> pantalla: y de pantalla = 120 - y de mundo (down = -y) */
    float reposo = pbola->y;
    int sy_ball = (int)(120.0f - reposo);
    printf("rlcheck: bola en reposo y=%.2f (esperado ~-35 = top -45 + radio 10) "
           "grounded=%d\n",
           (double)reposo, pbola->grounded);
    if (reposo < -37.0f || reposo > -33.0f) fails++;
    if (!pbola->grounded) fails++;

    BeginDrawing();
    ClearBackground(bg);
    DrawRectangle(0, 165, 320, 10, cGround);
    DrawCircleV((Vector2){pbola->x, 120.0f - pbola->y}, 10.0f, cBall);
    EndDrawing();

    Image shot = LoadImageFromScreen();
    ImageFlipVertical(&shot); /* el framebuffer GL nace abajo-izquierda */
    Color p_ball = GetImageColor(shot, (int)pbola->x, sy_ball);
    Color p_ground = GetImageColor(shot, 260, 170);
    Color pFree = GetImageColor(shot, 6, 6);
    UnloadImage(shot);
    /* quirk del renderer software RLSW: framebuffer BGRA (R/B invertidos) */
    if (p_ball.b != cBall.r || p_ball.g != cBall.g || p_ball.r != cBall.b)
        fails++;
    if (p_ground.b != cGround.r || p_ground.g != cGround.g ||
        p_ground.r != cGround.b)
        fails++;
    if (pFree.b != bg.r || pFree.g != bg.g || pFree.r != bg.b) fails++;
    printf("rlcheck: bola(%.0f,%d en pantalla) px(bola=%d,%d,%d "
           "suelo=%d,%d,%d) fallos=%d\n",
           (double)pbola->x, sy_ball, p_ball.r, p_ball.g, p_ball.b,
           p_ground.r, p_ground.g, p_ground.b, fails);

    GP_WorldFree(w);

    /* ESCENA 2 — rampa OBB a 45°: la bola cae, apoya en la cara girada y
     * DESLIZA cuesta abajo; el píxel bajo la bola es rampa (la normal de
     * la cara es (0.707, 0.707): superficie que baja hacia la derecha) */
    static Color cRamp = {120, 70, 40, 255};
    w = GP_WorldNew(NULL);
    GPBodyDesc ramp = {0};
    ramp.shape = GP_SHAPE_BOX;
    ramp.type = GP_STATIC;
    ramp.hx = 80.0f;
    ramp.hy = 6.0f;
    ramp.angle = -0.785398f; /* -45° */
    ramp.x = 100.0f;
    ramp.y = -80.0f;
    ramp.friction = 0.05f;
    GP_AddBody(w, &ramp);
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
    float dist = (pb2->x - ramp.x) * 0.707107f +
                 (pb2->y - ramp.y) * 0.707107f; /* distancia firmada a la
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
        float px = ramp.x + 0.707107f * t + 0.707107f * ramp.hy;
        float py = ramp.y - 0.707107f * t + 0.707107f * ramp.hy;
        DrawRectangle((int)px - 7, (int)(120.0f - py) - 7, 14, 14, cRamp);
    }
    DrawCircleV((Vector2){pb2->x, 120.0f - pb2->y}, 10.0f, cBall);
    EndDrawing();

    Image shot2 = LoadImageFromScreen();
    ImageFlipVertical(&shot2);
    /* punto de contacto: centro - normal·radio; en pantalla +7 px abajo;
     * se muestrea a 11 px (fuera del círculo dibujado de radio 10, dentro
     * de la banda de la cara) */
    Color pContacto = GetImageColor(shot2, (int)(pb2->x - 11.0f),
                                    (int)(120.0f - pb2->y + 11.0f));
    UnloadImage(shot2);
    if (pContacto.b != cRamp.r || pContacto.g != cRamp.g ||
        pContacto.r != cRamp.b)
        fails++;
    printf("rlcheck: px contacto(rampa=%d,%d,%d) fallos=%d\n", pContacto.r,
           pContacto.g, pContacto.b, fails);

    GP_WorldFree(w);
    CloseWindow();
    printf("gphys rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
