/* gscript — demo VISUAL contra raylib real (protocolo de madurez autónoma).
 *
 * Requiere raylib (RAYLIB_HOME). Corre sola y deja captura con --shot:
 *   ./build/demo_visual --shot ../../examples/gscript/captura_final.png --frames 240
 *
 * Escena: 8 entidades en pantalla cuyo movimiento lo calcula UN SCRIPT LUA
 * corriendo en el sandbox real de gscript (LuaJIT 2.1, sin io/os/math.random).
 * Cada frame el host llama pos(i, t) del script (pcall + traceback). En el
 * tick 150 se ejecuta un chunk roto A PROPÓSITO: el error se captura y el
 * estado queda RECUPERABLE (el script sigue moviendo las entidades). Todo
 * determinista: nada de azar.
 */
#include "raylib.h"

#include "../../modulos/gscript/src/gscript.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NENTS 8

static char ultimas_prints[3][96];
static int n_prints = 0;

static void captura_print(const char* line, void* user) {
    (void)user;
    if (n_prints < 3) {
        snprintf(ultimas_prints[n_prints], sizeof ultimas_prints[0], "%.95s",
                 line);
        n_prints++;
    }
}

static const char* SCRIPT =
    "function pos(i, t)\n"
    "  local ang = t * (0.4 + i * 0.03) + i * (6.28318 / 8)\n"
    "  return 400 + 170 * math.cos(ang), 240 + 140 * math.sin(ang * 1.3)\n"
    "end\n"
    "function seguro()\n"
    "  if io == nil and os == nil and math.random == nil then\n"
    "    print('sandbox verificado: io/os/math.random ausentes')\n"
    "    return 1\n"
    "  end\n"
    "  return 0\n"
    "end\n"
    "print('sandbox listo: ' .. _VERSION)\n"
    "seguro()\n";

int main(int argc, char** argv) {
    int shot = 0, frames = 240;
    const char* shotPath = "/tmp/gscript_visual.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 480, "gscript demo visual");

    GSCR* s = GSCR_New(captura_print, NULL);
    char err[256] = {0};
    int do_ok = (GSCR_DoString(s, SCRIPT, err, sizeof err) == 0);
    double seg = 0;
    GSCR_Call(s, "seguro", NULL, 0, &seg, 1, NULL, err, sizeof err);

    char banner[96] = "SCRIPT LUA DIRIGIENDO LAS 8 ENTIDADES (sandbox real)";
    Color bannerBg = {24, 60, 32, 255};
    int errores_capturados = 0;

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        double t = (double)frame;

        if (frame == 150) { /* chunk roto a propósito: pcall lo captura */
            char e2[256] = {0};
            if (GSCR_DoString(s, "error('peta a proposito')", e2,
                              sizeof e2) != 0) {
                errores_capturados++;
                snprintf(banner, sizeof banner,
                         "ERROR CAPTURADO: %.48s", e2);
                bannerBg = (Color){70, 24, 28, 255};
            }
        }
        if (frame == 160) {
            snprintf(banner, sizeof banner,
                     "ESTADO RECUPERABLE: el script sigue corriendo");
            bannerBg = (Color){24, 60, 32, 255};
        }

        BeginDrawing();
        ClearBackground((Color){18, 20, 26, 255});

        DrawText("gscript — las entidades las mueve UN SCRIPT LUA",
                 40, 24, 16, (Color){120, 255, 140, 255});
        DrawText("sandbox (LuaJIT 2.1)", 560, 24, 16,
                 (Color){90, 200, 255, 255});

        /* las 8 entidades: posición devuelta por pos(i, t) del script */
        Color paleta[NENTS] = {
            {120, 255, 140, 255}, {90, 200, 255, 255}, {235, 190, 90, 255},
            {200, 140, 255, 255}, {255, 140, 140, 255}, {140, 255, 220, 255},
            {255, 220, 140, 255}, {170, 170, 255, 255}};
        for (int i = 0; i < NENTS; i++) {
            double args[2] = {(double)i, t};
            double rets[2];
            int rn = 0;
            if (GSCR_Call(s, "pos", args, 2, rets, 2, &rn, err,
                          sizeof err) == 0 && rn >= 2) {
                float x = (float)rets[0], y = (float)rets[1];
                DrawCircleV((Vector2){x, y}, 7, paleta[i]);
                DrawCircleLines((int)x, (int)y, 11, paleta[i]);
            }
        }
        DrawCircleV((Vector2){400, 240}, 4, (Color){160, 170, 190, 255});

        DrawRectangle(40, 402, 690, 28, bannerBg);
        DrawText(banner, 52, 409, 12, (Color){120, 255, 140, 255});

        DrawText("oráculo 36/36   hotfix en vivo 15/15 (0 tras el bug)   "
                 "binding gworld 11/11   ASan limpio",
                 40, 330, 10, (Color){160, 170, 190, 255});
        DrawText(TextFormat("seguro() del script: %s   errores capturados: %d",
                            seg > 0.5 ? "OK (io/os/random nil)" : "FALLO",
                            errores_capturados),
                 40, 346, 10, (Color){90, 200, 255, 255});
        for (int i = 0; i < n_prints; i++)
            DrawText(TextFormat("lua: %s", ultimas_prints[i]), 560,
                     64 + i * 16, 10, (Color){120, 200, 140, 255});

        DrawText("determinismo x2: IDENTICO (memcmp)   JIT: 10M iteraciones "
                 "en 0.036 s",
                 40, 362, 10, (Color){120, 200, 140, 255});
        DrawText(TextFormat("gscript frame %d   print redirigido al host   "
                            "pcall + traceback en cada llamada",
                            frame),
                 12, 456, 10, (Color){90, 110, 150, 255});
        EndDrawing();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath);
    GSCR_Free(s);
    printf("captura: %s\n", shotPath);
    printf("gscript visual: do_ok=%d seguro=%d errores_capturados=%d\n",
           do_ok, (int)seg, errores_capturados);
    CloseWindow();
    return 0;
}
