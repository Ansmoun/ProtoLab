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
#include "src/fps_core.h"

typedef struct {
    FpsMap   map;
    FpsPlayer player;
    FpsInput  input;
    int  acc_fwd, acc_back, acc_left, acc_right, acc_jump, acc_sprint, acc_crouch;
    bool salir;
} Juego;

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

/* ---- callbacks de la fachada gmotor ---- */
static void fps_load(GMotor *m, void *ud) {
    (void)m; (void)ud;
    mapa_construir(&g_j.map);
    fps_player_init(&g_j.player, 0.0f, 14.0f);
    g_j.player.yaw = 3.14159265f; /* mirando hacia el centro (-Z tras el giro) */
    memset(&g_j.input, 0, sizeof g_j.input);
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
    /* ratón: delta crudo del frame (la fuente "raton" no existe aún en ginput:
     * se alimenta como ejes para el futuro remap; hoy se lee directo) */
    j->input.mdx = GetMouseDelta().x;
    j->input.mdy = GetMouseDelta().y;
    fps_player_update(&j->player, &j->map, &j->input, (float)dt);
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
    cam.fovy = 75.0f;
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
    EndMode3D();

    /* HUD mínimo B-F1: posición + estado (el HUD completo es B-F4) */
    DrawText(TextFormat("pos %.1f %.1f %.1f  yaw %.2f", ex, ey, ez, yaw),
             10, 10, 16, LIME);
    DrawText(j->player.grounded ? "suelo" : "aire", 10, 28, 16, LIME);
    DrawFPS(GetScreenWidth() - 70, 10);
    EndDrawing();
}

int main(void) {
    int winW = 1280, winH = 800;
    const char *winEnv = getenv("FPS_WIN");
    if (winEnv && sscanf(winEnv, "%dx%d", &winW, &winH) == 2) { /* ok */ }

    char shotPath[512] = { 0 };
    int shotFrames = 0;
    const char *shotEnv = getenv("FPS_SHOT");
    if (shotEnv && sscanf(shotEnv, "%511[^:]:%d", shotPath, &shotFrames) == 2) { /* ok */ }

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
