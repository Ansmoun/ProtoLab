/* ganchos — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/ganchos/captura_final.png --frames 240
 *
 * Escena (salida 2D del núcleo, GA_Get2D): un coche hospedador recorre
 * una curva senoidal; dos RUEDAS acopladas RÍGIDAS a sus anclas giran
 * con el coche; el CAÑÓN (offset rotado con el hospedador, el caso del
 * rlcheck) apunta en la dirección de marcha; el BANDERÍN acoplado SMOOTH
 * cuelga con damp y sigue con lag. HUD con el coste del Resolve.
 */
#include "raylib.h"

#include "../../modulos/ganchos/src/ganchos.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static GAVec3 v3(float x, float y, float z) {
    GAVec3 v = {x, y, z};
    return v;
}

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/ganchos_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "ganchos demo visual");

    GA_Init(NULL);

    GADef coche = {0};
    coche.nombre = "coche";
    coche.parent = -1;
    int idCoche = GA_Define(&coche);

    GADef ruedaD = {0};
    ruedaD.nombre = "rueda_delante";
    ruedaD.parent = idCoche;
    ruedaD.pos = v3(34.0f, 14.0f, 0.0f);
    int idRD = GA_Define(&ruedaD);

    GADef ruedaT = {0};
    ruedaT.nombre = "rueda_tras";
    ruedaT.parent = idCoche;
    ruedaT.pos = v3(-34.0f, 14.0f, 0.0f);
    int idRT = GA_Define(&ruedaT);

    GADef torreta = {0};
    torreta.nombre = "torreta";
    torreta.parent = idCoche;
    torreta.pos = v3(-6.0f, -10.0f, 0.0f);
    int idTor = GA_Define(&torreta);

    GADef maletero = {0};
    maletero.nombre = "maletero";
    maletero.parent = idCoche;
    maletero.pos = v3(-40.0f, -4.0f, 0.0f);
    int idMal = GA_Define(&maletero);

    GAAttachDef banderin = {0};
    banderin.nombre = "banderin";
    banderin.anchor = idMal;
    banderin.pos = v3(0.0f, 0.0f, 0.0f);
    banderin.smooth = GA_SMOOTH;
    banderin.rate = 6.0f;
    banderin.scaleMode = GA_SCALE_INHERIT;
    int idBand = GA_Attach(&banderin);

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        float t = (float)frame / 60.0f;

        /* el hospedador avanza por una senoidal y gira con la tangente */
        float x = 90.0f + 310.0f * (t / 4.0f);
        float y = 190.0f + 60.0f * sinf(t * 1.7f);
        float ang = 0.35f * cosf(t * 1.7f);
        GATransform mundo = {0};
        mundo.pos = v3(x, y, 0.0f);
        mundo.rot = GA_QuatFromZRot(ang);
        mundo.scale = v3(1.0f, 1.0f, 1.0f);
        GA_SetHostTransform(idCoche, &mundo);
        GA_Resolve(shot ? (1.0f / 60.0f) : GetFrameTime());

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        /* carretera */
        for (int i = 0; i < 60; i++) {
            float tt = (float)i / 59.0f;
            float px = 90.0f + 620.0f * tt;
            float py = 190.0f + 60.0f
                             * sinf(((px - 90.0f) / 310.0f * 4.0f) * 1.7f);
            DrawCircle((int)px, (int)py, 34, (Color){34, 37, 46, 255});
        }

        /* coche: chasis anclado al hospedador */
        float cx, cy, crot, cesc;
        GA_Get2D(idCoche, &cx, &cy, &crot, &cesc);
        Rectangle chasis = {cx - 42, cy - 12, 84, 24};
        Vector2 orig = {42, 12};
        DrawRectanglePro(chasis, orig, crot * RAD2DEG,
                         (Color){90, 96, 116, 255});

        /* ruedas RÍGIDAS en sus anclas (siguen la rotación del coche) */
        float rx, ry, rrot, resc;
        Color cRueda = {40, 42, 50, 255};
        GA_Get2D(idRD, &rx, &ry, &rrot, &resc);
        DrawRectanglePro((Rectangle){rx - 8, ry - 8, 16, 16},
                         (Vector2){8, 8}, crot * RAD2DEG, cRueda);
        GA_Get2D(idRT, &rx, &ry, &rrot, &resc);
        DrawRectanglePro((Rectangle){rx - 8, ry - 8, 16, 16},
                         (Vector2){8, 8}, crot * RAD2DEG, cRueda);

        /* cañón: offset ROTADO con el hospedador (quats del núcleo) */
        GA_Get2D(idTor, &rx, &ry, &rrot, &resc);
        DrawRectanglePro((Rectangle){rx - 16, ry - 3, 32, 6},
                         (Vector2){0, 3}, crot * RAD2DEG,
                         (Color){230, 160, 40, 255});

        /* banderín SMOOTH: cuelga con damp y persigue al ancla */
        const GATransform* w = GA_GetAttachWorld(idBand);
        float bx = w->pos.x, by = w->pos.y;
        DrawLine((int)bx, (int)by, (int)bx, (int)by - 22,
                 (Color){200, 200, 210, 255});
        DrawRectangle((int)bx, (int)by - 22, 16, 10,
                      (Color){220, 70, 70, 255});

        /* anclas visibles: punto del hospedador y del banderín objetivo */
        DrawCircleV((Vector2){cx, cy}, 2.5f, (Color){120, 255, 140, 255});
        DrawCircleV((Vector2){bx, by}, 2.5f, (Color){255, 200, 60, 255});

        DrawText(TextFormat("ganchos: coche + 2 ruedas rigidas + canon "
                            "rotado + banderin SMOOTH (lag)"),
                 12, 452, 10, (Color){120, 200, 140, 255});
        DrawText(TextFormat("ganchos %s  frame %d  resolve=%.4f ms",
                            GANCHOS_VERSION, frame,
                            GA_GetStats()->lastResolveMs),
                 12, 466, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GA_Shutdown();
    CloseWindow();
    printf("captura: %s\n", shotPath);
    return 0;
}
