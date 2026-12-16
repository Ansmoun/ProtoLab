/* demo_fps.c — demo B-F1: jugador FPS sobre la fachada gmotor
 *
 * Estética CS 1.6: low-poly, colores planos, sin postproceso.
 * SOLO módulos del motor: gmotor (fachada, loop reemplazable Tick/Draw
 * manual), ginput (acciones), fps_core (núcleo headless determinista).
 * El loop es el REEMPLAZABLE del juego: WindowShouldClose manda y el host
 * llama GM_Tick/GM_Draw a mano (demo de la capacidad G2).
 *
 * Variables de entorno:
 *   FPS_SHOT=ruta:frames  captura determinista tras N frames (oráculo visual)
 *   FPS_WIN=WxH           tamaño de ventana inicial (defecto 1280x800)
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "raylib.h"
#include "gmotor.h"
#include "ginput.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "ginput_raylib.h"
#pragma GCC diagnostic pop
#include <math.h>
#include "src/fps_core.h"

typedef struct {
    Vector3 pos;
    float   ttl;
    bool    blanco;
} Efecto;

#define MAX_EFECTOS 64

static bool g_shot_mode = false;
static int  g_frame = 0;

typedef struct {
    FpsMap   map;
    FpsPlayer player;
    FpsInput  input;
    FpsCombat combat;
    FpsRango  rango;
    FpsStats  stats;
    FpsHitEvent ultimo_hit;
    Efecto    efectos[MAX_EFECTOS];
    int       n_efectos;
    float     flash;               /* fogonazo del viewmodel */
    int  acc_fwd, acc_back, acc_left, acc_right, acc_jump, acc_sprint, acc_crouch;
    bool salir;
} Juego;

static const char *d_nombre(const Juego *j) {
    return fps_weapon_def(j->combat.actual)->nombre;
}

static Juego g_j;

/* ---- mapa: geometría por código (bloques estilo de_dust simplificado) --- */
static void mapa_construir(FpsMap *m) {
    fps_map_clear(m);
    /* suelo 40x40 */
    fps_map_add(m, 0, -0.5f, 0, 20, 0.5f, 20);
    /* muros perimetrales */
    fps_map_add(m, 0, 2.0f, -20, 20, 2, 0.5f);
    fps_map_add(m, 0, 2.0f,  20, 20, 2, 0.5f);
    fps_map_add(m, -20, 2.0f, 0, 0.5f, 2, 20);
    fps_map_add(m,  20, 2.0f, 0, 0.5f, 2, 20);
    /* cajas de cover (crates 2x2x2 y dobles) */
    fps_map_add(m, -6, 1, -6, 1, 1, 1);
    fps_map_add(m, -6, 1, -3.5f, 1, 1, 1);
    fps_map_add(m, -6, 3, -6, 1, 1, 1);   /* apilada */
    fps_map_add(m, 5, 1, -8, 1, 1, 1);
    fps_map_add(m, 8, 1, 5, 1, 1, 1);
    fps_map_add(m, 8, 1, 7.5f, 1, 1, 1);
    fps_map_add(m, -10, 1.5f, 8, 3, 1.5f, 1);  /* muret bajo */
    fps_map_add(m, 0, 1, 12, 1, 1, 1);
    fps_map_add(m, 0, 3, 12, 1, 1, 1);
    fps_map_add(m, 0, 5, 12, 1, 1, 1);         /* torre de 3 */
    /* escalones hacia la torre (cada peldaño sube 0.5 m ≤ FPS_STEP_HEIGHT) */
    fps_map_add(m, -3.5f, 0.25f, 12, 0.5f, 0.25f, 1);
    fps_map_add(m, -2.5f, 0.5f, 12, 0.5f, 0.5f, 1);
    fps_map_add(m, -1.5f, 0.75f, 12, 0.5f, 0.75f, 1);
}

