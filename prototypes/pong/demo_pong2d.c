/* demo_pong2d — Pong Neón 2D: aplica con raylib lo que pong_core decide.
 * El núcleo no conoce raylib; aquí solo hay ventana, render, audio-aplicación
 * y capturas headless (--shot ruta --frames N).
 */
#include "raylib.h"

#include "../src/pong_core.h"
#include "ginput.h"
#include "ginput_raylib.h"
#include "gui.h"
#include "rla.h"
#include "rla_raylib.h"
#include "rlpt.h"
#include "rlpt_raylib.h"
#include "rlc.h"
#include "rlc_raylib.h"
#include "rlp.h"
#include "rlp_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "rl_tex.h"
#include "rl_tex_raylib.h"
#include "hooks.h"
#include "rlpg.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 1280
#define HEIGHT 800

static Sound sounds[8];
static volatile bool audioReady = false;
static int curW = WIDTH, curH = HEIGHT;   /* tamaño de ventana actual */
static const char* const sound_paths[8] = {
    "assets/paddle.wav", "assets/wall.wav", "assets/point.wav",
    "assets/powerup.wav", "assets/victory.wav", "assets/obstacle.wav",
    "assets/portal.wav", "assets/music.wav"
};

static void note(const char* line) { printf("[pong] %s\n", line); }

static void apply_sound(int voice, int idx, float x, float y)
{
    (void)x; (void)y;
    if (voice < 0 || idx < 0 || idx > 7) return;
    if (!audioReady) return;
    RLAB_Bind(voice, sounds[idx]);
    RLAB_Play(voice);
}

/* --- estrellas de fondo (procedural, semilla de la partida) ------------- */
typedef struct { float x, y, r, a, phase; } Estrella;
#define NUM_ESTRELLAS 60
static Estrella estrellas[NUM_ESTRELLAS];

static void generar_estrellas(void)
{
    RLPG_Rng rng;
    RLPG_Stream(&rng, P.seed, 5);
    for (int i = 0; i < NUM_ESTRELLAS; i++) {
        estrellas[i].x = RLPG_NextFloat(&rng) * WIDTH;
        estrellas[i].y = RLPG_NextFloat(&rng) * HEIGHT;
        estrellas[i].r = 0.6f + RLPG_NextFloat(&rng) * 1.8f;
        estrellas[i].a = 0.25f + RLPG_NextFloat(&rng) * 0.55f;
        estrellas[i].phase = RLPG_NextFloat(&rng) * 6.28f;
    }
}

/* --- fondo pre-renderizado (dirty rectangle: solo pixeles que cambian) -- */
static RenderTexture2D bgTex;
static bool bgTexReady = false;

/* renderiza el fondo estatico (color + bordes) una sola vez a textura.
 * Cada frame se dibuja esta textura en vez de ClearBackground + bordes:
 * reduce ~1M pixels de clear + 2 rects a 1 textured quad. */
static void bg_init(void)
{
    bgTex = LoadRenderTexture(PONG_FIELD_W, PONG_FIELD_H);
    if (!IsRenderTextureReady(bgTex)) { bgTexReady = false; return; }
    BeginTextureMode(bgTex);
    ClearBackground((Color){ 8, 10, 18, 255 });
    DrawRectangleLinesEx((Rectangle){ 2, 2, PONG_FIELD_W - 4, PONG_FIELD_H - 4 },
                         3.0f, (Color){ 64, 230, 255, 230 });
    DrawRectangleLinesEx((Rectangle){ 8, 8, PONG_FIELD_W - 16, PONG_FIELD_H - 16 },
                         1.0f, (Color){ 102, 153, 255, 90 });
    EndTextureMode();
    bgTexReady = true;
}

static void bg_shutdown(void)
{
    if (bgTexReady) UnloadRenderTexture(bgTex);
    bgTexReady = false;
}

/* --- cancha por decals (textures) ---------------------------------------- */
static RL_TEX_Canvas cancha;

static void cancha_init(void)
{
    if (!RL_TEX_CanvasInit(&cancha, 256, 160)) return;
    for (int i = 0; i < cancha.w * cancha.h; i++) {
        cancha.px[i * 4 + 0] = 10;
        cancha.px[i * 4 + 1] = 12;
        cancha.px[i * 4 + 2] = 22;
        cancha.px[i * 4 + 3] = 255;
    }
}

