/* gmotor — demo visual (protocolo de madurez BRAVO).
 *
 * El motor REAL renderizado por API pública: GM_Tick con dt del host
 * guionizado (el loop por defecto REEMPLAZADO a mano, como manda el
 * contrato), GM_Draw con alpha, y el frame compuesto por el plan
 * declarativo GMF (capas ejecutadas en orden de declaración).
 *
 * Guion determinista por frames (paso fijo 60 Hz):
 *   f1      : primer dt anulado (first_dt_zero, 0 updates)
 *   f40-42  : dt=4.5 pasos → multi-update visible (4 updates)
 *   f80     : dt=8.5 pasos → espiral cortada en el techo 5, deuda
 *             descartada (callback error, columna roja)
 *   f100    : GM_Snapshot del motor (104 B, punto de retorno)
 *   f120    : GM_Restore bit-exacto → el host rebobina su mundo y la
 *             tira marca en violeta los 20 frames deshechos (F0, H2)
 *   f150/180: GM_Quit VETADO por el callback (contado, el motor sigue)
 *   resto   : dt = 1 paso normal, bola rebotando interpolada por alpha
 *
 * Servicios declarativos (F0): 2 servicios corren 1×/Tick tras los
 * updates; el HUD muestra el contador stats.services.
 *
 * La captura (--shot) se toma tras el loop del último frame: la tira
 * conserva TODA la historia de 240 frames y el registro de eventos es
 * permanente, así el guion completo queda en la foto.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

#include "gmotor.h"
#include "gmotor_frame.h"

#define WIN_W 960
#define WIN_H 540
#define FRAMES 240
#define HIST_FRAMES FRAMES

typedef struct {
    /* estado del juego (update con paso fijo) */
    double x, v;
    double render_x;
    int    bounces;

    /* historia por frame (tira) */
    int    upd[HIST_FRAMES];
    int    espiral[HIST_FRAMES];
    int    revertido[HIST_FRAMES];
    int    n_hist;

    /* F0: snapshot/restore del motor + estado propio del host */
    unsigned char snap[128];
    double snap_x, snap_v;
    int    f_snap, f_restore;

    /* servicios declarativos (F0): llamadas acumuladas del host */
    long long svc_llamadas;
    int       svc_n;

    /* registro de eventos permanente */
    char   ev[8][96];
    Color  ev_color[8];
    int    n_ev;

    /* observables para el HUD */
    double alpha_last;
    int    vetos;
    int    order_faithful;
} World;

static void ev_push(World* w, const char* txt, Color c)
{
    if (w->n_ev < 8) {
        snprintf(w->ev[w->n_ev], sizeof w->ev[w->n_ev], "%.90s", txt);
        w->ev_color[w->n_ev] = c;
        w->n_ev++;
    }
}

/* Servicios F0 (orden = declaración): corren 1×/Tick tras los updates,
 * también con 0 updates. Solo observan: el estado del juego es del host. */
static void svc_telemetria(GMotor* m, int updates, void* ud)
{
    (void)m; (void)updates;
    ((World*)ud)->svc_llamadas++;
}

static void svc_guardia(GMotor* m, int updates, void* ud)
{
    (void)m; (void)updates;
    ((World*)ud)->svc_llamadas++;
}

static void game_update(GMotor* m, double dt, void* ud)
{
    (void)m;
    World* w = (World*)ud;
    w->x += w->v * dt;
    if (w->x >= 1.0) { w->x = 2.0 - w->x; w->v = -w->v; w->bounces++; }
    else if (w->x <= 0.0) { w->x = -w->x; w->v = -w->v; w->bounces++; }
}

static void game_render(GMotor* m, double alpha, void* ud)
{
    (void)m;
    World* w = (World*)ud;
    w->render_x = w->x + w->v * alpha / 60.0;
    w->alpha_last = alpha;
}

static bool game_quit(GMotor* m, int code, void* ud)
{
    (void)m; (void)code;
    World* w = (World*)ud;
    w->vetos++;
    return true;
}

static void game_error(GMotor* m, GMError err, void* ud)
{
    (void)m;
    World* w = (World*)ud;
    if (err == GM_ERR_SPIRAL)
        ev_push(w, "f80: espiral cortada (8.5 pasos > techo 5), deuda descartada",
                (Color){ 200, 80, 80, 255 });
}