static void enlazar_input(Juego *j) {
    GI2_ConnectKeyboard();
    j->acc_fwd    = GI_AddAction("adelante");
    j->acc_back   = GI_AddAction("atras");
    j->acc_left   = GI_AddAction("izquierda");
    j->acc_right  = GI_AddAction("derecha");
    j->acc_jump   = GI_AddAction("saltar");
    j->acc_sprint = GI_AddAction("correr");
    j->acc_crouch = GI_AddAction("agachar");
    int kb = GI_FindSource("teclado");
    GI_Bind(j->acc_fwd,    kb, KEY_W, false);
    GI_Bind(j->acc_back,   kb, KEY_S, false);
    GI_Bind(j->acc_left,   kb, KEY_A, false);
    GI_Bind(j->acc_right,  kb, KEY_D, false);
    GI_Bind(j->acc_jump,   kb, KEY_SPACE, false);
    GI_Bind(j->acc_sprint, kb, KEY_LEFT_SHIFT, false);
    GI_Bind(j->acc_crouch, kb, KEY_LEFT_CONTROL, false);
    GI_Bind(j->acc_crouch, kb, KEY_C, false);
}

static void efecto_push(Juego *j, Vector3 pos, bool blanco) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    j->efectos[idx] = (Efecto){ pos, blanco ? 0.25f : 0.08f, blanco };
    j->n_efectos++;
}

/* ---- callbacks de la fachada gmotor ---- */
static void fps_load(GMotor *m, void *ud) {
    (void)m; (void)ud;
    mapa_construir(&g_j.map);
    fps_player_init(&g_j.player, 8.0f, 14.0f);
    g_j.player.yaw = 0.3217f; /* mirando a la galería de blancos (esquina) */
    memset(&g_j.input, 0, sizeof g_j.input);
    fps_weapons_init(&g_j.combat);
    fps_rango_init(&g_j.rango);
    fps_stats_init(&g_j.stats);
    g_j.n_efectos = 0;
    g_j.flash = 0.0f;
    enlazar_input(&g_j);
}

static void fps_update(GMotor *m, double dt, void *ud) {
    (void)m; (void)ud;
    Juego *j = &g_j;
    j->input.move_x = (GI_Down("derecha") ? 1.0f : 0.0f) -
                      (GI_Down("izquierda") ? 1.0f : 0.0f);
    j->input.move_z = (GI_Down("adelante") ? 1.0f : 0.0f) -
                      (GI_Down("atras") ? 1.0f : 0.0f);
    j->input.jump   = GI_Down("saltar");
    j->input.sprint = GI_Down("correr");
    j->input.crouch = GI_Down("agachar");
    /* ratón: delta crudo del frame (fuente "raton" pendiente en ginput) */
    j->input.mdx = GetMouseDelta().x;
    j->input.mdy = GetMouseDelta().y;
    /* B-F2: combate */
    if (g_shot_mode) {
        /* script determinista de captura: rifle y fuego a la galería */
        if (g_frame == 5) { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_RIFLE; }
        j->input.fire = (g_frame > 30);
        g_frame++;
    } else {
        j->input.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }
    j->input.ads = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    j->input.reload = IsKeyPressed(KEY_R);
    j->input.cambiar_arma = false;
    if (IsKeyPressed(KEY_ONE))   { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_PISTOLA; }
    if (IsKeyPressed(KEY_TWO))   { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_RIFLE; }
    if (IsKeyPressed(KEY_THREE)) { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_SMG; }
    if (IsKeyPressed(KEY_FOUR))  { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_SNIPER; }
    if (IsKeyPressed(KEY_FIVE))  { j->input.cambiar_arma = true; j->input.quiero_arma = FPS_W_CUCHILLO; }

    fps_player_update(&j->player, &j->map, &j->input, &j->stats, (float)dt);
    FpsHitEvent ev = fps_combat_update(&j->combat, &j->player, &j->map,
                                       &j->rango, &j->stats, &j->input, (float)dt);
    if (ev.golpe && (ev.punto[0] != 0.0f || ev.punto[1] != 0.0f ||
                     ev.punto[2] != 0.0f)) {
        efecto_push(j, (Vector3){ ev.punto[0], ev.punto[1], ev.punto[2] },
                    ev.blanco);
        j->ultimo_hit = ev;
        j->flash = 0.05f;
    }
    for (int i = 0; i < MAX_EFECTOS; i++) {
        if (j->efectos[i].ttl > 0.0f) j->efectos[i].ttl -= (float)dt;
    }
    if (j->flash > 0.0f) j->flash -= (float)dt;

    if (IsKeyPressed(KEY_ESCAPE)) GM_Quit(m, 0);
}