static int cancha_frame_count = 0;
static void cancha_frame(void)
{
    /* throttle: el logo rota en 26s; 20 Hz es mas que suficiente y evita
     * recomponer + uploading 256x160 px cada frame (causa de caidas a 30fps) */
    if (++cancha_frame_count % 3 != 0) return;
    /* re-base del panel: Compose con decal aditivo acumula si no se limpia */
    for (int i = 0; i < cancha.w * cancha.h; i++) {
        cancha.px[i * 4 + 0] = 10;
        cancha.px[i * 4 + 1] = 12;
        cancha.px[i * 4 + 2] = 22;
        cancha.px[i * 4 + 3] = 255;
    }
    RL_TEX_Compose(cancha.px, cancha.w, cancha.h);
    RL_TEX_CanvasUpload(&cancha);
}

/* --- render --------------------------------------------------------------- */
static Color neon(float r, float g, float b, float a)
{
    return (Color){ (unsigned char)(r * 255.0f), (unsigned char)(g * 255.0f),
                    (unsigned char)(b * 255.0f), (unsigned char)(a * 255.0f) };
}

static const char* power_letra(PongPowerup t)
{
    switch (t) {
        case PONG_PW_GROW: return "G";
        case PONG_PW_FAST: return "R";
        case PONG_PW_CURVE: return "C";
        default: return "?";
    }
}

static Color power_color(PongPowerup t)
{
    switch (t) {
        case PONG_PW_GROW: return neon(0.35f, 1.0f, 0.55f, 1.0f);
        case PONG_PW_FAST: return neon(1.0f, 0.75f, 0.25f, 1.0f);
        case PONG_PW_CURVE: return neon(0.85f, 0.4f, 1.0f, 1.0f);
        default: return WHITE;
    }
}

static Rectangle r2(GUIRect r) { return (Rectangle){ r.x, r.y, r.w, r.h }; }

static void centered_text(Rectangle r, const char* s, int tam, Color c)
{
    Vector2 m = MeasureTextEx(GetFontDefault(), s, (float)tam, 1.0f);
    DrawText(s, (int)(r.x + r.width * 0.5f - m.x * 0.5f),
             (int)(r.y + r.height * 0.5f - m.y * 0.5f), tam, c);
}

static void draw_flash(int anchor, Color c, float trauma)
{
    float x, y, rot, esc;
    GH_Get2D(anchor, &x, &y, &rot, &esc);
    float r = 26.0f + trauma * 70.0f;
    DrawCircleLines((int)x, (int)y, r, c);
    DrawCircleLines((int)x, (int)y, r * 0.6f, c);
}