/* capas del plan declarativo: el ORDEN de estas llamadas ES el frame */
static void layer_game(int idx, void* ud)
{
    (void)idx;
    World* w = (World*)ud;
    const int x0 = 60, x1 = 900;
    DrawRectangle(x0, 96, x1 - x0, 2, (Color){ 52, 58, 74, 255 });
    int bx = x0 + (int)(w->render_x * (x1 - x0));
    if (bx < x0) bx = x0;
    if (bx > x1) bx = x1;
    DrawCircle(bx, 97, 12, (Color){ 80, 170, 220, 255 });
    DrawText("bola interpolada por alpha (render)", 60, 64, 14,
             (Color){ 150, 160, 190, 255 });
}

static void layer_hud(int idx, void* ud)
{
    (void)idx;
    World* w = (World*)ud;
    const int x0 = 60;
    const float colw = 3.0f;

    /* tira de frames: altura = updates, rojo = espiral, gris = 0 upd */
    const int base_y = 300;
    DrawRectangle(x0, base_y + 2, 840, 2, (Color){ 52, 58, 74, 255 });
    for (int f = 0; f < w->n_hist; f++) {
        float cx = x0 + f * colw;
        Color c = (w->revertido[f]) ? (Color){ 190, 130, 230, 255 }
                : (w->espiral[f]) ? (Color){ 200, 80, 80, 255 }
                : (w->upd[f] > 0) ? (Color){ 90, 200, 120, 255 }
                                  : (Color){ 52, 58, 74, 255 };
        float h = 4.0f + w->upd[f] * 9.0f;
        DrawRectangleRec((Rectangle){ cx, base_y - h, colw - 0.5f, h }, c);
    }
    DrawText("240 frames: altura = updates/paso fijo · rojo = techo anti-espiral"
             " · violeta = frames deshechos por GM_Restore",
             60, 310, 14, (Color){ 130, 140, 160, 255 });

    /* acumulador + marcador de alpha */
    DrawRectangle(x0, 360, 420, 10, (Color){ 52, 58, 74, 255 });
    float amark = x0 + (float)w->alpha_last * 420.0f;
    DrawRectangle(amark, 356, 2, 18, (Color){ 240, 200, 70, 255 });
    DrawText("acc → alpha", 60, 378, 14, (Color){ 130, 140, 160, 255 });

    /* chips del plan declarativo (orden = declaración) */
    static const char* names[3] = { "juego", "hud", "log" };
    for (int i = 0; i < 3; i++) {
        int cx = 620 + i * 96;
        DrawRectangleRec((Rectangle){ (float)cx, 360, 88, 26 },
                         (Color){ 52, 58, 74, 255 });
        DrawRectangleLinesEx((Rectangle){ (float)cx, 360, 88, 26 }, 1.5f,
                             w->order_faithful ? (Color){ 90, 200, 120, 255 }
                                           : (Color){ 200, 80, 80, 255 });
        DrawText(names[i], cx + 10, 366, 14, (Color){ 200, 220, 255, 255 });
    }
    /* servicios F0: contador visible (orden = declaración, 1×/Tick) */
    char svctxt[96];
    snprintf(svctxt, sizeof svctxt, "servicios F0: %d · llamadas: %lld",
             w->svc_n, w->svc_llamadas);
    DrawText(svctxt, 620, 410, 14, (Color){ 190, 130, 230, 255 });
    DrawText("plan GMF (orden declarativo)", 620, 390, 14,
             (Color){ 130, 140, 160, 255 });
}

static void layer_log(int idx, void* ud)
{
    (void)idx;
    World* w = (World*)ud;
    DrawText("registro de eventos", 60, 424, 14, (Color){ 150, 160, 190, 255 });
    for (int i = 0; i < w->n_ev; i++)
        DrawText(w->ev[i], 60, 444 + i * 18, 14, w->ev_color[i]);
}