static void fps_render(GMotor *m, double alpha, void *ud) {
    (void)m; (void)ud;
    Juego *j = &g_j;
    float ex, ey, ez, yaw, pitch;
    fps_player_render_pose(&j->player, (float)alpha, &ex, &ey, &ez, &yaw, &pitch);

    Camera3D cam = { 0 };
    cam.position = (Vector3){ ex, ey, ez };
    cam.target   = (Vector3){
        ex - sinf(yaw) * cosf(pitch),
        ey + sinf(pitch),
        ez - cosf(yaw) * cosf(pitch)
    };
    cam.up = (Vector3){ 0, 1, 0 };
    float ads_p = j->combat.ads_progress;
    const FpsWeaponDef *wdef = fps_weapon_def(j->combat.actual);
    cam.fovy = 75.0f + (wdef->ads_fov - 75.0f) * ads_p;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginDrawing();
    ClearBackground((Color){ 110, 130, 150, 255 }); /* cielo gris-azulado 1.6 */

    BeginMode3D(cam);
    for (int i = 0; i < j->map.count; i++) {
        const FpsBox *b = &j->map.boxes[i];
        Color c = (i == 0) ? (Color){ 157, 140, 110, 255 }   /* suelo arena */
                           : (Color){ 130, 125, 115, 255 };  /* bloques gris */
        if (i >= 5 && i <= 11) c = (Color){ 140, 100, 70, 255 }; /* cajas madera */
        DrawCube((Vector3){ b->x, b->y, b->z },
                 b->hx * 2.0f, b->hy * 2.0f, b->hz * 2.0f, c);
        DrawCubeWires((Vector3){ b->x, b->y, b->z },
                      b->hx * 2.0f, b->hy * 2.0f, b->hz * 2.0f,
                      (Color){ 60, 55, 50, 255 });
    }
    /* blancos de la galería (rojo vivo, gris muerto) */
    for (int i = 0; i < j->rango.count; i++) {
        const FpsTarget *t = &j->rango.targets[i];
        Color c = t->vivo ? (Color){ 190, 60, 50, 255 }
                          : (Color){ 90, 85, 80, 255 };
        DrawCube((Vector3){ t->x, t->y, t->z }, t->hx * 2, t->hy * 2, t->hz * 2, c);
    }
    /* efectos de impacto + fogonazo */
    for (int i = 0; i < MAX_EFECTOS; i++) {
        if (j->efectos[i].ttl <= 0.0f) continue;
        Color c = j->efectos[i].blanco ? (Color){ 255, 80, 60, 255 }
                                       : (Color){ 255, 220, 120, 255 };
        float s = j->efectos[i].blanco ? 0.12f : 0.06f;
        DrawCube(j->efectos[i].pos, s, s, s, c);
    }
    EndMode3D();

    /* viewmodel low-poly por arma (caja anclada a la cámara) */
    {
        const FpsWeaponDef *d = fps_weapon_def(j->combat.actual);
        float fx = -sinf(yaw) * cosf(pitch);
        float fy2 = sinf(pitch);
        float fz = -cosf(yaw) * cosf(pitch);
        float rx = cosf(yaw), rz = -sinf(yaw);
        float lado = 0.28f * (1.0f - ads_p);
        float abajo = 0.28f * (1.0f - ads_p);
        float adelante = (d->melee ? 0.45f : 0.55f) - 0.15f * ads_p;
        Vector3 base = {
            ex + fx * adelante + rx * lado,
            ey + fy2 * adelante - abajo,
            ez + fz * adelante + rz * lado
        };
        Color cArma = (Color){ 70, 70, 75, 255 };
        float lx = 0.1f, ly = 0.1f, lz = 0.5f;
        if (j->combat.actual == FPS_W_RIFLE) lz = 0.7f;
        if (j->combat.actual == FPS_W_SNIPER) { lz = 0.9f; cArma = (Color){ 60, 65, 60, 255 }; }
        if (j->combat.actual == FPS_W_SMG) lz = 0.45f;
        if (d->melee) { lx = 0.04f; ly = 0.04f; lz = 0.35f; cArma = (Color){ 180, 180, 190, 255 }; }
        if (j->flash > 0.0f && !d->melee)
            DrawCube((Vector3){ base.x + fx * lz, base.y + fy2 * lz,
                                base.z + fz * lz },
                     0.14f, 0.14f, 0.14f, (Color){ 255, 240, 160, 255 });
        DrawCube(base, lx, ly, lz, cArma);
    }

    /* ---- HUD estilo CS 1.6 (B-F4) ---- */
    Color hud = (Color){ 200, 220, 210, 255 };
    int ww = GetScreenWidth(), wh = GetScreenHeight();

    /* crosshair dinámico: el hueco crece con el spread real (moverse/disparar) */
    float gap = 4.0f + fps_spread_total(&j->combat, &j->player) * 2600.0f;
    float len = 7.0f;
    Vector2 c = { ww / 2.0f, wh / 2.0f };
    Color ch = (Color){ 60, 230, 90, 255 };
    DrawLineEx((Vector2){ c.x - gap - len, c.y }, (Vector2){ c.x - gap, c.y }, 2, ch);
    DrawLineEx((Vector2){ c.x + gap, c.y }, (Vector2){ c.x + gap + len, c.y }, 2, ch);
    DrawLineEx((Vector2){ c.x, c.y - gap - len }, (Vector2){ c.x, c.y - gap }, 2, ch);
    DrawLineEx((Vector2){ c.x, c.y + gap }, (Vector2){ c.x, c.y + gap + len }, 2, ch);

    /* vida + armadura abajo-izquierda */
    DrawText(TextFormat("%d", j->stats.vida), 24, wh - 52, 34,
             j->stats.vida > 30 ? hud : (Color){ 230, 70, 60, 255 });
    DrawText("HP", 24, wh - 84, 16, hud);
    DrawText(TextFormat("%d", j->stats.armadura), 120, wh - 52, 34, hud);
    DrawText("ARMOR", 120, wh - 84, 16, hud);

    /* munición abajo-derecha */
    const FpsWeapon *w = &j->combat.armas[j->combat.actual];
    if (wdef->melee) {
        DrawText(d_nombre(j), ww - 150, wh - 52, 30, hud);
    } else {
        DrawText(TextFormat("%d | %d", w->municion, w->reserva),
                 ww - 180, wh - 52, 34, hud);
        DrawText(TextFormat("%s%s", wdef->nombre,
                 w->recargando > 0.0f ? " (RECARGA)" : ""),
                 ww - 180, wh - 84, 16, hud);
    }

    /* marcador arriba-derecha (kills) */
    DrawText(TextFormat("KILLS %d", j->stats.kills), ww - 130, 14, 20, hud);

    /* debug mínimo (B-F1) */
    DrawText(TextFormat("pos %.1f %.1f %.1f", ex, ey, ez), 10, 32, 14, LIME);
    DrawFPS(ww - 70, 44);
    EndDrawing();
}