static void scene(Camera2D* cam, float t)
{
    const char* skipEnv = getenv("PONG_SKIP");
    int skip = skipEnv ? atoi(skipEnv) : 0;

    BeginMode2D(*cam);

    /* fondo pre-renderizado: 1 textured quad en vez de ClearBackground
     * (1M pixels) + 2 DrawRectangleLinesEx. Solo los pixeles que cambian
     * (objetos moviles) se redibujan encima. */
    if (bgTexReady)
        DrawTextureRec(bgTex.texture,
                       (Rectangle){ 0, 0, PONG_FIELD_W, -PONG_FIELD_H },
                       (Vector2){ 0, 0 }, WHITE);
    else
        ClearBackground((Color){ 8, 10, 18, 255 });

    /* cancha compuesta por decals del módulo textures */
    if (!(skip & 1)) RL_TEX_CanvasDraw(&cancha, (Rectangle){ 0, 0, PONG_FIELD_W, PONG_FIELD_H });

    /* campo de estrellas sobre la superficie (procedural) */
    if (!(skip & 2))
        for (int i = 0; i < NUM_ESTRELLAS; i++) {
            float tw = 0.65f + 0.35f * sinf(t * 1.7f + estrellas[i].phase);
            DrawPixel((int)estrellas[i].x, (int)estrellas[i].y,
                       neon(0.7f, 0.85f, 1.0f, estrellas[i].a * tw));
        }

    /* bordes de neón: ya estan en el fondo pre-renderizado (bgTex) */

    /* estadio variable: paredes interiores del set (la oscilante vibra) */
    for (int i = 0; i < PONG_WallsN(); i++) {
        float mx, my, mw, mh;
        PONG_Wall(i, &mx, &my, &mw, &mh);
        Rectangle mr = { mx - mw * 0.5f, my - mh * 0.5f, mw, mh };
        DrawRectangleRec(mr, neon(0.55f, 0.35f, 1.0f, 0.30f));
        DrawRectangleLinesEx(mr, 2.0f, neon(0.7f, 0.5f, 1.0f, 0.9f));
    }

    /* portales: anillo doble en cada boca */
    for (int i = 0; i < PONG_PortalsN(); i++) {
        float ax, ay, bx, by, pr;
        PONG_Portal(i, &ax, &ay, &bx, &by, &pr);
        const float mouths[2] = { ax, bx };
        const float mouthsY[2] = { ay, by };
        for (int e = 0; e < 2; e++) {
            float pulso = 1.0f + 0.10f * sinf(t * 4.0f + (float)(i * 2 + e));
            DrawCircleLines((int)mouths[e], (int)mouthsY[e], pr * pulso,
                            neon(0.45f, 1.0f, 0.75f, 0.9f));
            DrawCircleLines((int)mouths[e], (int)mouthsY[e], pr * 0.55f * pulso,
                            neon(0.2f, 0.85f, 0.55f, 0.6f));
        }
    }

    /* partículas aditivas (estela + chispas) */
    if (!(skip & 8)) RLPT_Draw2D(1);

    /* powerup: rombo girando */
    if (P.power.alive) {
        Color c = power_color(P.power.kind);
        float pulso = 1.0f + 0.12f * sinf(P.power.phase * 6.0f);
        Vector2 ctr = { P.power.x, P.power.y };
        float rad = 24.0f * pulso;
        Vector2 pts[4] = {
            { ctr.x, ctr.y - rad }, { ctr.x + rad, ctr.y },
            { ctr.x, ctr.y + rad }, { ctr.x - rad, ctr.y }
        };
        DrawTriangle(pts[0], pts[1], pts[2], c);
        DrawTriangle(pts[0], pts[2], pts[3], c);
        DrawCircleLines((int)ctr.x, (int)ctr.y, rad + 10.0f + 4.0f * sinf(P.power.phase * 3.0f),
                        neon(1, 1, 1, 0.35f));
        DrawText(power_letra(P.power.kind), (int)ctr.x - 7, (int)ctr.y - 10, 20, BLACK);
    }

    /* palas neón (rect plano + borde: rlsw no fiable con rounded) */
    /* palas neón: cambian de color si el bonus GROW está activo */
    Color leftCol = P.left.growT > 0.0f ? neon(0.35f, 1.0f, 0.55f, 0.95f)
                                        : neon(0.25f, 0.95f, 1.0f, 0.95f);
    Color rightCol = P.right.growT > 0.0f ? neon(0.35f, 1.0f, 0.55f, 0.95f)
                                          : neon(1.0f, 0.45f, 0.75f, 0.95f);
    DrawRectangleRec((Rectangle){ P.left.x - P.left.w * 0.5f, P.left.y - P.left.h * 0.5f,
                                   P.left.w, P.left.h }, leftCol);
    DrawRectangleRec((Rectangle){ P.right.x - P.right.w * 0.5f, P.right.y - P.right.h * 0.5f,
                                  P.right.w, P.right.h }, rightCol);

    /* obstaculos dinamicos: aviso en el suelo -> pilar -> parpadeo final */
    for (int i = 0; i < PONG_ObstaclesN(); i++) {
        int est = PONG_ObstacleState(i);
        if (est == PONG_OBS_NONE) continue;
        float ox, oy, ow, oh, of;
        PONG_ObstacleN(i, &ox, &oy, &ow, &oh, &of);
        Rectangle ob = { ox - ow * 0.5f, oy - oh * 0.5f, ow, oh };
        if (est == PONG_OBS_NOTICE) {
            float blink = 0.35f + 0.65f * fabsf(sinf(of * 9.0f));
            DrawRectangleLinesEx(ob, 2.0f, neon(1.0f, 0.75f, 0.2f, blink));
            DrawLine((int)ob.x, (int)ob.y, (int)(ob.x + ob.width),
                     (int)(ob.y + ob.height), neon(1.0f, 0.75f, 0.2f, blink * 0.5f));
            DrawLine((int)(ob.x + ob.width), (int)ob.y, (int)ob.x,
                     (int)(ob.y + ob.height), neon(1.0f, 0.75f, 0.2f, blink * 0.5f));
        } else {
            bool blinkOut = est == PONG_OBS_DYING &&
                            sinf(of * 12.0f) < 0.0f;
            if (!blinkOut) {
                DrawRectangleRec(ob, neon(1.0f, 0.75f, 0.2f, 0.28f));
                DrawRectangleLinesEx(ob, 2.5f, neon(1.0f, 0.85f, 0.3f, 0.95f));
            }
        }
    }

    /* destellos en los morros (hooks) cuando hay impacto reciente */
    float trauma = RLC_TraumaLevel();
    if (trauma > 0.02f && !(skip & 16)) {
        draw_flash(PONG_Anchor("pala.izq.morro"), neon(0.3f, 1, 1, 0.7f), trauma);
        draw_flash(PONG_Anchor("pala.der.morro"), neon(1, 0.5f, 0.8f, 0.7f), trauma);
    }

    /* bola con halo */
    /* bola con halo: cambia de color segun bonus activo (FAST/CURVE) */
    Color ballCol = WHITE, haloCol = neon(0.3f, 0.8f, 1.0f, 0.25f);
    if (P.fastT > 0.0f) {
        ballCol = neon(1.0f, 0.75f, 0.25f, 1.0f);
        haloCol = neon(1.0f, 0.55f, 0.15f, 0.35f);
    } else if (P.curveT > 0.0f) {
        ballCol = neon(0.85f, 0.4f, 1.0f, 1.0f);
        haloCol = neon(0.65f, 0.25f, 0.95f, 0.35f);
    }
    DrawCircle((int)P.ball.x, (int)P.ball.y, P.ball.r + 7.0f, haloCol);
    DrawCircle((int)P.ball.x, (int)P.ball.y, P.ball.r, ballCol);

    EndMode2D();
}

