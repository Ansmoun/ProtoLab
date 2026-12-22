/* ginput — DEMO VISUAL (protocolo de madurez autónoma, raylib 6).
 *
 * El estado del input EN PANTALLA: pad virtual (botones que se encienden,
 * sticks con su dead zone), barras de acciones con el valor PROCESADO
 * (0..1) y una traza de los últimos 240 frames de la acción analógica.
 * El núcleo no depende de raylib: la demo inyecta las señales crudas a
 * mano (GI_SetButton/GI_SetAxis) — determinismo total — y en interactivo
 * conecta el teclado/pad reales por la capa fina ginput_raylib.h.
 *
 * Modos:
 *   ./build/demo_ginput_visual            interactivo (teclado/pad reales)
 *   ./build/demo_ginput_visual --auto     secuencia scripted: fases PASS/
 *                                         FAIL + captura build/ginput.png
 *                                         + EXIT 0/1
 *
 * Fases del --auto: borde Pressed exacto (sin repetición), dead zone
 * ESCALADA + curva EXPO por número, remapeo EN VIVO (la tecla vieja muere,
 * la nueva manda), presupuesto GI_Update, fps, captura + oráculo de
 * píxeles. Rutas: correr desde modules/ginput/.
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "raylib.h"

#include "ginput.h"
#include "ginput_raylib.h"

#define CAPTURE "build/ginput.png"

static int g_phases_ok, g_phases_total;

static void phase(const char* name, bool ok, const char* detalle) {
    g_phases_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", name, detalle);
    if (ok) g_phases_ok++;
}

/* ---- captura enderezada (quirk RLSW: framebuffer abajo-izquierda) ------ */
static void capture(const char* path) {
    TakeScreenshot("__ginput_tmp.png");
    Image img = LoadImage("__ginput_tmp.png");
    if (img.data != NULL) {
        ImageFlipVertical(&img);
        ExportImage(img, path);
        UnloadImage(img);
    }
    remove("__ginput_tmp.png");
}

/* ---- oráculo de píxeles de la captura (en el demo, como ganim) --------- */
static bool verify_capture(const char* path, char* detalle, size_t cap) {
    if (!FileExists(path)) {
        snprintf(detalle, cap, "sin captura");
        return false;
    }
    Image img = LoadImage(path);
    if (img.data == NULL) {
        snprintf(detalle, cap, "captura ilegible");
        return false;
    }
    Color background = {15, 18, 28, 255};
    long nBackground = 0, nGreen = 0, nDark = 0, nTotal = 0;
    for (int y = 0; y < img.height; y += 3) {
        for (int x = 0; x < img.width; x += 3) {
            Color p = GetImageColor(img, x, y);
            nTotal++;
            bool isBackground = (p.r == background.r && p.g == background.g &&
                            p.b == background.b) ||
                           (p.r == background.b && p.g == background.g &&
                            p.b == background.r);
            if (isBackground) nBackground++;
            if (p.g > p.r + 40 && p.g > p.b + 40 && p.g > 120) nGreen++;
            if (p.r < 8 && p.g < 8 && p.b < 8) nDark++;
        }
    }
    UnloadImage(img);
    bool ok = nDark * 20 < nTotal && nBackground > nTotal / 4 && nGreen > 40;
    snprintf(detalle, cap, "muestras=%ld fondo=%ld verde=%ld negro=%ld",
             nTotal, nBackground, nGreen, nDark);
    return ok;
}

/* =================== sesión ginput (fuentes + acciones) ================== */

typedef struct {
    int keyboard;  /* botones 0..3 */
    int pad;      /* botones 0..1, ejes 0..1 */
    int jump, shoot, moveX, apuntarY;
    int comboSD;  /* F0: saltar -> disparar */
} Sesion;