int main(void) {
    int winW = 1280, winH = 800;
    const char *winEnv = getenv("FPS_WIN");
    if (winEnv && sscanf(winEnv, "%dx%d", &winW, &winH) == 2) { /* ok */ }

    char shotPath[512] = { 0 };
    int shotFrames = 0;
    const char *shotEnv = getenv("FPS_SHOT");
    if (shotEnv && sscanf(shotEnv, "%511[^:]:%d", shotPath, &shotFrames) == 2) { g_shot_mode = true; }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(winW, winH, "ProtoLab FPS - B-F1 (gmotor)");
    SetTargetFPS(60);
    DisableCursor();

    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.load   = fps_load;
    cbs.update = fps_update;
    cbs.render = fps_render;

    GMotor m;
    if (GM_Init(&m, &cfg, &cbs, NULL) != GM_OK) {
        CloseWindow();
        return 1;
    }

    int frame = 0;
    /* LOOP REEMPLAZABLE: el juego manda (G2); la fachada pone el paso fijo */
    while (!WindowShouldClose() && !GM_ShouldExit(&m) &&
           (!shotFrames || frame < shotFrames)) {
        float dt = shotFrames ? 1.0f / 60.0f : GetFrameTime();
        GI2_Poll();
        GI_Update();
        GM_Tick(&m, dt);
        GM_Draw(&m);
        frame++;
    }
    if (shotFrames && frame == shotFrames) TakeScreenshot(shotPath);

    GI_Shutdown();
    CloseWindow();
    return 0;
}
