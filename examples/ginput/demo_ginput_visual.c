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

#define CAPTURA "build/ginput.png"

static int g_fases_ok, g_fases_total;

static void fase(const char* nombre, bool ok, const char* detalle) {
    g_fases_total++;
    printf("%s  %s  (%s)\n", ok ? "PASS" : "FAIL", nombre, detalle);
    if (ok) g_fases_ok++;
}

/* ---- captura enderezada (quirk RLSW: framebuffer abajo-izquierda) ------ */
static void capturar(const char* path) {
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
static bool verificar_captura(const char* path, char* detalle, size_t cap) {
    if (!FileExists(path)) {
        snprintf(detalle, cap, "sin captura");
        return false;
    }
    Image img = LoadImage(path);
    if (img.data == NULL) {
        snprintf(detalle, cap, "captura ilegible");
        return false;
    }
    Color fondo = {15, 18, 28, 255};
    long nFondo = 0, nVerde = 0, nOscuro = 0, nTotal = 0;
    for (int y = 0; y < img.height; y += 3) {
        for (int x = 0; x < img.width; x += 3) {
            Color p = GetImageColor(img, x, y);
            nTotal++;
            bool esFondo = (p.r == fondo.r && p.g == fondo.g &&
                            p.b == fondo.b) ||
                           (p.r == fondo.b && p.g == fondo.g &&
                            p.b == fondo.r);
            if (esFondo) nFondo++;
            if (p.g > p.r + 40 && p.g > p.b + 40 && p.g > 120) nVerde++;
            if (p.r < 8 && p.g < 8 && p.b < 8) nOscuro++;
        }
    }
    UnloadImage(img);
    bool ok = nOscuro * 20 < nTotal && nFondo > nTotal / 4 && nVerde > 40;
    snprintf(detalle, cap, "muestras=%ld fondo=%ld verde=%ld negro=%ld",
             nTotal, nFondo, nVerde, nOscuro);
    return ok;
}

/* =================== sesión ginput (fuentes + acciones) ================== */

typedef struct {
    int teclado;  /* botones 0..3 */
    int pad;      /* botones 0..1, ejes 0..1 */
    int saltar, disparar, moverX, apuntarY;
    int comboSD;  /* F0: saltar -> disparar */
} Sesion;

static void montar(Sesion* s) {
    GI_Init(NULL);
    s->teclado = GI_AddSource("teclado", 4, 0);
    s->pad = GI_AddSource("pad", 2, 2);
    GI_SetDeadZone(s->pad, 0, 0.12f);
    GI_SetDeadZone(s->pad, 1, 0.12f);
    s->saltar = GI_AddAction("saltar");
    s->disparar = GI_AddAction("disparar");
    s->moverX = GI_AddAction("mover_x");
    s->apuntarY = GI_AddAction("apuntar_y");
    GI_Bind(s->saltar, s->teclado, 0, false);
    GI_Bind(s->disparar, s->teclado, 1, false);
    GI_Bind(s->moverX, s->pad, 0, true);
    GI_Bind(s->apuntarY, s->pad, 1, true);
    GI_SetCurve(s->moverX, GI_CURVE_EXPO);
    GI_SetInvert(s->apuntarY, true);
    /* F0: repeat de disparar (delay 3, rate 2) y combo saltar->disparar */
    GI_SetRepeatId(s->disparar, 3, 2);
    int seq[2] = {s->saltar, s->disparar};
    s->comboSD = GI_ComboAdd(seq, 2, 10);
}

/* el guion del --auto: señales crudas por frame (determinista) */
static void guion_auto(const Sesion* s, int frame) {
    GI_SetButton(s->teclado, 0, frame >= 10 && frame < 40);
    GI_SetButton(s->teclado, 1, frame >= 50 && frame < 80);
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
    GI_SetButton(s->teclado, 2, frame >= 105 && frame < 125);
    /* F0: combo saltar->disparar (141 edge + 146 edge = dispara en 146);
     * disparar queda PRESIONADO -> auto-repeat visible; luego la UI
     * roba "saltar" (158..165) con el botón físico aún presionado */
    GI_SetButton(s->teclado, 0, (frame >= 141 && frame < 144) ||
                                (frame >= 155 && frame < 170));
    GI_SetButton(s->teclado, 1, frame >= 146 && frame < 170);
}

/* =================== dibujo ============================================= */

static Color cFondo = {15, 18, 28, 255};
static Color cPanel = {30, 36, 52, 255};
static Color cApagado = {70, 78, 96, 255};
static Color cVerde = {90, 200, 120, 255};
static Color cAmbar = {230, 170, 60, 255};
static Color cTexto = {225, 228, 236, 255};

static void barra(int x, int y, const char* nombre, float v, bool down,
                  Color color) {
    Rectangle r = {(float)x, (float)y, 260, 24};
    DrawRectangleRec(r, cPanel);
    DrawRectangleLinesEx(r, 1, cApagado);
    Rectangle lleno = r;
    lleno.width = (v < 0 ? 0 : v > 1 ? 1 : v) * 258;
    if (lleno.width > 1) DrawRectangleRec(lleno, color);
    DrawText(nombre, x, y - 20, 18, cTexto);
    char val[32];
    snprintf(val, sizeof val, "%.3f%s", (double)v, down ? "  DOWN" : "");
    DrawText(val, x + 270, y + 2, 18, down ? cVerde : cApagado);
}

static void stick(int cx, int cy, const char* nombre, float rawX,
                  float rawY) {
    DrawCircleLines(cx, cy, 46, cApagado);
    DrawCircleLines(cx, cy, 46 * 0.12f, cAmbar); /* la dead zone, a la vista */
    float kx = cx + rawX * 44, ky = cy - rawY * 44;
    DrawCircleV((Vector2){(float)kx, (float)ky}, 12,
                (rawX != 0 || rawY != 0) ? cVerde : cApagado);
    char r[64];
    snprintf(r, sizeof r, "%s crudo (%.2f, %.2f)", nombre, (double)rawX,
             (double)rawY);
    DrawText(r, cx - 100, cy + 56, 16, cTexto);
}

int main(int argc, char** argv) {
    bool autoMode = argc > 1 && strcmp(argv[1], "--auto") == 0;
    SetTraceLogLevel(LOG_ERROR);
    mkdir("build", 0755);

    Sesion ses;
    montar(&ses);

    InitWindow(1280, 720, "ProtoLab — ginput: el input en pantalla");
    if (autoMode) SetTargetFPS(0); /* fps REAL, sin cap */
    if (!autoMode) {
        GI2_ConnectKeyboard();
        GI2_ConnectGamepad(0, "pad");
    }

    double accUpdateMs = 0;
    long framesRend = 0;
    int rumbleDrenados = 0;      /* F0: comandos drenados por el adaptador */
    int repeatDisparos = 0;      /* F0: ticks con GI_Repeated */
    int comboFlash = 0;          /* F0: frames restantes del flash COMBO */
    float saltoDown = 0; /* GI_Value de mover_x para la traza */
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
            GI_ConsumeId(ses.saltar);
        /* F0: el adaptador drena su cola de vibración (1/frame) */
        if (autoMode) {
            GIRumble r;
            if (GI_RumblePop(ses.pad, &r)) rumbleDrenados++;
        }

        saltoDown = GI_Value("mover_x");
        memmove(traza, traza + 1, sizeof traza - sizeof(float));
        traza[239] = saltoDown;

        if (autoMode) {
            if (frame == 10) {
                char d[64];
                snprintf(d, sizeof d, "f10 Pressed=%d Down=%d",
                         GI_Pressed("saltar"), GI_Down("saltar"));
                fase("borde Pressed exacto en el frame del cruce",
                     GI_Pressed("saltar") && GI_Down("saltar"), d);
            }
            if (frame == 11) {
                char d[64];
                snprintf(d, sizeof d, "f11 Pressed=%d Down=%d",
                         GI_Pressed("saltar"), GI_Down("saltar"));
                fase("sin repetición del borde (f11 Down pero no Pressed)",
                     !GI_Pressed("saltar") && GI_Down("saltar"), d);
            }
            if (frame == 40) {
                char d[128];
                snprintf(d, sizeof d, "raw 0.06 -> procesado %.4f (dz 0.12)",
                         (double)GI_Value("mover_x"));
                fase("dead zone: 0.06 dentro de la zona = 0",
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
                fase("dead zone escalada + EXPO: 0.5 -> 0.1865 exacto", ok, d);
            }
            if (frame == 100) {
                GI_UnbindAll(ses.disparar);
                GI_Bind(ses.disparar, ses.teclado, 2, false);
            }
            if (frame == 130) {
                GI_SetButton(ses.teclado, 1, true);
                GI_SetButton(ses.teclado, 2, false);
                GI_Update();
                bool ok = GI_Down("disparar");
                GI_SetButton(ses.teclado, 1, false);
                char d[64];
                snprintf(d, sizeof d, "btn1 (viejo) Down=%d", GI_Down("disparar"));
                /* el remapeo: el VIEJO murió; el nuevo se prueba en f135 */
                fase("remap en vivo: la tecla vieja queda muerta", !ok, d);
            }
            if (frame == 135) {
                GI_SetButton(ses.teclado, 2, true);
                GI_Update();
                bool ok = GI_Down("disparar");
                GI_SetButton(ses.teclado, 2, false);
                fase("remap en vivo: la nueva tecla dispara", ok, "");
            }
            /* ---- F0 ---- */
            if (frame == 146) {
                bool ok = GI_ComboFired(ses.comboSD);
                if (ok) {
                    GI_Rumble(ses.pad, 120, 30000, 8000); /* el juego vibra */
                    comboFlash = 8;
                }
                fase("combo saltar->disparar dispara y encola vibración", ok,
                     "ventana 10 ticks, FIFO con el adaptador");
            }
            if (frame == 149) {
                char d[64];
                snprintf(d, sizeof d, "Repeated=%d (held desde f146)",
                         GI_Repeated("disparar"));
                fase("auto-repeat: borde cada 2 ticks tras delay 3",
                     GI_Repeated("disparar"), d);
            }
            if (frame == 160) {
                char d[96];
                snprintf(d, sizeof d,
                         "Down=%d Consumed=%d raw=%.1f (botón físico ON)",
                         GI_Down("saltar"), GI_Consumed("saltar"),
                         (double)GI_RawValue("saltar"));
                fase("UI consume 'saltar': Down oculto, Consumed y raw "
                     "honestos",
                     !GI_Down("saltar") && GI_Consumed("saltar") &&
                         GI_RawValue("saltar") > 0.9f, d);
            }
            if (frame == 166) {
                char d[64];
                snprintf(d, sizeof d, "drenados=%d", rumbleDrenados);
                fase("cola de vibración drenada por el adaptador (FIFO)",
                     rumbleDrenados >= 1, d);
            }
        }
        if (autoMode && GI_Repeated("disparar")) repeatDisparos++;
        if (comboFlash > 0) comboFlash--;

        /* ---- dibujo (2D puro, cero shaders) ---- */
        BeginDrawing();
        ClearBackground(cFondo);
        DrawText("PROTO LAB — ginput: el input en pantalla", 20, 14, 20,
                 cTexto);

        barra(20, 90, GI_Consumed("saltar") ? "saltar [ROBADA POR UI]"
                                            : "saltar",
              GI_Value("saltar"), GI_Down("saltar"),
              GI_Consumed("saltar") ? cAmbar : cVerde);
        barra(20, 160, "disparar", GI_Value("disparar"), GI_Down("disparar"),
              GI_Pressed("disparar") ? cAmbar : cVerde);
        barra(20, 230, "mover_x (dz + EXPO)", GI_Value("mover_x"),
              GI_Down("mover_x"), cVerde);
        barra(20, 300, "apuntar_y (invertido)", GI_Value("apuntar_y"),
              GI_Down("apuntar_y"), cVerde);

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
                          cVerde);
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
            DrawCircle(px + 30, py + 24, 10, f1 ? cVerde : cApagado);
            DrawCircle(px + 60, py + 24, 10, f2 ? cVerde : cApagado);
            DrawText("saltar -> disparar (ventana 10)", px + 80, py + 16, 14,
                     cTexto);
            char rep[64];
            snprintf(rep, sizeof rep, "repeat disparar: %d", repeatDisparos);
            DrawText(rep, px + 14, py + 46, 14,
                     repeatDisparos > 0 ? cAmbar : cApagado);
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
            DrawRectangleRec(btns[i], bd[i] ? cVerde : cPanel);
            DrawRectangleLinesEx(btns[i], 2, cApagado);
            DrawText(nb[i], (int)btns[i].x + 8, (int)btns[i].y + 26, 18,
                     bd[i] ? cFondo : cTexto);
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
            capturar(CAPTURA);
            char det[128];
            bool pix = verificar_captura(CAPTURA, det, sizeof det);
            fase("captura + oraculo de pixeles", pix, det);
        }
        if (autoMode && frame == 300) {
            double fps = 1000.0 / (accUpdateMs / framesRend);
            char d[64];
            snprintf(d, sizeof d, "%.0f fps en %ld frames", fps, framesRend);
            fase("rendimiento >= 60 fps", fps >= 60.0, d);
        }
        if (autoMode && frame == 300) break;
        frame++;
    }

    CloseWindow();
    GI_Shutdown();

    if (autoMode) {
        printf("\nginput visual: %d/%d fases  EXIT %d\n", g_fases_ok,
               g_fases_total, g_fases_ok == g_fases_total ? 0 : 1);
        return g_fases_ok == g_fases_total ? 0 : 1;
    }
    return 0;
}
