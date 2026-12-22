/* demo_gphys_visual.c — demo VISUAL autónoma de gphys (protocolo de
 * madurez: corre sola en el sandbox con --shot y deja captura verificable
 * por oráculo de píxeles).
 *
 * Escena (ventana 480x270, mapeo sy = 135 - wy, down = -y en gphys):
 *   - suelo estático (top del suelo en y = -40 → banda de pantalla 175..185)
 *   - bola1 dinámica r=10 que cae y reposa en y = -30 → pantalla (120,165)
 *   - rampa OBB a -45° (centro 370,-25, muere justo sobre el suelo) con
 *     bola2 que apoya en la cara, DESLIZA cuesta abajo (+x) y acaba
 *     reposando en el suelo
 *
 * La física corre por frame con GP_Step (1/60): la captura final muestra
 * el estado determinista de la simulación. El demo verifica invariantes
 * físicas (reposo, distancia a la cara, deslizamiento) y sale != 0 si
 * fallan; el oráculo de píxeles (../../test/gphys/pixel_oracle.py) verifica que la
 * captura muestre exactamente ese estado.
 *
 * Uso: demo_gphys_visual [--shot ruta.png] [--frames N]
 */
#include "raylib.h"

#include "../../modules/gphys/src/gphys.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define W 480
#define H 270

static Color cBg = { 20, 30, 60, 255 };
static Color cGround = { 90, 90, 100, 255 };
static Color cBall = { 230, 160, 40, 255 };
static Color cRamp = { 120, 70, 40, 255 };

static float sy(float wy) { return 135.0f - wy; }

int main(int argc, char **argv)
{
    int shot = 0, frames = 120;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(W, H, "ProtoLab gphys — demo visual (reposo + rampa OBB)");
    SetTargetFPS(60);

    GPWorld *w = GP_WorldNew(NULL);

    GPBodyDesc ground = { 0 };
    ground.shape = GP_SHAPE_BOX;
    ground.type = GP_STATIC;
    ground.hx = 240.0f; ground.hy = 5.0f;
    ground.x = 240.0f; ground.y = -45.0f;
    GP_AddBody(w, &ground);

    GPBodyDesc b1 = { 0 };
    b1.shape = GP_SHAPE_CIRCLE;
    b1.type = GP_DYNAMIC;
    b1.hx = 10.0f; b1.mass = 1.0f;
    b1.x = 120.0f; b1.y = 0.0f;
    b1.restitution = 0.2f; b1.friction = 0.8f;
    GPBody *pb1 = GP_AddBody(w, &b1);

    GPBodyDesc ramp = { 0 };
    ramp.shape = GP_SHAPE_BOX;
    ramp.type = GP_STATIC;
    ramp.hx = 25.0f; ramp.hy = 6.0f;
    ramp.angle = -0.785398f;
    ramp.x = 370.0f; ramp.y = -25.0f;
    ramp.friction = 0.05f;
    GP_AddBody(w, &ramp);

    GPBodyDesc b2 = { 0 };
    b2.shape = GP_SHAPE_CIRCLE;
    b2.type = GP_DYNAMIC;
    b2.hx = 10.0f; b2.mass = 1.0f;
    b2.x = 374.0f; b2.y = 5.0f;
    b2.friction = 0.05f;
    GPBody *pb2 = GP_AddBody(w, &b2);

    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        GP_Step(w, 1.0f / 60.0f);
        BeginDrawing();
        ClearBackground(cBg);
        DrawRectangle(0, (int)sy(-40.0f), W, 10, cGround);
        for (float t = -25.0f; t <= 25.0f; t += 4.0f) {
            float px = ramp.x + 0.707107f * t + 0.707107f * ramp.hy;
            float py = ramp.y - 0.707107f * t + 0.707107f * ramp.hy;
            DrawRectangle((int)px - 7, (int)sy(py) - 7, 14, 14, cRamp);
        }
        DrawCircleV((Vector2){ pb1->x, sy(pb1->y) }, 10.0f, cBall);
        DrawCircleV((Vector2){ pb2->x, sy(pb2->y) }, 10.0f, cBall);
        EndDrawing();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    int fails = 0;
    if (!pb1->grounded || pb1->y < -32.0f || pb1->y > -28.0f) fails++;
    if (!pb2->grounded || pb2->y < -32.0f || pb2->y > -28.0f) fails++;
    if (pb2->x <= 374.0f + 3.0f) fails++; /* bajo la rampa y avancé a +x */

    printf("bola1=(%.2f,%.2f) grounded=%d\n", (double)pb1->x, (double)pb1->y,
           pb1->grounded);
    printf("bola2=(%.2f,%.2f) grounded=%d desliz=%.2f\n",
           (double)pb2->x, (double)pb2->y, pb2->grounded,
           (double)(pb2->x - b2.x));
    printf("gphys demo visual: %s%s\n", fails == 0 ? "OK" : "FALLO",
           shot ? " (captura lista)" : "");

    GP_WorldFree(w);
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