static float g_clock;   /* reloj del motor (paso fijo); definicion mas abajo */

static void hud(void)
{
    char marker[64];
    snprintf(marker, sizeof marker, "%d   -   %d", P.left_score, P.right_score);
    centered_text(r2(GUI_Rect(GUI_Id("hud.marcador"))), marker, 46,
                   neon(0.85f, 0.95f, 1.0f, 0.95f));

    char ai[64];
    const char* modes[2] = { "CLASICO", "CAOS" };
    snprintf(ai, sizeof ai, "%s · set %d · IA %d · rally %d (max %d)",
             modes[PONG_Mode()], P.setIdx + 1, PONG_CfgAiLevel(),
             P.rally, P.maxRally);
    Rectangle r = r2(GUI_Rect(GUI_Id("hud.ai")));
    DrawText(ai, (int)r.x, (int)r.y, 18, neon(0.6f, 0.8f, 1.0f, 0.8f));

    if (P.bannerT > 0.0f && P.banner[0]) {
        float a = P.bannerT > 0.4f ? 1.0f : P.bannerT / 0.4f;
        centered_text(r2(GUI_Rect(GUI_Id("hud.banner"))), P.banner, 34,
                       neon(1.0f, 0.9f, 0.4f, a));
    }

    Rectangle ay = r2(GUI_Rect(GUI_Id("hud.ayuda")));
    DrawText("W/S o clic mover · ESPACIO sacar · P pausa · F postfx · R reiniciar · F1 telemetria",
             (int)ay.x, (int)ay.y, 16, neon(0.55f, 0.65f, 0.8f, 0.85f));

    /* FPS siempre visible: el rendimiento se mide, no se adivina */
    DrawText(TextFormat("%d FPS", GetFPS()), GetScreenWidth() - 90, 8, 18,
             GetFPS() >= 55 ? neon(0.4f, 1.0f, 0.6f, 0.9f)
                            : GetFPS() >= 40 ? neon(1.0f, 0.8f, 0.3f, 0.9f)
                                             : neon(1.0f, 0.35f, 0.35f, 0.9f));

    if (P.state == PONG_MENU) {
        float t = g_clock;   /* reloj del motor (paso fijo): captura determinista */
        const char* title = "PONG NEON";
        int tam = 74;
        Vector2 m = MeasureTextEx(GetFontDefault(), title, (float)tam, 2.0f);
        float tx = curW * 0.5f - m.x * 0.5f, ty = curH * 0.17f;
        for (int layer = 4; layer >= 0; layer--) {
            Color c = layer == 0 ? neon(0.9f, 0.98f, 1.0f, 1.0f)
                                : neon(0.25f, 0.9f, 1.0f, 0.10f * (5 - layer));
            DrawText(title, (int)(tx + layer * 2.5f + sinf(t * 1.3f) * layer),
                     (int)(ty - layer * 2.0f), tam, c);
        }
        const char* sub = "demo de integracion - ProtoLab";
        Vector2 ms = MeasureTextEx(GetFontDefault(), sub, 20, 1.0f);
        DrawText(sub, (int)(curW * 0.5f - ms.x * 0.5f), (int)(ty + tam + 14), 20,
                 neon(0.5f, 0.7f, 0.9f, 0.8f));
    }

    /* menú principal / pausa (widgets del módulo gui) */
    if (P.state == PONG_MENU || P.state == PONG_PAUSE || P.state == PONG_FIN) {
        Rectangle panel = r2(GUI_Rect(GUI_Id("menu.panel")));
        DrawRectangleRec(panel, (Color){ 10, 14, 26, 230 });
        DrawRectangleLinesEx(panel, 2.0f, neon(0.3f, 0.9f, 1.0f, 0.9f));
        const char* filas[4] = { "menu.reanudar", "menu.modo", "menu.ianivel", "menu.salir" };
        static const char* const levels[3] = { "IA: FACIL", "IA: MEDIA", "IA: DIFICIL" };
        static const char* const modesLbl[2] = { "MODO: CLASICO", "MODO: CAOS (estadios + portales)" };
        for (int i = 0; i < 4; i++) {
            Rectangle b = r2(GUI_Rect(GUI_Id(filas[i])));
            bool hover = GUI_Hover(filas[i]);
            DrawRectangleRec(b, hover ? neon(0.2f, 0.6f, 0.9f, 0.55f)
                                      : neon(0.15f, 0.3f, 0.5f, 0.35f));
            DrawRectangleLinesEx(b, 1.5f, hover ? neon(0.5f, 1, 1, 1) : neon(0.3f, 0.6f, 1, 0.7f));
            const char* etq;
            if (i == 0 && P.state == PONG_MENU) etq = "JUGAR  (ESPACIO)";
            else if (i == 1) etq = modesLbl[PONG_Mode()];
            else if (i == 2) etq = levels[PONG_CfgAiLevel()];
            else etq = GUI_Loc(filas[i]);
            centered_text(b, etq, 24,
                           hover ? WHITE : neon(0.8f, 0.9f, 1.0f, 0.9f));
        }
    }
}

