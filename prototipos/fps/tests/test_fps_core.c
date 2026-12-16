/* test_fps_core.c — ORÁCULO de B-F1 (headless, determinista)
 *
 * Checks de mecánica + determinismo memcmp + golden espejo.
 * Con --golden: imprime la traza para regenerar tests/golden/fps_trace.golden.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "../src/fps_core.h"

static int fails = 0;
static int golden = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FALLA: %s\n", msg); fails++; } \
    else if (!golden) { printf("ok: %s\n", msg); } \
} while (0)

static void input_zero(FpsInput *in) { memset(in, 0, sizeof *in); }

/* corre n pasos con la misma entrada */
static void correr(FpsPlayer *p, const FpsMap *m, const FpsInput *in, int n) {
    for (int i = 0; i < n; i++) fps_player_update(p, m, in, 1.0f / 60.0f);
}

static void mapa_basico(FpsMap *m) {
    fps_map_clear(m);
    fps_map_add(m, 0, -0.5f, 0, 20, 0.5f, 20);   /* suelo */
    fps_map_add(m, 5, 1, 0, 1, 1, 1);            /* caja al frente (+X) */
    fps_map_add(m, -2, 0.25f, 0, 1, 0.25f, 1);   /* escalon bajo (-X) */
}

int main(int argc, char **argv) {
    golden = (argc > 1 && strcmp(argv[1], "--golden") == 0);
    FpsMap m; mapa_basico(&m);
    FpsInput in; FpsPlayer p;

    /* 1. caminar: velocidad de crucero ~= WALK tras 1 s */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    correr(&p, &m, &in, 60);
    float sp = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(fabsf(sp - FPS_WALK_SPEED) < 0.05f, "caminar alcanza velocidad de crucero");
    CHECK(p.z < -4.0f, "caminar avanza");

    /* 2. sprint más rápido que caminar */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f; in.sprint = true;
    correr(&p, &m, &in, 60);
    float sp_sprint = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_sprint > sp + 1.0f, "sprint supera walk");

    /* 3. agacharse: más lento y ojos bajan */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f; in.crouch = true;
    correr(&p, &m, &in, 60);
    float sp_crouch = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_crouch < sp - 1.0f, "crouch va más lento");
    CHECK(p.eye < FPS_STAND_EYE - 0.4f, "ojos bajan al agacharse");

    /* 4. salto: sale del suelo y aterriza */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.jump = true;
    fps_player_update(&p, &m, &in, 1.0f / 60.0f);
    CHECK(!p.grounded && p.vy > 0.0f, "salto despega");
    input_zero(&in);
    correr(&p, &m, &in, 120);
    CHECK(p.grounded && fabsf(p.y) < 0.001f, "salto aterriza en el suelo");

    /* 5. colisión: la caja frena al jugador en X */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_x = 1.0f; /* strafe +X hacia la caja en (5,0) */
    correr(&p, &m, &in, 240);
    CHECK(p.x < 5.0f - 1.0f - FPS_PLAYER_RADIUS + 0.01f, "la caja bloquea en X");

    /* 6. step-up: el escalon bajo se sube caminando (30 frames = encima) */
    fps_player_init(&p, 0, 0);
    p.yaw = 1.57079637f; /* mirar -X */
    input_zero(&in); in.move_z = 1.0f;
    correr(&p, &m, &in, 30);
    CHECK(p.y > 0.3f, "step-up sube el escalon");

    /* 7. fricción: sin entrada, el jugador se detiene */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    correr(&p, &m, &in, 60);
    input_zero(&in);
    correr(&p, &m, &in, 120);
    float sp_fin = sqrtf(p.vx * p.vx + p.vz * p.vz);
    CHECK(sp_fin < 0.01f, "friccion detiene al jugador");

    /* 8. yaw cambia la dirección de avance */
    fps_player_init(&p, 0, 0);
    p.yaw = -1.57079637f; /* mirar +X */
    input_zero(&in); in.move_z = 1.0f;
    correr(&p, &m, &in, 30);
    CHECK(p.x > 1.0f && fabsf(p.z) < 0.1f, "yaw gira el avance a +X");

    /* 9. pitch se acota en +-89 grados */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.mdy = -100000.0f;
    fps_player_update(&p, &m, &in, 1.0f / 60.0f);
    CHECK(p.pitch <= 1.5533f, "pitch acotado arriba");
    input_zero(&in); in.mdy = 100000.0f;
    fps_player_update(&p, &m, &in, 1.0f / 60.0f);
    CHECK(p.pitch >= -1.5533f, "pitch acotado abajo");

    /* 10. render pose interpola entre prev y actual */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.move_z = 1.0f;
    fps_player_update(&p, &m, &in, 1.0f / 60.0f);
    float ex, ey, ez, yaw, pitch;
    fps_player_render_pose(&p, 0.0f, &ex, &ey, &ez, &yaw, &pitch);
    CHECK(fabsf(ex - p.px) < 1e-6f, "alpha 0 = estado previo");

    /* 11. levantarse bloqueado: crouch bajo una tapa no se levanta */
    FpsMap m2; fps_map_clear(&m2);
    fps_map_add(&m2, 0, -0.5f, 0, 20, 0.5f, 20);
    fps_map_add(&m2, 0, 1.7f, 0, 2, 0.5f, 2);   /* tapa a 1.2 m del suelo */
    fps_player_init(&p, 0, 0);
    input_zero(&in); in.crouch = true;
    fps_player_update(&p, &m2, &in, 1.0f / 60.0f);
    input_zero(&in);
    fps_player_update(&p, &m2, &in, 1.0f / 60.0f);
    CHECK(p.crouching && p.height == FPS_CROUCH_HEIGHT, "levantarse bloqueado bajo tapa");

    /* 12. determinismo: dos carreras idénticas → bytes idénticos */
    FpsPlayer a, b;
    fps_player_init(&a, -3, -3); fps_player_init(&b, -3, -3);
    for (int i = 0; i < 600; i++) {
        input_zero(&in);
        in.move_z = (i % 120 < 60) ? 1.0f : 0.0f;
        in.move_x = (i % 60 < 30) ? 0.7f : -0.4f;
        in.sprint = (i % 240 < 120);
        in.crouch = (i % 360 > 300);
        in.jump = (i % 180 == 0);
        in.mdx = (float)(i % 7) - 3.0f;
        in.mdy = (float)(i % 5) - 2.0f;
        fps_player_update(&a, &m, &in, 1.0f / 60.0f);
        fps_player_update(&b, &m, &in, 1.0f / 60.0f);
    }
    CHECK(memcmp(&a, &b, sizeof a) == 0, "determinismo x2 runs idénticos");

    /* golden espejo: traza de la carrera 12 con la posición cada 60 pasos,
     * comparada byte a byte contra tests/golden/fps_trace.golden */
    char traza[4096];
    size_t n = 0;
    FpsPlayer g;
    fps_player_init(&g, -3, -3);
    for (int i = 0; i < 600; i++) {
        input_zero(&in);
        in.move_z = (i % 120 < 60) ? 1.0f : 0.0f;
        in.move_x = (i % 60 < 30) ? 0.7f : -0.4f;
        in.sprint = (i % 240 < 120);
        in.crouch = (i % 360 > 300);
        in.jump = (i % 180 == 0);
        in.mdx = (float)(i % 7) - 3.0f;
        in.mdy = (float)(i % 5) - 2.0f;
        fps_player_update(&g, &m, &in, 1.0f / 60.0f);
        if ((i + 1) % 60 == 0)
            n += (size_t)snprintf(traza + n, sizeof traza - n,
                                  "TRACE %d %.6f %.6f %.6f %.6f\n",
                                  i + 1, g.x, g.y, g.z, g.yaw);
    }
    if (golden) {
        printf("%s", traza);
        return 0;
    }
    FILE *f = fopen("tests/golden/fps_trace.golden", "rb");
    if (!f) {
        printf("FALLA: golden ausente (tests/golden/fps_trace.golden)\n");
        fails++;
    } else {
        char dorada[4096];
        size_t leido = fread(dorada, 1, sizeof dorada - 1, f);
        fclose(f);
        dorada[leido] = '\0';
        if (leido != n || memcmp(dorada, traza, n) != 0) {
            printf("FALLA: golden diverge (%zu bytes vs %zu)\n", leido, n);
            fails++;
        } else {
            printf("ok: golden espejo byte a byte (%zu bytes)\n", n);
        }
    }

    printf("%s (%d fallos)\n", fails == 0 ? "VERDE" : "ROJO", fails);
    return fails == 0 ? 0 : 1;
}