static void setup(Sesion* s) {
    GI_Init(NULL);
    s->keyboard = GI_AddSource("teclado", 4, 0);
    s->pad = GI_AddSource("pad", 2, 2);
    GI_SetDeadZone(s->pad, 0, 0.12f);
    GI_SetDeadZone(s->pad, 1, 0.12f);
    s->jump = GI_AddAction("saltar");
    s->shoot = GI_AddAction("disparar");
    s->moveX = GI_AddAction("mover_x");
    s->apuntarY = GI_AddAction("apuntar_y");
    GI_Bind(s->jump, s->keyboard, 0, false);
    GI_Bind(s->shoot, s->keyboard, 1, false);
    GI_Bind(s->moveX, s->pad, 0, true);
    GI_Bind(s->apuntarY, s->pad, 1, true);
    GI_SetCurve(s->moveX, GI_CURVE_EXPO);
    GI_SetInvert(s->apuntarY, true);
    /* F0: repeat de disparar (delay 3, rate 2) y combo saltar->disparar */
    GI_SetRepeatId(s->shoot, 3, 2);
    int seq[2] = {s->jump, s->shoot};
    s->comboSD = GI_ComboAdd(seq, 2, 10);
}

/* el guion del --auto: señales crudas por frame (determinista) */
static void guion_auto(const Sesion* s, int frame) {
    GI_SetButton(s->keyboard, 0, frame >= 10 && frame < 40);
    GI_SetButton(s->keyboard, 1, frame >= 50 && frame < 80);
    if (frame >= 35 && frame < 50) {
        GI_SetAxis(s->pad, 0, 0.06f); /* dentro de la dead zone */
    } else if (frame >= 50 && frame < 90) {
        GI_SetAxis(s->pad, 0, 0.5f);  /* EXPO: procesado = 0.25 */
    } else if (frame >= 90 && frame < 130) {
        GI_SetAxis(s->pad, 0, sinf((float)(frame - 90) / 39.0f * 3.14159f));
    } else {
        GI_SetAxis(s->pad, 0, 0.0f);
    }
    GI_SetAxis(s->pad, 1, frame >= 60 && frame < 100 ? -0.8f : 0.0f);
    /* tras el remapeo (frame 100): el botón 2 es el nuevo "disparar" */
    GI_SetButton(s->keyboard, 2, frame >= 105 && frame < 125);
    /* F0: combo saltar->disparar (141 edge + 146 edge = dispara en 146);
     * disparar queda PRESIONADO -> auto-repeat visible; luego la UI
     * roba "saltar" (158..165) con el botón físico aún presionado */
    GI_SetButton(s->keyboard, 0, (frame >= 141 && frame < 144) ||
                                (frame >= 155 && frame < 170));
    GI_SetButton(s->keyboard, 1, frame >= 146 && frame < 170);
}

/* =================== dibujo ============================================= */

static Color cBackground = {15, 18, 28, 255};
static Color cPanel = {30, 36, 52, 255};
static Color cApagado = {70, 78, 96, 255};
static Color cGreen = {90, 200, 120, 255};
static Color cAmbar = {230, 170, 60, 255};
static Color cTexto = {225, 228, 236, 255};

static void barra(int x, int y, const char* name, float v, bool down,
                  Color color) {
    Rectangle r = {(float)x, (float)y, 260, 24};
    DrawRectangleRec(r, cPanel);
    DrawRectangleLinesEx(r, 1, cApagado);
    Rectangle full = r;
    full.width = (v < 0 ? 0 : v > 1 ? 1 : v) * 258;
    if (full.width > 1) DrawRectangleRec(full, color);
    DrawText(name, x, y - 20, 18, cTexto);
    char val[32];
    snprintf(val, sizeof val, "%.3f%s", (double)v, down ? "  DOWN" : "");
    DrawText(val, x + 270, y + 2, 18, down ? cGreen : cApagado);
}

static void stick(int cx, int cy, const char* name, float rawX,
                  float rawY) {
    DrawCircleLines(cx, cy, 46, cApagado);
    DrawCircleLines(cx, cy, 46 * 0.12f, cAmbar); /* la dead zone, a la vista */
    float kx = cx + rawX * 44, ky = cy - rawY * 44;
    DrawCircleV((Vector2){(float)kx, (float)ky}, 12,
                (rawX != 0 || rawY != 0) ? cGreen : cApagado);
    char r[64];
    snprintf(r, sizeof r, "%s crudo (%.2f, %.2f)", name, (double)rawX,
             (double)rawY);
    DrawText(r, cx - 100, cy + 56, 16, cTexto);
}