int main(int argc, char** argv)
{
    int shot = 0, frames = FRAMES;
    const char* shot_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shot = 1; shot_path = argv[++i];
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            frames = atoi(argv[++i]);
        }
    }

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_W, WIN_H, "gmotor: loop de paso fijo + plan declarativo");
    SetTargetFPS(0);

    World w;
    memset(&w, 0, sizeof w);
    w.x = 0.0; w.v = 0.5;

    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs = {
        .update = game_update,
        .render = game_render,
        .quit   = game_quit,
        .error  = game_error,
    };
    GMotor m;
    GMResult r = GM_Init(&m, &cfg, &cbs, &w);

    /* F0: servicios declarados ANTES del primer Tick (orden = declaración) */
    GMServiceDef svcs[2] = {
        { "telemetria", svc_telemetria },
        { "guardia",    svc_guardia },
    };
    w.svc_n = (GM_SetServices(&m, svcs, 2) == GM_OK) ? 2 : 0;

    GMFPlan plan;
    GMF_Init(&plan);
    GMF_Declara(&plan, "juego", layer_game);
    GMF_Declara(&plan, "hud", layer_hud);
    GMF_Declara(&plan, "log", layer_log);

    char line[128];
    snprintf(line, sizeof line, "GM_Init: %s · primer dt anulado (0 updates)",
             r == GM_OK ? "OK" : "ERR");
    ev_push(&w, line, (Color){ 130, 140, 160, 255 });

    int frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        frame++;

        /* dt del HOST, guionizado (determinista; el núcleo no lee relojes) */
        double steps = 1.0;
        if (frame >= 40 && frame <= 42) steps = 4.5;
        if (frame == 80) steps = 8.5;
        double dt = steps / 60.0;

        int n = GM_Tick(&m, dt);
        if (frame <= HIST_FRAMES) {
            w.upd[frame - 1] = n;
            w.espiral[frame - 1] = (frame == 80);
            if (w.n_hist < frame) w.n_hist = frame;
        }
        if (frame == 41)
            ev_push(&w, "f41: dt=4.5 pasos → 4 updates en un frame (multi-update)",
                    (Color){ 90, 200, 120, 255 });
        if (frame == 100) {
            /* F0: punto de retorno. El motor se serializa bit-exacto; el
             * mundo es estado del HOST y este guarda su propia copia. */
            GM_Snapshot(&m, w.snap, sizeof w.snap);
            w.snap_x = w.x; w.snap_v = w.v; w.f_snap = frame;
            ev_push(&w, "f100: GM_Snapshot del motor (104 B) — punto de retorno",
                    (Color){ 190, 130, 230, 255 });
        }
        if (frame == 120) {
            /* F0: restore bit-exacto del motor + rebobinado del mundo por
             * el host. La tira marca los frames deshechos en violeta. */
            GM_Restore(&m, w.snap, sizeof w.snap);
            w.x = w.snap_x; w.v = w.snap_v; w.f_restore = frame;
            for (int f = w.f_snap; f < frame && f < HIST_FRAMES; f++)
                w.revertido[f] = 1;
            ev_push(&w, "f120: GM_Restore bit-exacto → vuelta a f100 (20 frames)",
                    (Color){ 190, 130, 230, 255 });
        }
        if (frame == 150) {
            GM_Quit(&m, 0);
            ev_push(&w, "f150: GM_Quit pedido → VETADO por callback (contado)",
                    (Color){ 240, 200, 70, 255 });
        }
        if (frame == 180) {
            GM_Quit(&m, 0);
            ev_push(&w, "f180: GM_Quit pedido → VETADO otra vez (n=2)",
                    (Color){ 240, 200, 70, 255 });
        }

        GM_Draw(&m);
        w.order_faithful = GMF_OrderFaithful(&plan);

        BeginDrawing();
        ClearBackground((Color){ 22, 24, 32, 255 });
        DrawText("gmotor — loop de paso fijo, espiral acotada, quit vetable, snapshot/restore",
                 60, 24, 24, (Color){ 200, 220, 255, 255 });
        GMF_Run(&plan, &w);
        EndDrawing();
    }

    if (shot) TakeScreenshot(shot_path);
    CloseWindow();
    if (shot)
        printf("captura: %s (updates %llu draws %llu servicios %d llamadas %lld "
               "restore f%d→f%d vetos %d alpha %.3f)\n",
               shot_path, (unsigned long long)m.stats.updates,
               (unsigned long long)m.stats.draws, w.svc_n, w.svc_llamadas,
               w.f_snap, w.f_restore, w.vetos, w.alpha_last);
    return 0;
}