/* ---- M1-3: fachada gmotor (P-17) — el bucle del pong es el de gmotor ---- */

#include "../../modules/gmotor/src/gmotor.h"

static Camera2D* g_cam;
static const char* g_shotPath;
static int g_shot, g_frames, g_frame, g_skip;
static float g_clock;

static double rl_clock(void* ud) { (void)ud; return GetTime(); }
static void rl_sleep(void* ud, double ms) { (void)ud; WaitTime(ms / 1000.0); }

static void cb_update(GMotor* m, double dt, void* ud)
{
    (void)ud;
    if (!g_shot && (WindowShouldClose() || P.exit)) { GM_Quit(m, 0); return; }
    g_clock += (float)dt;

    /* input real o sintético para la captura */
    if (!g_shot) {
        GI2_Poll();
    } else {
        float oleada = sinf(g_clock * 1.1f);
        GI_SetButton(gi2_keyboard, 87, oleada > 0.15f);
        GI_SetButton(gi2_keyboard, 83, oleada < -0.15f);
    }
    GI_Update();
    PONG_Pointer((float)GetMouseX(), (float)GetMouseY(),
                 IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    if (!(g_skip & 32)) PONG_Update((float)dt);
    RLTO_Hotkeys();
}

static void cb_render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)ud;
    RLC_Apply2D(g_cam);
    if (!(g_skip & 128)) cancha_frame();

    /* interpolacion de render: alpha ∈ [0,1] entre tick N-1 y tick N.
     * render_pos = prev + (curr - prev) * alpha. Evita jitter visual. */
    float alpha_f = (float)alpha;
    if (alpha_f < 0.0f) alpha_f = 0.0f;
    if (alpha_f > 1.0f) alpha_f = 1.0f;
    float save_bx = P.ball.x, save_by = P.ball.y;
    float save_lx = P.left.x, save_ly = P.left.y;
    float save_rx = P.right.x, save_ry = P.right.y;
    P.ball.x = P.ball.px + (P.ball.x - P.ball.px) * alpha_f;
    P.ball.y = P.ball.py + (P.ball.y - P.ball.py) * alpha_f;
    P.left.x = P.left.px + (P.left.x - P.left.px) * alpha_f;
    P.left.y = P.left.py + (P.left.y - P.left.py) * alpha_f;
    P.right.x = P.right.px + (P.right.x - P.right.px) * alpha_f;
    P.right.y = P.right.py + (P.right.y - P.right.py) * alpha_f;

    /* ventana redimensionable: viewport + letra y cámara escalada */
    int ww = GetScreenWidth(), wh = GetScreenHeight();
    if (ww != curW || wh != curH) {
        curW = ww; curH = wh;
        PONG_SetViewport((float)curW, (float)curH);
    }
    {
        float esc = (float)curW / WIDTH < (float)curH / HEIGHT
                        ? (float)curW / WIDTH : (float)curH / HEIGHT;
        if (esc > 1.0f) esc = 1.0f;
        g_cam->offset = (Vector2){ curW * 0.5f, curH * 0.5f };
        g_cam->zoom *= esc;
    }

    /* arrastre de la pala con el botón izquierdo (no en captura) */
    if (!g_shot) {
        float wy = ((float)GetMouseY() - g_cam->offset.y) / g_cam->zoom
                       + g_cam->target.y;
        PONG_Arrastrar(wy, IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    }

    bool fx = P.fxActive;
    if (fx) RLPP_BeginScene();
    else BeginDrawing();

    scene(g_cam, g_clock);
    if (!(g_skip & 64)) hud();
    RLTO_Draw();

    if (fx) RLPP_EndScene();
    else EndDrawing();

    /* restaurar posiciones originales */
    P.ball.x = save_bx; P.ball.y = save_by;
    P.left.x = save_lx; P.left.y = save_ly;
    P.right.x = save_rx; P.right.y = save_ry;

    if (g_shot && g_frame == g_frames - 1) {
        float cx, cy2, cz, cr;
        RLC_Get2D(&cx, &cy2, &cz, &cr);
        TakeScreenshot(g_shotPath);
        fprintf(stderr, "estado=%d bola=(%.1f,%.1f) izq=(%.1f,%.1f) der=(%.1f,%.1f) "
                        "puntos %d-%d rally %d | cam t=(%.1f,%.1f) z=%.2f rot=%.2f\n",
                P.state, P.ball.x, P.ball.y, P.left.x, P.left.y, P.right.x, P.right.y,
                P.left_score, P.right_score, P.rally, cx, cy2, cz, cr);
    }
}