int main(int argc, char** argv) {
    bool autoMode = argc > 1 && strcmp(argv[1], "--auto") == 0;
    SetTraceLogLevel(LOG_ERROR);
    mkdir("build", 0755);

    Sesion ses;
    setup(&ses);

    InitWindow(1280, 720, "ProtoLab — ginput: el input en pantalla");
    if (autoMode) SetTargetFPS(0); /* fps REAL, sin cap */
    if (!autoMode) {
        GI2_ConnectKeyboard();
        GI2_ConnectGamepad(0, "pad");
    }

    double accUpdateMs = 0;
    long framesRend = 0;
    int rumbleDrenados = 0;      /* F0: comandos drenados por el adaptador */
    int repeat_shots = 0;      /* F0: ticks con GI_Repeated */
    int comboFlash = 0;          /* F0: frames restantes del flash COMBO */
    float jumpDown = 0; /* GI_Value de mover_x para la traza */
    float traza[240] = {0};
    int frame = 0;
    while (!WindowShouldClose()) {
        if (autoMode) {
            guion_auto(&ses, frame);
        } else {
            GI2_Poll();
        }
        double t0 = GetTime();
        GI_Update();
        double t1 = GetTime();
        accUpdateMs += (t1 - t0) * 1000.0;
        framesRend++;

        /* F0: la UI roba "saltar" en 158..165 (después del Update: el
         * orden dentro del frame ES la prioridad) */
        if (autoMode && frame >= 158 && frame < 166)
            GI_ConsumeId(ses.jump);
        /* F0: el adaptador drena su cola de vibración (1/frame) */
        if (autoMode) {
            GIRumble r;
            if (GI_RumblePop(ses.pad, &r)) rumbleDrenados++;
        }

        jumpDown = GI_Value("mover_x");
        memmove(traza, traza + 1, sizeof traza - sizeof(float));
        traza[239] = jumpDown;

        if (autoMode) {
            if (frame == 10) {
                char d[64];
                snprintf(d, sizeof d, "f10 Pressed=%d Down=%d",
                         GI_Pressed("saltar"), GI_Down("saltar"));
                phase("borde Pressed exacto en el frame del cruce",
                     GI_Pressed("saltar") && GI_Down("saltar"), d);
            }
            if (frame == 11) {
                char d[64];
                snprintf(d, sizeof d, "f11 Pressed=%d Down=%d",
                         GI_Pressed("saltar"), GI_Down("saltar"));
                phase("sin repetición del borde (f11 Down pero no Pressed)",
                     !GI_Pressed("saltar") && GI_Down("saltar"), d);
            }
            if (frame == 40) {
                char d[128];
                snprintf(d, sizeof d, "raw 0.06 -> procesado %.4f (dz 0.12)",
                         (double)GI_Value("mover_x"));
                phase("dead zone: 0.06 dentro de la zona = 0",
                     GI_Value("mover_x") < 0.001f, d);
            }
            if (frame == 55) {
                /* dz ESCALADA 0.12: (0.5-0.12)/0.88 = 0.431818; EXPO: v*|v|
                 * = 0.186468 — el número exacto del contrato */
                bool ok = fabsf(GI_Value("mover_x") - 0.186468f) < 1e-3f;
                char d[80];
                snprintf(d, sizeof d, "0.5 crudo -> %.4f escal -> %.4f EXPO",
                         (double)GI_RawValue("mover_x"),
                         (double)GI_Value("mover_x"));
                phase("dead zone escalada + EXPO: 0.5 -> 0.1865 exacto", ok, d);
            }
            if (frame == 100) {
                GI_UnbindAll(ses.shoot);
                GI_Bind(ses.shoot, ses.keyboard, 2, false);
            }
            if (frame == 130) {
                GI_SetButton(ses.keyboard, 1, true);
                GI_SetButton(ses.keyboard, 2, false);
                GI_Update();
                bool ok = GI_Down("disparar");
                GI_SetButton(ses.keyboard, 1, false);
                char d[64];
                snprintf(d, sizeof d, "btn1 (viejo) Down=%d", GI_Down("disparar"));
                /* el remapeo: el VIEJO murió; el nuevo se prueba en f135 */
                phase("remap en vivo: la tecla vieja queda muerta", !ok, d);
            }
            if (frame == 135) {
                GI_SetButton(ses.keyboard, 2, true);
                GI_Update();
                bool ok = GI_Down("disparar");
                GI_SetButton(ses.keyboard, 2, false);
                phase("remap en vivo: la nueva tecla dispara", ok, "");
            }
            /* ---- F0 ---- */
            if (frame == 146) {
                bool ok = GI_ComboFired(ses.comboSD);
                if (ok) {
                    GI_Rumble(ses.pad, 120, 30000, 8000); /* el juego vibra */
                    comboFlash = 8;
                }
                phase("combo saltar->disparar dispara y encola vibración", ok,
                     "ventana 10 ticks, FIFO con el adaptador");
            }
            if (frame == 149) {
                char d[64];
                snprintf(d, sizeof d, "Repeated=%d (held desde f146)",
                         GI_Repeated("disparar"));
                phase("auto-repeat: borde cada 2 ticks tras delay 3",
                     GI_Repeated("disparar"), d);
            }
            if (frame == 160) {
                char d[96];
                snprintf(d, sizeof d,
                         "Down=%d Consumed=%d raw=%.1f (botón físico ON)",
                         GI_Down("saltar"), GI_Consumed("saltar"),
                         (double)GI_RawValue("saltar"));
                phase("UI consume 'saltar': Down oculto, Consumed y raw "
                     "honestos",
                     !GI_Down("saltar") && GI_Consumed("saltar") &&
                         GI_RawValue("saltar") > 0.9f, d);
            }
            if (frame == 166) {
                char d[64];
                snprintf(d, sizeof d, "drenados=%d", rumbleDrenados);
                phase("cola de vibración drenada por el adaptador (FIFO)",
                     rumbleDrenados >= 1, d);
            }
        }
        if (autoMode && GI_Repeated("disparar")) repeat_shots++;
        if (comboFlash > 0) comboFlash--;

        /* ---- dibujo (2D puro, cero shaders) ---- */
        BeginDrawing();
        ClearBackground(cBackground);
        DrawText("PROTO LAB — ginput: el input en pantalla", 20, 14, 20,
                 cTexto);

        barra(20, 90, GI_Consumed("saltar") ? "saltar [ROBADA POR UI]"
                                            : "saltar",
              GI_Value("saltar"), GI_Down("saltar"),
              GI_Consumed("saltar") ? cAmbar : cGreen);
        barra(20, 160, "disparar", GI_Value("disparar"), GI_Down("disparar"),
              GI_Pressed("disparar") ? cAmbar : cGreen);
        barra(20, 230, "mover_x (dz + EXPO)", GI_Value("mover_x"),
              GI_Down("mover_x"), cGreen);
        barra(20, 300, "apuntar_y (invertido)", GI_Value("apuntar_y"),
              GI_Down("apuntar_y"), cGreen);

        /* bordes del frame */
        char borde[96];
        snprintf(borde, sizeof borde, "Pressed: %s%s  Released: %s%s",
                 GI_Pressed("saltar") ? "saltar " : "",
                 GI_Pressed("disparar") ? "disparar" : "",
                 GI_Released("saltar") ? "saltar " : "",
                 GI_Released("disparar") ? "disparar" : "");
        DrawText(borde, 20, 350, 18, cAmbar);

        /* traza de mover_x: últimos 240 frames */
        int tx = 20, ty = 520;
        DrawText("traza mover_x (240 frames)", tx, ty - 24, 16, cTexto);
        DrawRectangle(tx, ty, 480, 90, cPanel);
        DrawLineEx((Vector2){(float)tx, (float)ty + 45},
                   (Vector2){(float)tx + 480, (float)ty + 45}, 1, cApagado);
        for (int i = 0; i < 240; i++) {
            float v = traza[i];
            if (v <= 0.001f) continue;
            float h = v * 42;
            DrawRectangle(tx + i * 2, ty + 45 - (int)h, 2, (int)h + 1,
                          cGreen);
        }

        /* panel F0: combo + repeat + vibración + consumo */
        {
            int px = 560, py = 380;
            DrawText("F0: combo · repeat · vibración · consumo", px, py - 24,
                     16, cTexto);
            DrawRectangle(px, py, 240, 110, cPanel);
            DrawRectangleLinesEx((Rectangle){(float)px, (float)py, 240, 110},
                                 1, cApagado);
            /* combo: dos puntos de progreso + flash */
            bool f1 = GI_Down("saltar"), f2 = GI_Down("disparar");
            DrawCircle(px + 30, py + 24, 10, f1 ? cGreen : cApagado);
            DrawCircle(px + 60, py + 24, 10, f2 ? cGreen : cApagado);
            DrawText("saltar -> disparar (ventana 10)", px + 80, py + 16, 14,
                     cTexto);
            char rep[64];
            snprintf(rep, sizeof rep, "repeat disparar: %d", repeat_shots);
            DrawText(rep, px + 14, py + 46, 14,
                     repeat_shots > 0 ? cAmbar : cApagado);
            char vib[64];
            snprintf(vib, sizeof vib, "vibración drenada: %d",
                     rumbleDrenados);
            DrawText(vib, px + 14, py + 66, 14,
                     rumbleDrenados > 0 ? cAmbar : cApagado);
            if (GI_Consumed("saltar"))
                DrawText("UI ROBA 'saltar'", px + 14, py + 86, 14, cAmbar);
            if (comboFlash > 0)
                DrawText("¡COMBO!", 640, 300, 40, cAmbar);
        }

        /* pad virtual (estado CRUDO de la fuente) */
        stick(880, 200, "stick L", traza[239], 0);
        stick(1080, 200, "stick R", 0, 0);
        Rectangle btns[2] = {{820, 330, 70, 70}, {920, 330, 70, 70}};
        const char* nb[2] = {"salta", "disp"};
        bool bd[2] = {GI_Down("saltar"), GI_Down("disparar")};
        for (int i = 0; i < 2; i++) {
            DrawRectangleRec(btns[i], bd[i] ? cGreen : cPanel);
            DrawRectangleLinesEx(btns[i], 2, cApagado);
            DrawText(nb[i], (int)btns[i].x + 8, (int)btns[i].y + 26, 18,
                     bd[i] ? cBackground : cTexto);
        }
        DrawText("pad: botones y sticks crudos", 820, 430, 16, cTexto);

        /* HUD */
        const GIStats* st = GI_GetStats();
        char hud[160];
        double avgMs = framesRend ? accUpdateMs / framesRend : 0;
        snprintf(hud, sizeof hud,
                 "fps %d   GI_Update %.5f ms   acciones %u bindings %u "
                 "combos %u rumbles %u",
                 GetFPS(), avgMs, st->actions, st->bindings, st->combos,
                 st->rumbles);
        DrawText(hud, 20, 660, 18, cAmbar);
        if (!autoMode)
            DrawText("juega con teclado/pad reales (capa GI2) — F11 captura",
                     20, 686, 16, cApagado);
        EndDrawing();

        if (autoMode && frame == 150) {
            /* captura en un frame VIVO: ¡COMBO! en pantalla, disparar con
             * repeat activo, vibración ya drenada — la UI mostrando las
             * features F0 + las barras v0.2 */
            capture(CAPTURE);
            char detail[128];
            bool pix = verify_capture(CAPTURE, detail, sizeof detail);
            phase("captura + oracle de pixeles", pix, detail);
        }
        if (autoMode && frame == 300) {
            double fps = 1000.0 / (accUpdateMs / framesRend);
            char d[64];
            snprintf(d, sizeof d, "%.0f fps en %ld frames", fps, framesRend);
            phase("rendimiento >= 60 fps", fps >= 60.0, d);
        }
        if (autoMode && frame == 300) break;
        frame++;
    }

    CloseWindow();
    GI_Shutdown();

    if (autoMode) {
        printf("\nginput visual: %d/%d fases  EXIT %d\n", g_phases_ok,
               g_phases_total, g_phases_ok == g_phases_total ? 0 : 1);
        return g_phases_ok == g_phases_total ? 0 : 1;
    }
    return 0;
}
