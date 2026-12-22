/* nogame — el motor vive SIN assets (M1-4/G3).
 *
 * Binario que arranca sobre la fachada gmotor y muestra una demo interna
 * 100% procedural: CERO archivos de assets (sin .pak, sin textures, sin
 * fuentes, sin sonidos — solo la fuente por defecto embebida de raylib y
 * primitivas de dibujo). Espejo del nogame.lua de LÖVE (fichas L1/L12):
 * "el motor corre sin assets" como requisito demostrable.
 *
 * Uso:  ./build/nogame [--shot ruta.png --frames N]
 * La captura corre con dt fijo sintético (1/60) y es DETERMINISTA: dos
 * corridas con los mismos --frames imprimen el mismo estado final.
 */
#include "raylib.h"

#include "../../modules/gmotor/src/gmotor.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 960
#define HEIGHT 600

typedef struct {
    float x, y, vx, vy, r;
    Color c;
} Ball;

#define NBOLAS 12
static Ball balls[NBOLAS];
static float clock;

typedef struct {
    bool shot;
    int frames;
    int frame;
} Ctx;

static Ctx ctx;

/* Color procedural determinista sin rand(): seno + indice. */
static Color color_i(int i)
{
    float t = 0.5f + 0.5f * sinf(i * 1.7f);
    float u = 0.5f + 0.5f * cosf(i * 2.3f);
    return (Color){ (unsigned char)(80 + 175 * t),
                    (unsigned char)(60 + 175 * u),
                    (unsigned char)(120 + 120 * t * u), 255 };
}

static void nogame_load(GMotor* m, void* ud)
{
    (void)m; (void)ud;
    /* semilla FIJA: cero aleatoriedad sin sembrar (contrato determinista) */
    for (int i = 0; i < NBOLAS; i++) {
        float a = i * 2.39996f; /* espiral dorada, determinista */
        balls[i].x = WIDTH * 0.5f + 200.0f * cosf(a);
        balls[i].y = HEIGHT * 0.5f + 150.0f * sinf(a);
        balls[i].vx = 120.0f * cosf(a * 1.13f);
        balls[i].vy = 90.0f * sinf(a * 1.13f);
        balls[i].r = 14.0f + 8.0f * (i % 4);
        balls[i].c = color_i(i);
    }
    clock = 0.0f;
}

static void nogame_update(GMotor* m, double dt, void* ud)
{
    (void)m; (void)ud;
    clock += (float)dt;
    for (int i = 0; i < NBOLAS; i++) {
        Ball* b = &balls[i];
        b->x += b->vx * (float)dt;
        b->y += b->vy * (float)dt;
        if (b->x < b->r) { b->x = b->r; b->vx = -b->vx; }
        if (b->x > WIDTH - b->r) { b->x = WIDTH - b->r; b->vx = -b->vx; }
        if (b->y < b->r) { b->y = b->r; b->vy = -b->vy; }
        if (b->y > HEIGHT - b->r) { b->y = HEIGHT - b->r; b->vy = -b->vy; }
    }
    if (ctx.shot && ctx.frame >= ctx.frames - 1) GM_Quit(m, 0);
}

static void nogame_render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)alpha; (void)ud;
    ClearBackground((Color){ 12, 14, 24, 255 });

    /* rejilla procedural */
    for (int gx = 0; gx <= WIDTH; gx += 48)
        DrawLine(gx, 0, gx, HEIGHT, (Color){ 255, 255, 255, 10 });
    for (int gy = 0; gy <= HEIGHT; gy += 48)
        DrawLine(0, gy, WIDTH, gy, (Color){ 255, 255, 255, 10 });

    /* halo pulsante (función del reloj del paso fijo) */
    float pulso = 0.5f + 0.5f * sinf(clock * 2.0f);
    DrawCircleLines(WIDTH / 2, HEIGHT / 2, 90 + 30 * pulso,
                    (Color){ 80, 255, 200, (unsigned char)(90 + 100 * pulso) });

    for (int i = 0; i < NBOLAS; i++)
        DrawCircleV((Vector2){ balls[i].x, balls[i].y }, balls[i].r, balls[i].c);

    DrawText("ProtoLab: el motor vive SIN assets", 24, 24, 22, RAYWHITE);
    DrawText(TextFormat("t=%.2f  bolas=%d", clock, NBOLAS), 24, 52, 18,
             (Color){ 160, 200, 255, 220 });
}

static double g_clock;
int main(int argc, char** argv)
{
    int shot = 0, frames = 120;
    const char* shotPath = "/tmp/nogame.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }
    ctx.shot = shot != 0;
    ctx.frames = frames;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WIDTH, HEIGHT, "nogame - ProtoLab (sin assets)");
    SetTargetFPS(60);

    GMotor gm;
    GMCfg cfg = GM_DefaultCfg();
    cfg.first_dt_zero = false;
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.load = nogame_load;
    cbs.update = nogame_update;
    cbs.render = nogame_render;
    GM_Init(&gm, &cfg, &cbs, NULL);

    while (!WindowShouldClose() && !GM_ShouldExit(&gm)) {
        float dt = shot ? 1.0f / 60.0f : GetFrameTime();
        if (shot) g_clock += dt;
        GM_Tick(&gm, dt);
        GM_Draw(&gm);
        ctx.frame++;

        if (shot && ctx.frame == frames) {
            TakeScreenshot(shotPath);
            fprintf(stderr,
                    "estado=%d t=%.2f bola0=(%.2f,%.2f) v=(%.2f,%.2f) ticks=%llu updates=%llu draws=%llu\n",
                    0, clock, balls[0].x, balls[0].y, balls[0].vx, balls[0].vy,
                    (unsigned long long)gm.stats.ticks,
                    (unsigned long long)gm.stats.updates,
                    (unsigned long long)gm.stats.draws);
            printf("captura: %s\n", shotPath);
        }
    }

    CloseWindow();
    return 0;
}