/* ronda 6 admin: ALSA puede tardar varios segundos (i3 sin audio); el
 * dispositivo y los WAV se cargan en un HILO aparte: el juego abre al
 * instante y el sonido entra cuando entra */
#include <pthread.h>
static void *audio_hilo_fn(void *arg)
{
    (void)arg;
    InitAudioDevice();
    audioReady = IsAudioDeviceReady();
    if (audioReady) {
        for (int i = 0; i < 8; i++) {
            sounds[i] = LoadSound(sound_paths[i]);
            if (!IsSoundValid(sounds[i]))
                TraceLog(LOG_WARNING, "no cargo %s (corre desde pong/ tras make assets)",
                         sound_paths[i]);
        }
    } else {
        note("sin dispositivo de audio: corre en silencio");
    }
    pthread_detach(pthread_self());
    return NULL;
}

static void audio_start(void)
{
    static pthread_t hilo;
    static volatile int dado = 0;
    if (__sync_bool_compare_and_swap(&dado, 0, 1))
        pthread_create(&hilo, NULL, audio_hilo_fn, NULL);
}

int main(int argc, char** argv)
{
    int shot = 0, frames = 300, fx = 0;
    const char* shotPath = "/tmp/pong2d.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--fx")) fx = 1;
    }


    /* ventana adaptable: 1280x800 base escalada al monitor (capped), redim. */
    int winW = WIDTH, winH = HEIGHT;
    {
        const char* wenv = getenv("PONG_WIN");
        if (wenv) sscanf(wenv, "%dx%d", &winW, &winH);
        else {
            int mw = GetMonitorWidth(0), mh = GetMonitorHeight(0);
            if (mw > 0 && mh > 0) {
                float esc = (mw - 80.0f) < (mh - 80.0f) * (1280.0f / 800.0f)
                                ? (float)(mw - 80) / 1280.0f
                                : (float)(mh - 80) / 800.0f;
                if (esc > 1.0f) esc = 1.0f;
                if (esc < 0.3f) esc = 0.3f;
                winW = (int)(WIDTH * esc);
                winH = (int)(HEIGHT * esc);
            }
        }
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(winW, winH, "Pong Neón - ProtoLab (2D)");
    SetTargetFPS(60);
    curW = GetScreenWidth(); curH = GetScreenHeight();

    PONG_SetSoundHook(apply_sound);
    PONG_SetNoteHook(note);
    PONG_Init(20261215u, "/tmp/pong2d.save", false);
    GI2_ConnectKeyboard();       /* DESPUÉS de PONG_Init: GI_Init resetea fuentes */
    GI2_ConnectGamepad(0, "gamepad0");  /* gamepad principal (si existe) */
    PONG_SetViewport((float)WIDTH, (float)HEIGHT);
    if (fx) PONG_SetFx(true);
    generar_estrellas();
    cancha_init();
    bg_init();                   /* fondo pre-renderizado: color + bordes */
    if (getenv("PONG_AUTO")) PONG_FreshMatch();

    audioReady = false;
    if (!shot) audio_start();   /* hilo: nunca bloquea el arranque */

    RLPP_Load();
    RLTO_SetQuality(0);

    Camera2D cam = { 0 };
    cam.offset = (Vector2){ WIDTH * 0.5f, HEIGHT * 0.5f };
    g_cam = &cam;
    g_shot = shot; g_frames = frames; g_shotPath = shotPath;
    {
        const char* skipEnv2 = getenv("PONG_SKIP");
        g_skip = skipEnv2 ? atoi(skipEnv2) : 0;
    }

    /* M1-3: el bucle vive en gmotor (P-17); sin while propio.
     * Captura: Tick fijo de 1/60 -> 1 update + 1 render por frame.
     * Live: loop por defecto de gmotor con reloj/sleep de raylib. */
    GMCfg cfg = GM_DefaultCfg();
    cfg.first_dt_zero = false;   /* captura: update desde el primer frame */
    GMCbs cbs = { 0 };
    cbs.update = cb_update;
    cbs.render = cb_render;
    GMotor motor;
    if (GM_Init(&motor, &cfg, &cbs, NULL) != GM_OK) return 1;
    if (shot) {
        for (g_frame = 0; g_frame < g_frames; g_frame++) {
            GM_Tick(&motor, 1.0 / 60.0);
            GM_Draw(&motor);
        }
    } else {
        GM_Run(&motor, rl_clock, NULL, rl_sleep, NULL, 1000.0 / 60.0);
    }

    for (int i = 0; i < 8; i++) {
        if (audioReady && IsSoundValid(sounds[i])) UnloadSound(sounds[i]);
    }
    if (audioReady) CloseAudioDevice();
    RL_TEX_CanvasShutdown(&cancha);
    bg_shutdown();
    PONG_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
