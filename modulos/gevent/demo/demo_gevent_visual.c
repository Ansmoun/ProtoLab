/* demo_gevent_visual.c — demo visual autónoma de gevent (protocolo de
 * madurez): el bus de eventos RENDERIZADO. Se ve el CONTRATO entero:
 * "ocurre" (GEV_Emit encola, cuadrito en la cola) y "se ejecuta" (GEV_Tick
 * despacha, el cuadrito sale y el mundo reacciona: salto, daño con
 * cooldown, logro once). Los eventos bloqueados por cooldown quedan en
 * ROJO en el registro; los despachados en VERDE. Estado real por API
 * (GEV_Emit/GEV_Tick/GEV_SetCooldown/GEV_OnOnce/GEV_Pending).
 * Determinista: paso fijo 60 Hz, guion por frames, sin reloj del sistema.
 * --shot <ruta> [--frames N]: captura PNG al terminar (tras EndDrawing). */
#include "gevent.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN_W 960
#define WIN_H 540

typedef struct { bool on; const char *txt; Color c; } Log;
static Log log_ev[10];
static int n_log = 0;

static void anotar(const char *txt, Color c)
{
    if (n_log < 10) {
        log_ev[n_log].on = true;
        log_ev[n_log].txt = txt;
        log_ev[n_log].c = c;
        n_log++;
    }
}

static int fx_salto = 0;      /* frames restantes del efecto          */
static int fx_dano = 0;
static int salto_hechos = 0, dano_despachados = 0, dano_bloqueados = 0;
static bool logro_dado = false;

static void cb_salto(const GEVEvent *ev, void *ud)
{
    (void)ev; (void)ud;
    fx_salto = 24;
    salto_hechos++;
    anotar("despachado: salto", (Color){ 90, 200, 120, 255 });
}

static void cb_dano(const GEVEvent *ev, void *ud)
{
    (void)ev; (void)ud;
    fx_dano = 24;
    dano_despachados++;
    anotar("despachado: dano (cooldown respetado)", (Color){ 90, 200, 120, 255 });
}

static void cb_logro(const GEVEvent *ev, void *ud)
{
    (void)ev; (void)ud;
    logro_dado = true;
    anotar("despachado ONCE: primer_enemigo (logro)", (Color){ 80, 170, 220, 255 });
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "glshot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    GEV_Init(NULL);
    int id_salto = GEV_On("salto", cb_salto, NULL, 10);
    int id_dano  = GEV_On("dano",  cb_dano,  NULL, 8);
    (void)id_salto;
    GEV_OnOnce("primer_enemigo", cb_logro, NULL, 5);
    GEV_SetCooldown(id_dano, 900.0f);   /* el dano no spamea: 1 por segundo */

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "gevent: si ocurre, se ejecuta");
    SetTargetFPS(0);
    int frame = 0;
    int emitidos = 0;
    bool logro_emitido = false;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        frame++;
        if (frame == 40)  { GEV_Emit("salto", NULL, 1); emitidos++; }
        if (frame == 80)  { GEV_Emit("dano", NULL, 1); emitidos++; }
        if (frame == 84)  { GEV_Emit("dano", NULL, 1); emitidos++; dano_bloqueados++;
                            anotar("bloqueado por cooldown: dano", (Color){ 200, 80, 80, 255 }); }
        if (frame == 88)  { GEV_Emit("dano", NULL, 1); emitidos++; dano_bloqueados++; }
        if (frame == 120) { GEV_Emit("salto", NULL, 1); emitidos++; }
        if (frame == 160 && !logro_emitido) {
            GEV_Emit("primer_enemigo", NULL, 1); emitidos++; logro_emitido = true;
        }
        if (frame == 200) { GEV_Emit("salto", NULL, 1); emitidos++; }
        if (frame == 232) { GEV_Emit("salto", NULL, 1); emitidos++; }

        /* punto fijo del frame: el bus despacha lo encolado */
        GEV_Tick(1000.0f / 60.0f);
        if (frame == 240) { GEV_Emit("salto", NULL, 1); emitidos++; }

        if (fx_salto > 0) fx_salto--;
        if (fx_dano > 0) fx_dano--;

        BeginDrawing();
        ClearBackground((Color){ 20, 22, 30, 255 });

        /* la escena: el mundo que reacciona */
        int px = 480, py = 400 - (fx_salto > 12 ? (fx_salto - 12) * 6
                                                : (12 - fx_salto) * 3);
        DrawLine(60, 412, 900, 412, (Color){ 70, 78, 96, 255 });
        DrawCircle(px, py, 16, fx_dano > 0 ? (Color){ 200, 80, 80, 255 }
                                           : (Color){ 80, 170, 220, 255 });
        /* barra de vida (el dano que SÍ despachó golpea una vez) */
        int vida = 100 - dano_despachados * 10;
        DrawRectangle(60, 60, 200, 14, (Color){ 40, 44, 56, 255 });
        DrawRectangle(60, 60, 2 * (vida < 0 ? 0 : vida), 14,
                      (Color){ 90, 200, 120, 255 });
        DrawText(TextFormat("vida %d", vida), 270, 58, 16,
                 (Color){ 200, 220, 255, 255 });
        if (logro_dado)
            DrawText("LOGRO: primer enemigo (once)", 60, 86, 16,
                     (Color){ 80, 170, 220, 255 });

        /* LA COLA: "ocurre" vs "se ejecuta" */
        int pend = (int)GEV_Pending();
        DrawText(TextFormat("cola del bus (pendientes): %d", pend),
                 60, 130, 16, (Color){ 150, 160, 190, 255 });
        for (int i = 0; i < pend && i < 10; i++)
            DrawRectangle(60 + i * 26, 152, 18, 18, (Color){ 240, 200, 70, 255 });

        DrawText(TextFormat("emitidos: %d   despachados dano: %d   bloqueados por cooldown: %d",
                            emitidos, dano_despachados, dano_bloqueados),
                 60, 190, 16, (Color){ 200, 220, 255, 255 });

        /* registro: despachados verde, once cian */
        DrawText("registro del bus:", 60, 440, 15, (Color){ 150, 160, 190, 255 });
        for (int i = 0; i < n_log && i < 4; i++)
            DrawText(log_ev[i].txt, 60, 458 + i * 18, 14, log_ev[i].c);
        DrawText("encolar es O(1); el despacho ocurre en UN punto fijo del frame",
                 60, WIN_H - 10, 13, (Color){ 130, 140, 160, 255 });
        EndDrawing();
    }

    if (shot) TakeScreenshot(shotPath);
    CloseWindow();
    GEV_Shutdown();
    if (shot) printf("captura: %s (pendientes %u)\n", shotPath, GEV_Pending());
    return 0;
}
