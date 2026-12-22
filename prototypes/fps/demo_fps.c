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
#include "raymath.h"
#include "stubs/fps_glb_stub.h"
#include "stubs/fps_iqm.h"
#include "stubs/fps_bots_stub.h"
#include "stubs/fps_collide3d_stub.h"
#include "src/fps_core.h"
#include "../../modules/repr3d/src/rlr3.h"

typedef struct {
    Vector3 pos;
    float   ttl;
    bool    target_hit;
    Vector3 vel;   /* B-F38: velocidad (solo casquillos) */
    bool    smoke;  /* B-F40: nube gris que crece */
    bool    marca; /* B-F55: agujero de bala en pared */
    bool    blood; /* B-F59: charco donde cae un blanco */
    bool    quema;  /* B-F80: quemadura de la explosión */
    bool    trace;  /* B-F100: trazadora del disparo */
    Vector3 fin;    /* B-F100: destino de la trazadora */
    bool    chispa; /* B-F103: chispa de impacto en pared */
    bool    polvo;  /* B-F104: nube de polvo del impacto */
    bool    wave;   /* B-F105: onda expansiva de la explosión */
    int     cw;     /* B-F112: arma del casquillo (tinte) */
} Efecto;

#define MAX_EFECTOS 64

static bool g_shot_mode = false;
static int  g_frame = 0;
static Model g_model_rifle;
static Model g_ak_w;          /* mallas de trabajo: vértices en espacio-mundo */
static bool  g_model_ok = false;
/* actores/armas IQM vendrados de Red Eclipse (CC-BY-SA 4.0, ver
 * assets/re/LICENSE-CC-BY-SA.txt): 7 tipos de bot + 7 armas + granada */
typedef struct {
    FpsIqm iqm;
    float  clock;
    float  px, pz;            /* pos previa del bot: detectar movimiento */
} FpsActor;
static FpsActor g_actores[7];
static FpsIqm  g_weapons_iqm[FPS_W_COUNT];
static int     g_weapon_anim[FPS_W_COUNT][3];   /* idle, disparo, recarga */
static float   g_weapon_mult[FPS_W_COUNT];      /* normaliza largo a 0.75 m */
static FpsIqm  g_grenade_iqm;
static float   g_grenade_clock = 0.0f;
static bool  g_audio_ok = false;
static Sound g_snd_shot, g_snd_reload, g_snd_explosion, g_snd_step,
             g_snd_hit, g_snd_change, g_snd_bounce, g_snd_jump,
             g_snd_melee, g_snd_dolor, g_snd_launch, g_snd_latido,
             g_snd_clink, g_snd_win, g_snd_lose, g_snd_cancel;

typedef struct {
    FpsMap   map;
    FpsPlayer player;
    FpsInput  input;
    FpsCombat combat;
    FpsTargetSet  target_set;
    FpsStats  stats;
    FpsGrenades granaderas;
    FpsHitEvent last_hit;
    Efecto    efectos[MAX_EFECTOS];
    int       n_efectos;
    float     flash;               /* fogonazo del viewmodel */
    float     vm_kick;             /* B-F24: retroceso visual del arma */
    float     damage_ttl;            /* B-F28: viñeta de daño recibido */
    float     cam_kick;            /* B-F30: punch de pitch al disparar */
    float     flash_ttl;           /* B-F37: destello de pantalla por explosión */
    float     bot_step_t[4];       /* B-F44: cadencia de pisadas de bots */
    float     bot_prev_x[4], bot_prev_z[4];
    bool      pause;               /* B-F51: pausa con P */
    float     ping_mx, ping_my;    /* B-F74: dirección del último disparo de bot */
    float     ping_ttl;            /* B-F74: vida del ping en el radar */
    float     hitmark;             /* ttl del hitmarker (B-F12) */
    bool      hitkill;             /* el golpe mato */
    float     dmg_dir;             /* angulo relativo del ultimo dano (B-F12) */
    float     dmg_ttl;             /* ttl del indicador de dano */
    float     bob_prev;            /* pisada: cruce de fase del bob (B-F18) */
    float     round_t;             /* B-F22: temporizador de ronda */
    int       rounds_ok, rounds_perd;  /* B-F82: marcador entre rondas */
    float     latido_t;            /* B-F60: cadencia del latido */
    int       rafaga;              /* B-F61: disparos seguidos */
    bool      fire_prev;           /* B-F61: gatillo del frame previo */
    bool      jingle_hecho;        /* B-F72: jingle de fin de ronda */
    bool      sigilo;              /* B-F58: caminar con ALT */ 
    bool      round_ok;            /* todos los targets caidos */
    bool      round_lost;       /* el jugador cayo */
    int       shots, impactos;  /* B-F90: precision de la ronda */
    float     blood_ttl;          /* B-F92: salpicadura en pantalla */
    float     tajo_ttl;            /* B-F117: destello del tajo del cuchillo */
    float     ult_baja_t;          /* B-F96: racha de bajas */
    int       racha;
    int       max_racha;           /* B-F113: mejor racha de la ronda */
    int       bajas_round;         /* B-F118: bajas del jugador en la ronda */
    FpsTarget respawn_def[FPS_MAX_TARGETS];  /* B-F54: copia de la galeria */
    float     respawn_t[FPS_MAX_TARGETS];  /* B-F54: cuenta atras por blanco */
    float     dead_t[FPS_MAX_TARGETS]; /* B-F108: tiempo desde la baja */
    float     spawn_flash[FPS_MAX_TARGETS]; /* B-F110: destello al reaparecer */
    char      feed[4][40];         /* kill feed (B-F15) */
    float     feed_ttl[4];
    int       feed_head;
    bool      alive_prev[FPS_MAX_TARGETS];
    int  acc_fwd, acc_back, acc_left, acc_right, acc_jump, acc_sprint, acc_crouch;
    bool exit;
} Game;

static const char *d_name(const Game *j) {
    return fps_weapon_def(j->combat.actual)->name;
}

static Game g_j;

/* ---- mapa: geometría por código (bloques estilo de_dust simplificado) --- */
static void map_build(FpsMap *m) {
    fps_map_clear(m);
    /* suelo 40x40 en baldosas de 5x5: un quad gigante cruza el plano de
     * cámara y el clipper del backend software corrompe el z-buffer de
     * media pantalla, bloqueando lo dibujado después (viewmodel) */
    for (int tx = 0; tx < 8; tx++)
        for (int tz = 0; tz < 8; tz++)
            fps_map_add(m, -17.5f + tx * 5.0f, -0.5f, -17.5f + tz * 5.0f,
                        2.5f, 0.5f, 2.5f);
    /* muros perimetrales */
    fps_map_add(m, 0, 2.0f, -20, 20, 2, 0.5f);
    fps_map_add(m, 0, 2.0f,  20, 20, 2, 0.5f);
    fps_map_add(m, -20, 2.0f, 0, 0.5f, 2, 20);
    fps_map_add(m,  20, 2.0f, 0, 0.5f, 2, 20);
    /* muro central con doble puerta: hueco x en [-6,6] para que las calles
     * de tiro desde el spawn (8,14) a los blancos de (0,-10) y (±3,-20)
     * queden libres; segmentos al este y oeste */
    fps_map_add(m, -13, 2.0f, 0, 7, 2, 0.5f);
    fps_map_add(m,  13, 2.0f, 0, 7, 2, 0.5f);
    /* site A (norte): nido de cajas + muret, lejos del carril central */
    fps_map_add(m, -9, 1, -10, 1, 1, 1);
    fps_map_add(m, -9, 1, -7.5f, 1, 1, 1);
    fps_map_add(m, -9, 3, -10, 1, 1, 1);      /* apilada */
    fps_map_add(m,  9, 1, -11, 1, 1, 1);
    fps_map_add(m,  9, 1, -8.5f, 1, 1, 1);
    fps_map_add(m, 0, 1.5f, -15, 3, 1.5f, 1); /* muret bajo al fondo */
    /* site B (sur): cover simétrico junto al spawn */
    fps_map_add(m, -10, 1, 10, 1, 1, 1);
    fps_map_add(m, -10, 1, 7.5f, 1, 1, 1);
    fps_map_add(m, 12, 1, 6, 1, 1, 1);
    fps_map_add(m, -10, 1.5f, 8, 3, 1.5f, 1);  /* muret bajo */
    /* columnatas laterales: corredores este/oeste con pillar-hopping */
    for (int i = 0; i < 4; i++) {
        float z = -12.0f + i * 8.0f;
        fps_map_add(m, -16, 2, z, 0.8f, 2, 0.8f);
        fps_map_add(m,  16, 2, z, 0.8f, 2, 0.8f);
    }
    fps_map_add(m, 0, 1, 12, 1, 1, 1);
    fps_map_add(m, 0, 3, 12, 1, 1, 1);
    fps_map_add(m, 0, 5, 12, 1, 1, 1);         /* torre de 3 */
    /* escalones hacia la torre (cada peldaño sube 0.5 m ≤ FPS_STEP_HEIGHT) */
    fps_map_add(m, -3.5f, 0.25f, 12, 0.5f, 0.25f, 1);
    fps_map_add(m, -2.5f, 0.5f, 12, 0.5f, 0.5f, 1);
    fps_map_add(m, -1.5f, 0.75f, 12, 0.5f, 0.75f, 1);
}

/* ---- terreno real (ronda 4 admin): colinas alrededor de la plaza ----
 * rlr3 heightmap procedural (value noise fBm determinista) + malla con
 * LOD; la plaza central (r<12 m) queda plana para el combate y las
 * cajas, la falda sube suave hasta los muros (profundidad y altura). */
#define TER_N 65
#define TER_STEP 0.625f          /* (TER_N-1)*PASO = 40 m de mapa */
static float g_ter[TER_N * TER_N];
static int   g_ter_mesh = -1;

static float ter_altura(float x, float z) {
    float fx = (x + 20.0f) / TER_STEP;
    float fz = (z + 20.0f) / TER_STEP;
    int x0 = (int)fx, z0 = (int)fz;
    if (x0 < 0) x0 = 0;
    if (x0 > TER_N - 2) x0 = TER_N - 2;
    if (z0 < 0) z0 = 0;
    if (z0 > TER_N - 2) z0 = TER_N - 2;
    float tx = fx - (float)x0, tz = fz - (float)z0;
    float h00 = g_ter[z0 * TER_N + x0];
    float h10 = g_ter[z0 * TER_N + x0 + 1];
    float h01 = g_ter[(z0 + 1) * TER_N + x0];
    float h11 = g_ter[(z0 + 1) * TER_N + x0 + 1];
    float a = h00 + (h10 - h00) * tx;
    float b = h01 + (h11 - h01) * tx;
    return a + (b - a) * tz;
}

static void terrain_build(void) {
    if (g_ter_mesh >= 0) return;   /* el terreno es fijo: una sola vez */
    RLR3_Init(1u);
    RLR3_HeightmapProcedural(g_ter, TER_N, TER_N, 0.0f, 2.6f, 5.0f, 4, 0,
                             777u);
    for (int j = 0; j < TER_N; j++) {
        for (int i = 0; i < TER_N; i++) {
            float x = -20.0f + (float)i * TER_STEP;
            float z = -20.0f + (float)j * TER_STEP;
            float d = sqrtf(x * x + z * z);
            float m = (d - 12.0f) / 14.0f;
            if (m < 0.0f) m = 0.0f;
            if (m > 1.0f) m = 1.0f;
            m = m * m * (3.0f - 2.0f * m);
            g_ter[j * TER_N + i] *= m;
            /* los blancos de la galería quedan en terreno plano */
            static const float target_hit[3][2] = {
                { 0.0f, -10.0f }, { -3.0f, -20.0f }, { 3.0f, -20.0f }
            };
            for (int k = 0; k < 3; k++) {
                float dx = x - target_hit[k][0], dz = z - target_hit[k][1];
                float db = sqrtf(dx * dx + dz * dz);
                float mb = (db - 2.5f) / 3.0f;
                if (mb < 0.0f) mb = 0.0f;
                if (mb > 1.0f) mb = 1.0f;
                mb = mb * mb * (3.0f - 2.0f * mb);
                g_ter[j * TER_N + i] *= mb;
            }
        }
    }
    RLR3_TerrainCfg cfg = { 1.0f, TER_STEP, 2, -20.0f, -20.0f };
    g_ter_mesh = RLR3_TerrainFromHeight(g_ter, TER_N, TER_N, &cfg);
}

static void enlazar_input(Game *j) {
    /* feedback admin r1 (2026-12-16): faltaba GI_Init — ginput seguia sin
     * inicializar, GI_AddAction devolvia -1 y WASD no llegaba al nucleo
     * (solo el raton crudo de raylib funcionaba: "solo inclina la cabeza") */
    GI_Init(NULL);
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

static void efecto_push_ttl(Game *j, Vector3 pos, bool target_hit, float ttl,
                            bool smoke);

static void efecto_push(Game *j, Vector3 pos, bool target_hit) {
    efecto_push_ttl(j, pos, target_hit, target_hit ? 0.25f : 0.08f, false);
}

static void efecto_push_ttl(Game *j, Vector3 pos, bool target_hit, float ttl,
                            bool smoke) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    j->efectos[idx] = (Efecto){ pos, ttl, target_hit, (Vector3){ 0, 0, 0 }, smoke, false, false, false, false, (Vector3){ 0, 0, 0 }, false, false, false, 0 };
    j->n_efectos++;
}

/* B-F80: quemadura oscura que deja la explosión en el suelo */
static void efecto_quemadura(Game *j, Vector3 pos) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    Efecto e = { pos, 10.0f, false, (Vector3){ 0, 0, 0 },
                 false, false, false, true, false, (Vector3){ 0, 0, 0 }, false, false, false, 0 };
    j->efectos[idx] = e;
    j->n_efectos++;
}

/* B-F59: charco de sangre plano donde cae un blanco */
static void efecto_blood(Game *j, Vector3 pos) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    Efecto e = { pos, 8.0f, false, (Vector3){ 0, 0, 0 }, false, false, true, false, false, (Vector3){ 0, 0, 0 }, false, false, false, 0 };
    j->efectos[idx] = e;
    j->n_efectos++;
}

/* B-F55: agujero de bala persistente en el punto de impacto */
static void efecto_marca(Game *j, Vector3 pos) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    Efecto e = { pos, 6.0f, false, (Vector3){ 0, 0, 0 }, false, true, false, false, false, (Vector3){ 0, 0, 0 }, false, false, false, 0 };
    j->efectos[idx] = e;
    j->n_efectos++;
}

/* B-F100: trazadora — punteado del cañón al punto de impacto, 0.22 s */
static void trace_effect(Game *j, Vector3 pos, Vector3 fin) {
    int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                         : (j->n_efectos % MAX_EFECTOS);
    Efecto e = { pos, 0.22f, false, (Vector3){ 0, 0, 0 }, false, false,
                 false, false, true, fin, false, false, false, 0 };
    j->efectos[idx] = e;
    j->n_efectos++;
}

/* B-F103: chispas de impacto en pared — 3 partículas que rebotan hacia
 * el tirador (reflexión del impacto perpendicular), vel determinista */
static void efecto_chispa(Game *j, Vector3 pos) {
    Vector3 eye_pos = { j->player.x, j->player.y + j->player.eye, j->player.z };
    Vector3 dir = Vector3Normalize(Vector3Subtract(eye_pos, pos));
    for (int k = 0; k < 3; k++) {
        int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                             : (j->n_efectos % MAX_EFECTOS);
        int s = g_frame * 7 + k * 13;
        float v = 6.0f + (s % 9) * 0.9f;
        Efecto e = { pos, 2.0f, false,
                     (Vector3){ dir.x * v + (((s % 20) - 10) * 0.1f),
                                dir.y * v + 1.5f + (s % 7) * 0.15f,
                                dir.z * v + (((s / 3) % 20) - 10) * 0.1f },
                     false, false, false, false, false, (Vector3){ 0, 0, 0 },
                     true, false, false, 0 };
        j->efectos[idx] = e;
        j->n_efectos++;
    }
}

/* ---- sonidos procedurales (B-F10): sintetizados, sin assets ---- */
static short *snd_burst(int frames, int seed) {
    short *m = malloc(sizeof(short) * (size_t)frames);
    uint32_t st = (uint32_t)seed;
    for (int i = 0; i < frames; i++) {
        st = st * 1664525u + 1013904223u;
        m[i] = (short)((int)(st >> 16) - 32768);
    }
    return m;
}

static Wave snd_wave(int ms, int kind) {
    int sr = 22050, n = sr * ms / 1000;
    short *ruido = snd_burst(n, 1234 + kind * 77);
    short *data = malloc(sizeof(short) * (size_t)n);
    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)sr;
        float v = (float)ruido[i] / 32768.0f;
        float out = 0.0f;
        if (kind == 0) {          /* disparo: chasquido + golpe grave */
            out = v * expf(-t * 60.0f) * 0.7f
                + sinf(6.2831853f * 70.0f * t) * expf(-t * 40.0f) * 0.5f;
        } else if (kind == 1) {   /* recarga: dos clics */
            float e1 = expf(-fmaxf(t - 0.030f, 0.0f) * 90.0f) * (t >= 0.030f ? 1.0f : 0.0f);
            float e2 = expf(-fmaxf(t - 0.100f, 0.0f) * 90.0f) * (t >= 0.100f ? 1.0f : 0.0f);
            out = (e1 + e2) * v * 0.4f;
        } else if (kind == 4) {   /* tick de hit: seno agudo muy corto */
            out = sinf(6.2831853f * 1150.0f * t) * expf(-t * 140.0f) * 0.5f;
        } else if (kind == 9) {   /* dolor: dos golpes graves bajos */
            float g1 = sinf(6.2831853f * 95.0f * t) * expf(-t * 30.0f) * 0.8f;
            float g2 = sinf(6.2831853f * 75.0f * t)
                       * expf(-fmaxf(t - 0.07f, 0.0f) * 35.0f)
                       * (t >= 0.07f ? 0.9f : 0.0f);
            out = g1 + g2;
        } else if (kind == 8) {   /* cuchillo: silbido + impacto corto */
            float silbido = v * sinf(6.2831853f * (900.0f + 2500.0f * t) * t)
                            * expf(-t * 35.0f) * 0.25f;
            float thock = sinf(6.2831853f * 140.0f * t)
                          * expf(-fmaxf(t - 0.045f, 0.0f) * 80.0f)
                          * (t >= 0.045f ? 0.9f : 0.0f);
            out = silbido + thock;
        } else if (kind == 7) {   /* aterrizaje: golpe sordo doble */
            out = sinf(6.2831853f * 110.0f * t) * expf(-t * 45.0f) * 1.1f
                + sinf(6.2831853f * 85.0f * t) * expf(-fmaxf(t - 0.04f, 0.0f) * 60.0f)
                  * (t >= 0.04f ? 0.7f : 0.0f);
        } else if (kind == 6) {   /* rebote de granada: golpe seco grave */
            out = sinf(6.2831853f * 170.0f * t) * expf(-t * 70.0f) * 0.9f
                + v * expf(-t * 200.0f) * 0.15f;
        } else if (kind == 5) {   /* cambio de arma: clac metalico doble */
            float e1 = expf(-fmaxf(t - 0.012f, 0.0f) * 160.0f) * (t >= 0.012f ? 1.0f : 0.0f);
            float e2 = expf(-fmaxf(t - 0.055f, 0.0f) * 130.0f) * (t >= 0.055f ? 1.0f : 0.0f);
            out = sinf(6.2831853f * 780.0f * t) * e1 * 0.35f
                + sinf(6.2831853f * 520.0f * t) * e2 * 0.30f;
        } else if (kind == 13) {  /* victoria: tres notas ascendentes */
            float f3 = t < 0.14f ? 523.0f : (t < 0.28f ? 659.0f : 784.0f);
            float tt = fmodf(t, 0.14f);
            out = sinf(6.2831853f * f3 * t)
                  * expf(-tt * 10.0f) * 0.5f;
        } else if (kind == 15) {  /* B-F83: recarga interrumpida, blip descendente */
            out = sinf(6.2831853f * (600.0f - 300.0f * t) * t)
                  * expf(-t * 18.0f) * 0.5f;
        } else if (kind == 14) {  /* derrota: tono grave descendente */
            out = sinf(6.2831853f * (200.0f - 120.0f * t) * t)
                  * expf(-t * 3.0f) * 0.5f;
        } else if (kind == 12) {  /* clink: casquillo bota en el suelo */
            float e12 = expf(-t * 120.0f);
            out = (sinf(6.2831853f * 2400.0f * t) * 0.5f
                   + sinf(6.2831853f * 3600.0f * t) * 0.3f) * e12;
        } else if (kind == 11) {  /* latido: lub-dub grave de vida baja */
            float l1 = sinf(6.2831853f * 58.0f * t) * expf(-t * 22.0f);
            float l2 = sinf(6.2831853f * 50.0f * t)
                       * expf(-fmaxf(t - 0.16f, 0.0f) * 25.0f)
                       * (t >= 0.16f ? 0.8f : 0.0f);
            out = (l1 + l2) * 0.9f;
        } else if (kind == 10) {  /* lanzamiento de granada: whoosh de aire */
            float env = sinf(3.1415926f * fminf(t / 0.22f, 1.0f));
            float g = 0.0f;
            int w = 18;
            for (int k = (i > w ? -w : -i); k <= 0; k++) g += (float)ruido[i + k];
            g /= (float)(2 * w + 1);
            out = g * env * 1.5f;
        } else if (kind == 3) {   /* paso: golpecito grave corto */
            float g = 0.0f;
            for (int k = (i > 8 ? -8 : -i); k <= 0; k++) g += (float)ruido[i + k];
            out = (g / 9.0f) * expf(-t * 55.0f) * 1.6f;
        } else {                  /* explosion: retumbo largo y grave */
            float g = 0.0f;
            int w = 48;
            for (int k = (i > w ? -w : -i); k <= 0; k++) g += (float)ruido[i + k];
            g /= (float)(2 * w + 1);
            out = g * expf(-t * 5.0f) * 2.2f;
        }
        if (out > 1.0f) out = 1.0f;
        if (out < -1.0f) out = -1.0f;
        data[i] = (short)(out * 30000.0f);
    }
    free(ruido);
    /* feedback admin r2: granada/explosion/paso saturaban (recorte duro).
     * Normalizamos el pico a 85%: mismo volumen percibido, sin distorsion */
    float pico = 0.0f;
    for (int i = 0; i < n; i++) {
        float a = fabsf((float)data[i]);
        if (a > pico) pico = a;
    }
    if (pico > 30600.0f) {
        float g = 27800.0f / pico;   /* 0.85 * 32767 */
        for (int i = 0; i < n; i++) data[i] = (short)((float)data[i] * g);
    }
    Wave w = { 0 };
    w.data = data;
    w.frameCount = n;
    w.sampleRate = sr;
    w.sampleSize = 16;
    w.channels = 1;
    return w;
}

static void snd_init(void) {
    if (g_shot_mode) return;   /* capturas headless: sin dispositivo de audio */
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    Wave wd = snd_wave(120, 0), wr = snd_wave(180, 1), we = snd_wave(600, 2);
    Wave wp = snd_wave(60, 3);
    Wave wh = snd_wave(30, 4);
    Wave wc = snd_wave(110, 5);
    Wave wb = snd_wave(60, 6);
    Wave ws = snd_wave(80, 7);
    Wave wm = snd_wave(90, 8);
    Wave wd2 = snd_wave(140, 9);
    Wave wl = snd_wave(240, 10);
    Wave wlb = snd_wave(450, 11);
    Wave wcl = snd_wave(60, 12);
    Wave wwn = snd_wave(450, 13), wls2 = snd_wave(600, 14);
    Wave wx = snd_wave(120, 15);
    g_snd_shot = LoadSoundFromWave(wd);
    g_snd_reload = LoadSoundFromWave(wr);
    g_snd_explosion = LoadSoundFromWave(we);
    g_snd_step = LoadSoundFromWave(wp);
    g_snd_hit = LoadSoundFromWave(wh);
    g_snd_change = LoadSoundFromWave(wc);
    g_snd_bounce = LoadSoundFromWave(wb);
    g_snd_jump = LoadSoundFromWave(ws);
    g_snd_melee = LoadSoundFromWave(wm);
    g_snd_dolor = LoadSoundFromWave(wd2);
    g_snd_launch = LoadSoundFromWave(wl);
    g_snd_latido = LoadSoundFromWave(wlb);
    g_snd_clink = LoadSoundFromWave(wcl);
    g_snd_win = LoadSoundFromWave(wwn);
    g_snd_lose = LoadSoundFromWave(wls2);
    g_snd_cancel = LoadSoundFromWave(wx);
    UnloadWave(wd); UnloadWave(wr); UnloadWave(we); UnloadWave(wp);
    UnloadWave(wh); UnloadWave(wl); UnloadWave(wlb); UnloadWave(wcl);
    UnloadWave(wwn); UnloadWave(wls2); UnloadWave(wx);
    __atomic_store_n(&g_audio_ok, true, __ATOMIC_RELEASE);
}

static bool g_mute = false;   /* B-F97: silencio con M */
/* feedback admin r1: menú de bienvenida (antes arrancaba directo al juego)
 * feedback r3: menú PRINCIPAL con JUGAR/OPCIONES/SALIR y pantalla de
 * opciones (sensibilidad, volumen, FOV); Escape en partida vuelve al menú */
static bool g_in_menu = true;
static int  g_menu_item = 0;        /* 0 JUGAR, 1 MODO, 2 OPCIONES, 3 SALIR */
#define MENU_N_ITEMS 4
static bool g_menu_options = false;
static int  g_opc_item = 0;         /* 0 sens, 1 volumen, 2 FOV */
static bool g_exit = false;
static float g_sens = 1.0f;         /* multiplicador de sensibilidad */
static float g_vol = 1.0f;          /* volumen maestro 0..1 */
static float g_fov = 75.0f;         /* FOV base */
/* ronda 3 admin: modos de juego — 0 RONDA (asalto progresivo), 1 DM A 10
 * (deathmatch libre, primero a 10 bajas, todos reaparecen) */
static int g_mode = 0;
static int g_dm_deaths = 0;        /* veces que el jugador murió en DM */
static float g_dm_respawn_j = 0.0f; /* temporizador de reaparición del jugador */
/* feedback admin r3: RONDAS con progresión — contador, aviso en pantalla,
 * curación al superar y bots más numerosos/rápidos cada ronda */
static int g_round_n = 1;
static float g_notice_t = 0.0f;
static char g_notice_txt[64] = "";

static void notice(const char *t, float s) {
    snprintf(g_notice_txt, sizeof g_notice_txt, "%s", t);
    g_notice_t = s;
}

static void snd_play(Sound s) { if (__atomic_load_n(&g_audio_ok, __ATOMIC_ACQUIRE) && !g_mute) PlaySound(s); }
/* Sin dispositivo de audio (i3 sin ALSA, p.ej.) los Sound quedan vacíos:
 * tocarlos con SetSoundVolume/Pitch crudo revienta el proceso. Todo el
 * ajuste pasa por aquí. */
static void snd_vol(Sound s, float v) { if (__atomic_load_n(&g_audio_ok, __ATOMIC_ACQUIRE)) SetSoundVolume(s, v); }
static void snd_pitch(Sound s, float p) { if (__atomic_load_n(&g_audio_ok, __ATOMIC_ACQUIRE)) SetSoundPitch(s, p); }

/* arranque: el audio se inicializa en un HILO aparte — con ALSA mal
 * configurado InitAudioDevice bloquea varios segundos y congelaba el
 * primer frame; ahora el juego corre ya y el audio entra cuando entra */
#include <pthread.h>
static pthread_t g_hilo_audio;
static volatile int g_hilo_audio_dado = 0;
static void *audio_hilo_fn(void *arg) {
    (void)arg;
    snd_init();
    pthread_detach(pthread_self());
    return NULL;
}
static void audio_start(void) {
    if (__sync_bool_compare_and_swap(&g_hilo_audio_dado, 0, 1))
        pthread_create(&g_hilo_audio, NULL, audio_hilo_fn, NULL);
}

/* B-F56: estado de ronda a cero (carga inicial y reinicio con ESPACIO) */
static void round_reset(void) {
    map_build(&g_j.map);
    fps_player_init(&g_j.player, 8.0f, 14.0f);
    g_j.player.yaw = 0.3217f; /* mirando a la galería de blancos (esquina) */
    memset(&g_j.input, 0, sizeof g_j.input);
    fps_weapons_init(&g_j.combat);
    /* ronda 6 admin: fuera los 4 blancos-pilar de la galería (z=-20 y
     * z=-35 quedaban DETRÁS del muro norte, fuera del mapa: no se movían,
     * no atacaban, reaparecían cada 4 s y contaban como enemigos). El
     * combate es solo contra bots. */
    fps_target_set_init(&g_j.target_set);
    g_j.target_set.count = 0;
    g_j.target_set.n_static_entities = 0;
    fps_stats_init(&g_j.stats);
    fps_bots_navigate(&g_j.map);   /* ronda 5: nav antes de spawn */
    fps_bots_reset();
    /* ronda 6 admin: arranque menos letal — ronda 1 con 2 bots, curva
     * suave, nacen LEJOS del jugador y con cooldown de disparo largo */
    {
        int nb = (g_mode == 1) ? 3 : (1 + g_round_n < FPS_MAX_BOTS
                                          ? 1 + g_round_n : FPS_MAX_BOTS);
        fps_bots_spawn_in(&g_j.target_set, nb, g_j.player.x, g_j.player.z);
        fps_bots_dificultad((g_mode == 1) ? 1.0f
                                          : 0.85f + 0.08f * (float)(g_round_n - 1));
        g_j.stats.invulnerability_time = 2.5f;   /* proteccion de spawn */
    }
    {
        char txt[48];
        if (g_mode == 1) snprintf(txt, sizeof txt, "DM A 10");
        else snprintf(txt, sizeof txt, "RONDA %d", g_round_n);
        notice(txt, 2.5f);
    }
    for (int i = 0; i < FPS_MAX_TARGETS; i++) {
        g_j.respawn_def[i] = g_j.target_set.targets[i];
        g_j.respawn_t[i] = 0.0f;
    }
    fps_grenades_init(&g_j.granaderas);
    g_j.n_efectos = 0;
    g_j.flash = 0.0f;
    g_j.hitmark = 0.0f; g_j.hitkill = false;
    for (int q = 0; q < FPS_MAX_TARGETS; q++) {
        g_j.dead_t[q] = 0.0f;
        g_j.spawn_flash[q] = 0.0f;
    }
    g_j.ping_ttl = 0.0f;
    g_j.vm_kick = 0.0f;
    g_j.damage_ttl = 0.0f;
    g_j.cam_kick = 0.0f;
    g_j.flash_ttl = 0.0f;
    g_j.dmg_dir = 0.0f; g_j.dmg_ttl = 0.0f;
    g_j.bob_prev = 0.0f;
    g_j.latido_t = 0.0f;
    g_j.rafaga = 0; g_j.fire_prev = false;
    g_j.jingle_hecho = false;
    g_j.round_t = 0.0f; g_j.round_ok = false; g_j.round_lost = false;
    g_j.shots = 0; g_j.impactos = 0;
    g_j.blood_ttl = 0.0f;
    g_j.tajo_ttl = 0.0f;
    g_j.bajas_round = 0;
    g_j.ult_baja_t = -10.0f; g_j.racha = 0; g_j.max_racha = 0;
    memset(g_j.feed, 0, sizeof g_j.feed);
    memset(g_j.feed_ttl, 0, sizeof g_j.feed_ttl);
    g_j.feed_head = 0;
    memset(g_j.alive_prev, 0, sizeof g_j.alive_prev);
    g_j.shots = 0; g_j.impactos = 0;
    g_j.blood_ttl = 0.0f;
    g_j.tajo_ttl = 0.0f;
    g_j.bajas_round = 0;
    g_j.ult_baja_t = -10.0f; g_j.racha = 0; g_j.max_racha = 0;
    g_dm_deaths = 0;
    g_dm_respawn_j = 0.0f;
}

/* ---- callbacks de la fachada gmotor ---- */
/* feedback admin: arranque lento — audio (ALSA tarda ~1 s en dar el
 * dispositivo) y el GLB del viewmodel se cargan en el frame 2, ya con la
 * ventana y el menú en pantalla; fps_load queda instantáneo */
static void recursos_diferidos(void);

static void fps_load(GMotor *m, void *ud) {
    (void)m; (void)ud;
    terrain_build();
    round_reset();
    g_j.rounds_ok = 0;
    g_j.rounds_perd = 0;
    enlazar_input(&g_j);
    if (getenv("FPS_RONDA") != NULL) {
        for (int i = 0; i < g_j.target_set.count; i++) g_j.target_set.targets[i].alive = false;
    }
}

static void recursos_diferidos(void) {
    audio_start();   /* en hilo: nunca bloquea el render */

    /* B-F5: viewmodel Sketchfab vía stub gassets-GLB. La normalización
     * (centrar + escalar a 0.75 m) se hornea en los vértices: el backend
     * RLSW no rasteriza mallas con matrices de escala pequeña. */
    g_model_rifle = fps_stub_load_glb("assets/weapon_ak47.glb");
    g_model_ok = g_model_rifle.meshCount > 0;
    if (g_model_ok) {
        BoundingBox bb = GetModelBoundingBox(g_model_rifle);
        float long_name = bb.max.z - bb.min.z;
        if (long_name > 0.001f) {
            float s = 0.75f / long_name;
            Vector3 c = { (bb.min.x + bb.max.x) * 0.5f,
                          (bb.min.y + bb.max.y) * 0.5f,
                          (bb.min.z + bb.max.z) * 0.5f };
            /* Normalizar (centrar + escalar) reconstruyendo mallas frescas:
             * los buffers ya subidos por el backend software no aceptan
             * reescritura in-situ ni vía UpdateMeshBuffer. */
            Mesh *frescas = calloc((size_t)g_model_rifle.meshCount, sizeof(Mesh));
            for (int i = 0; i < g_model_rifle.meshCount; i++) {
                Mesh *ms = &g_model_rifle.meshes[i];
                Mesh *fr = &frescas[i];
                fr->vertexCount = ms->vertexCount;
                fr->triangleCount = ms->triangleCount;
                fr->vertices = malloc(sizeof(float) * ms->vertexCount * 3);
                for (int v = 0; v < ms->vertexCount; v++) {
                    fr->vertices[v * 3 + 0] = (ms->vertices[v * 3 + 0] - c.x) * s;
                    fr->vertices[v * 3 + 1] = (ms->vertices[v * 3 + 1] - c.y) * s;
                    fr->vertices[v * 3 + 2] = (ms->vertices[v * 3 + 2] - c.z) * s;
                }
                fr->normals = ms->normals;
                fr->texcoords = ms->texcoords;
                fr->indices = ms->indices;
                fr->colors = ms->colors;
            }
            g_model_rifle.meshes = frescas;
            /* RLSW ignora la matriz por-draw de DrawMesh: el arma se hornea
             * por fotograma en espacio-mundo sobre mallas de trabajo propias
             * y se dibuja con matriz identidad. */
            g_ak_w = g_model_rifle;
            g_ak_w.meshes = calloc((size_t)g_model_rifle.meshCount, sizeof(Mesh));
            for (int i = 0; i < g_model_rifle.meshCount; i++) {
                const Mesh *fr = &frescas[i];
                Mesh *wk = &g_ak_w.meshes[i];
                wk->vertexCount = fr->vertexCount;
                wk->triangleCount = fr->triangleCount;
                wk->vertices = malloc(sizeof(float) * fr->vertexCount * 3);
                wk->normals = fr->normals;
                wk->texcoords = fr->texcoords;
                wk->indices = fr->indices;
                wk->colors = fr->colors;
            }
            /* RLSW no decodifica las imágenes embebidas del GLB: sin textura
             * el color vivía en los mapas, así que se aplica una paleta
             * determinista por material (metal, madera, pieza oscura). */
            {
                Color palette[] = {
                    (Color){ 70, 70, 75, 255 },    /* metal del arma */
                    (Color){ 92, 64, 42, 255 },    /* madera */
                    (Color){ 55, 58, 62, 255 },    /* pieza oscura */
                };
                for (int i = 0; i < g_model_rifle.materialCount; i++) {
                    g_model_rifle.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
                    g_model_rifle.materials[i].maps[MATERIAL_MAP_DIFFUSE].color =
                        palette[i % 3];
                }
            }
        }
    }

    /* actores IQM de Red Eclipse: 7 tipos de bot con animaciones de
     * esqueleto (idle/correr/disparar/morir según cada uno tiene) */
    {
        static const char *an_player[] = {
            "assets/re/actors/player/anims/idle.iqm",
            "assets/re/actors/player/anims/runcycle0.iqm",
            "assets/re/actors/player/anims/gun_fire.iqm",
            "assets/re/actors/player/anims/dead.iqm",
        };
        fps_iqm_load(&g_actores[0].iqm,
                       "assets/re/actors/player/RE_Player_male.iqm",
                       "assets/re/actors/player/diffuse.png",
                       an_player, 4, 1.8f);
        static const char *an_dancer[] = {
            "assets/re/actors/dancer/walk.iqm",
            "assets/re/actors/dancer/sprint.iqm",
            "assets/re/actors/dancer/jump.iqm",
        };
        fps_iqm_load(&g_actores[1].iqm,
                       "assets/re/actors/dancer/dancer.iqm",
                       "assets/re/actors/dancer/dancer_d.png",
                       an_dancer, 3, 1.9f);
        static const char *an_janitor[] = {
            "assets/re/actors/janitor/idle.iqm",
            "assets/re/actors/janitor/arm-shoot.iqm",
        };
        fps_iqm_load(&g_actores[2].iqm,
                       "assets/re/actors/janitor/janitor.iqm",
                       "assets/re/actors/janitor/diffuse.png",
                       an_janitor, 2, 1.9f);
        static const char *an_roller[] = {
            "assets/re/actors/roller/roller-idle.iqm",
            "assets/re/actors/roller/roller-forward.iqm",
            "assets/re/actors/roller/roller-explode.iqm",
        };
        fps_iqm_load(&g_actores[3].iqm,
                       "assets/re/actors/roller/roller.iqm",
                       "assets/re/actors/roller/roller_uv4.png",
                       an_roller, 3, 1.4f);
        static const char *an_sentry[] = {
            "assets/re/actors/sentry/idle.iqm",
            "assets/re/actors/sentry/forward.iqm",
            "assets/re/actors/sentry/death.iqm",
        };
        fps_iqm_load(&g_actores[4].iqm,
                       "assets/re/actors/sentry/drone.iqm",
                       "assets/re/actors/sentry/simple0_c.png",
                       an_sentry, 3, 1.6f);
        fps_iqm_load(&g_actores[5].iqm, "assets/re/actors/drone/drone.iqm",
                       "assets/re/actors/drone/diffuse.png", NULL, 0, 1.2f);
        fps_iqm_load(&g_actores[6].iqm,
                       "assets/re/actors/turret/turret_sphere.iqm",
                       "assets/re/actors/turret/diffuse.png", NULL, 0, 1.6f);
    }

    /* 7 armas IQM, mapeadas a FPS_W_*; anims en orden idle/disparo/recarga
     * (-1 cuando el arma no tiene esa animación) */
    {
        struct { const char *dir, *mesh, *tex;
                 const char *a_idle, *a_fire, *a_reload; } weapons[] = {
            { "assets/re/weapons/corroder", "corroder.iqm", "d.png",
              "idle.iqm", "shoot1.iqm", "reload.iqm" },
            { "assets/re/weapons/rifle", "rifle.iqm", "diffuse.png",
              "idle.iqm", "shoot.iqm", "reload.iqm" },
            { "assets/re/weapons/smg", "smg.iqm", "diffuse.png",
              NULL, "smg_fire.iqm", "smg_reload.iqm" },
            { "assets/re/weapons/plasma", "plasma_gun.iqm", "plasma_skin.png",
              "plasma_gun_idle.iqm", "plasma_gun_primary.iqm",
              "plasma_gun_reload.iqm" },
            { "assets/re/weapons/zapper", "zapper.iqm", "skin.png",
              NULL, NULL, "reload.iqm" },
            { "assets/re/weapons/minigun", "minigun.iqm", "d.png",
              "idle.iqm", NULL, NULL },
            { "assets/re/weapons", "claw.iqm", "claw_Albedo.png",
              NULL, NULL, NULL },
        };
        const int order[FPS_W_COUNT] = {
            0, 1, 2, 3, 4, 5, 6   /* pistola, rifle, smg, sniper,
                                     escopeta, lmg, cuchillo */
        };
        for (int w = 0; w < FPS_W_COUNT; w++) {
            const int k = order[w];
            char path[256];
            snprintf(path, sizeof path, "%s/%s",
                     weapons[k].dir, weapons[k].mesh);
            const char *anims[3];
            int nanims = 0;
            g_weapon_anim[w][0] = g_weapon_anim[w][1] = g_weapon_anim[w][2] = -1;
            if (weapons[k].a_idle) {
                anims[nanims] = weapons[k].a_idle;
                g_weapon_anim[w][0] = nanims++;
            }
            if (weapons[k].a_fire) {
                anims[nanims] = weapons[k].a_fire;
                g_weapon_anim[w][1] = nanims++;
            }
            if (weapons[k].a_reload) {
                anims[nanims] = weapons[k].a_reload;
                g_weapon_anim[w][2] = nanims++;
            }
            char tex[256];
            snprintf(tex, sizeof tex, "%s/%s", weapons[k].dir, weapons[k].tex);
            fps_iqm_load(&g_weapons_iqm[w], path, tex, anims, nanims, 0.0f);
            g_weapon_mult[w] = 1.0f;
            if (g_weapons_iqm[w].ok) {
                BoundingBox wb =
                    GetModelBoundingBox(g_weapons_iqm[w].model);
                float wx = wb.max.x - wb.min.x, wz = wb.max.z - wb.min.z;
                float long_name_w = wx > wz ? wx : wz;
                if (long_name_w > 0.01f) g_weapon_mult[w] = 0.75f / long_name_w;
            }
        }
        fps_iqm_load(&g_grenade_iqm,
                       "assets/re/weapons/grenade/grenade.iqm",
                       "assets/re/weapons/grenade/diffuse.png", NULL, 0, 0.0f);
    }
}

static bool g_recursos_ready = false;

static void fps_update(GMotor *m, double dt, void *ud) {
    (void)m; (void)ud;
    Game *j = &g_j;
    /* frame 2: la ventana y el menú ya están en pantalla -> carga pesada */
    if (!g_recursos_ready) {
        static int frame_startup = 0;
        if (++frame_startup >= 2) {
            g_recursos_ready = true;
            recursos_diferidos();
        }
    }
    /* menú principal: navegación con flechas/W-S, Enter o clic */
    if (g_in_menu && !g_shot_mode) {
        memset(&j->input, 0, sizeof j->input);
        bool up_pressed = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
        bool down_pressed = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
        bool eleg = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)
                    || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (g_menu_options) {
            bool left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
            bool right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
            if (up_pressed) g_opc_item = (g_opc_item + 2) % 3;
            if (down_pressed) g_opc_item = (g_opc_item + 1) % 3;
            if (left && right) { /* ambas: nada */ }
            else if (left || right) {
                float step = right ? 1.0f : -1.0f;
                if (g_opc_item == 0) g_sens += step * 0.1f;
                else if (g_opc_item == 1) g_vol += step * 0.1f;
                else g_fov += step * 5.0f;
                if (g_sens < 0.2f) g_sens = 0.2f;
                if (g_sens > 3.0f) g_sens = 3.0f;
                if (g_vol < 0.0f) g_vol = 0.0f;
                if (g_vol > 1.0f) g_vol = 1.0f;
                if (g_fov < 60.0f) g_fov = 60.0f;
                if (g_fov > 110.0f) g_fov = 110.0f;
                if (g_opc_item == 1) SetMasterVolume(g_vol);
            }
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
                g_menu_options = false;
            } else if (eleg) {
                g_menu_options = false;
            }
        } else {
            bool left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
            bool right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
            if (up_pressed) g_menu_item = (g_menu_item + MENU_N_ITEMS - 1) % MENU_N_ITEMS;
            if (down_pressed) g_menu_item = (g_menu_item + 1) % MENU_N_ITEMS;
            if (g_menu_item == 1 && (left || right)) g_mode = 1 - g_mode;
            if (eleg) {
                if (g_menu_item == 0) {
                    g_in_menu = false;
                    g_round_n = 1;
                    round_reset();
                    DisableCursor();
                } else if (g_menu_item == 1) {
                    g_mode = 1 - g_mode;
                } else if (g_menu_item == 2) {
                    g_menu_options = true;
                } else {
                    g_exit = true;
                }
            }
        }
        return;
    }
    /* Escape en partida: volver al menú principal */
    if (IsKeyPressed(KEY_ESCAPE)) {
        g_in_menu = true;
        g_menu_item = 0;
        EnableCursor();
        memset(&j->input, 0, sizeof j->input);
        return;
    }
    /* B-F51: pausa con P — congela la simulación */
    if (IsKeyPressed(KEY_P)) j->pause = !j->pause;
    if (j->pause) {
        memset(&j->input, 0, sizeof j->input);
        return;
    }
    /* B-F97: M alterna el silencio */
    if (IsKeyPressed(KEY_M)) g_mute = !g_mute;
    j->input.move_x = (GI_Down("derecha") ? 1.0f : 0.0f) -
                      (GI_Down("izquierda") ? 1.0f : 0.0f);
    j->input.move_z = (GI_Down("adelante") ? 1.0f : 0.0f) -
                      (GI_Down("atras") ? 1.0f : 0.0f);
    j->input.jump   = GI_Down("saltar");
    j->input.sprint = GI_Down("correr");
    j->input.crouch = GI_Down("agachar");
    /* ratón: delta crudo del frame (fuente "raton" pendiente en ginput);
     * opciones: sensibilidad configurable */
    j->input.mdx = GetMouseDelta().x * g_sens;
    j->input.mdy = GetMouseDelta().y * g_sens;
    /* B-F2: combate */
    j->input.change_weapon = false;
    if (g_shot_mode) {
        /* script determinista de captura: rifle, granada y fuego a la galería;
         * FPS_ARMA=esc|lmg cambia el arma del fotograma 5 (B-F7) */
        int weapon = FPS_W_RIFLE;
        const char *ae = getenv("FPS_ARMA");
        if (ae && ae[0] == 'e') weapon = FPS_W_SHOTGUN;
        if (ae && ae[0] == 'l') weapon = FPS_W_LMG;
        if (ae && ae[0] == 's') weapon = FPS_W_SNIPER;
        if (ae && ae[0] == 'c') weapon = FPS_W_KNIFE;
        if (g_frame == 5) { j->input.change_weapon = true; j->input.want_weapon = weapon; }
        if (getenv("FPS_MOVE")) j->input.move_z = 1.0f;
        if (getenv("FPS_CORRE")) j->input.sprint = true;
        if (getenv("FPS_SALTA")) j->input.jump = true;
        j->input.fire = (g_frame > 30);
        g_frame++;
    } else {
        j->input.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }
    j->input.ads = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || getenv("FPS_ADS") != NULL;
    /* B-F91: apuntar cancela el sprint (no se corre con la mira puesta) */
    if (j->input.ads) j->input.sprint = false;
    /* B-F58: caminar sigiloso con ALT (mitad de velocidad, sin pisadas) */
    j->sigilo = IsKeyDown(KEY_LEFT_ALT);
    if (j->sigilo) {
        j->input.move_x *= 0.5f;
        j->input.move_z *= 0.5f;
    }
    if (j->combat.actual == FPS_W_SNIPER && j->combat.ads_progress > 0.5f) {
        j->input.mdx = (int)(j->input.mdx * 0.25f);
        j->input.mdy = (int)(j->input.mdy * 0.25f);
    }
    j->input.reload = IsKeyPressed(KEY_R);
    j->input.grenade = g_shot_mode ? (g_frame == 6) : IsKeyPressed(KEY_G);
    if (IsKeyPressed(KEY_ONE))   { j->input.change_weapon = true; j->input.want_weapon = FPS_W_PISTOL; }
    if (IsKeyPressed(KEY_TWO))   { j->input.change_weapon = true; j->input.want_weapon = FPS_W_RIFLE; }
    if (IsKeyPressed(KEY_THREE)) { j->input.change_weapon = true; j->input.want_weapon = FPS_W_SMG; }
    if (IsKeyPressed(KEY_FOUR))  { j->input.change_weapon = true; j->input.want_weapon = FPS_W_SNIPER; }
    if (IsKeyPressed(KEY_FIVE))  { j->input.change_weapon = true; j->input.want_weapon = FPS_W_KNIFE; }
    if (IsKeyPressed(KEY_SIX))   { j->input.change_weapon = true; j->input.want_weapon = FPS_W_SHOTGUN; }
    if (IsKeyPressed(KEY_SEVEN)) { j->input.change_weapon = true; j->input.want_weapon = FPS_W_LMG; }
    int lean_in = IsKeyDown(KEY_Q) ? -1 : (IsKeyDown(KEY_E) ? 1 : 0);
    if (g_shot_mode) {
        const char *le = getenv("FPS_LEAN");
        if (le) lean_in = le[0] == 'i' ? -1 : 1;
    }
    j->input.lean = lean_in;

    /* B-F34: fire en seco suena como click */
    {
        static bool prev_fire = false;
        const FpsWeapon *w = &j->combat.weapons[j->combat.actual];
        if (j->input.fire && !prev_fire && w->ammo == 0
            && !fps_weapon_def(j->combat.actual)->melee
            && w->reloading <= 0.0f) {
            snd_vol(g_snd_change, 0.5f);
            snd_pitch(g_snd_change, 1.4f);
            snd_play(g_snd_change);
            snd_vol(g_snd_change, 1.0f);
            snd_pitch(g_snd_change, 1.0f);
        }
        prev_fire = j->input.fire;
    }
    /* B-F33: con el cargador vacio y fire, recarga sola (estilo CS) */
    {
        const FpsWeapon *w = &j->combat.weapons[j->combat.actual];
        if (!fps_weapon_def(j->combat.actual)->melee
            && w->ammo == 0 && w->reserve > 0 && w->reloading <= 0.0f
            && j->input.fire)
            j->input.reload = true;
    }
    /* B-F79: arma seca del todo cambia sola a la pistola (estilo CS) */
    {
        const FpsWeapon *w = &j->combat.weapons[j->combat.actual];
        if (!fps_weapon_def(j->combat.actual)->melee
            && j->combat.actual != FPS_W_PISTOL
            && w->ammo == 0 && w->reserve == 0
            && w->reloading <= 0.0f) {
            j->input.change_weapon = true;
            j->input.want_weapon = FPS_W_PISTOL;
        }
    }
    /* B-F42: el peso del arma modula la velocidad (estilo CS) */
    {
        float mult = 1.0f;
        if (fps_weapon_def(j->combat.actual)->melee) mult = 1.1f;
        else if (j->combat.actual == FPS_W_LMG) mult = 0.85f;
        else if (j->combat.actual == FPS_W_SNIPER) mult = 0.92f;
        /* B-F43: apuntar frena (hasta 40% más lento en ADS pleno) */
        mult *= 1.0f - 0.4f * j->combat.ads_progress;
        j->input.move_x *= mult;
        j->input.move_z *= mult;
        j->input.vel_mult = mult;
    }
    fps_player_update(&j->player, &j->map, &j->input, &j->stats, (float)dt);
    /* terreno (ronda 4): anclar al jugador a la altura de la colina */
    if (g_ter_mesh >= 0) {
        float ht = ter_altura(j->player.x, j->player.z);
        if (j->player.y < ht) {
            j->player.y = ht;
            if (j->player.vy < 0.0f) j->player.vy = 0.0f;
            j->player.grounded = true;
        }
    }
    FpsHitEvent ev = fps_combat_update(&j->combat, &j->player, &j->map,
                                       &j->target_set, &j->stats, &j->input, (float)dt);
    if (j->input.grenade) {
        /* B-F52: la granada lanzada lleva un whoosh de aire */
        if (fps_grenade_launch(&j->granaderas, &j->player))
            snd_play(g_snd_launch);
    }
    fps_grenades_update(&j->granaderas, &j->map, &j->target_set, &j->stats,
                        &j->player, (float)dt);
    /* B-F93: la granada en vuelo deja una estela de smoke */
    if (g_frame % 8 == 0) {
        for (int gi = 0; gi < FPS_MAX_GRENADES; gi++) {
            const FpsGrenade *gtr = &j->granaderas.g[gi];
            if (gtr->active)
                efecto_push_ttl(j, (Vector3){ gtr->x, gtr->y, gtr->z },
                                false, 1.4f, true);
        }
    }
    /* B-F29: cada rebote fuerte de granada suena */
    if (j->granaderas.pending_bounces > 0) {
        snd_play(g_snd_bounce);
        j->granaderas.pending_bounces = 0;
    }
    fps_bots_update(&j->target_set, &j->map, &j->player, &j->stats, (float)dt);
    /* terreno (ronda 4): los bots pisan la altura del terreno */
    if (g_ter_mesh >= 0) {
        for (int i = j->target_set.n_static_entities; i < j->target_set.count; i++) {
            FpsTarget *tb = &j->target_set.targets[i];
            if (tb->alive) tb->y = ter_altura(tb->x, tb->z);
        }
    }
    /* B-F44: pisadas de bots, más fuertes cuanto más cerca */
    for (int b = j->target_set.n_static_entities; b < j->target_set.count && b < j->target_set.n_static_entities + 4; b++) {
        const FpsTarget *t = &j->target_set.targets[b];
        int k = b - j->target_set.n_static_entities;
        if (!t->alive) { j->bot_step_t[k] = 0.3f; continue; }
        float dx = t->x - j->bot_prev_x[k];
        float dz = t->z - j->bot_prev_z[k];
        j->bot_prev_x[k] = t->x;
        j->bot_prev_z[k] = t->z;
        if (dx * dx + dz * dz < 0.0004f) continue;
        j->bot_step_t[k] -= (float)dt;
        if (j->bot_step_t[k] <= 0.0f) {
            float px = t->x - j->player.x, pz = t->z - j->player.z;
            float dist = sqrtf(px * px + pz * pz);
            float vol = dist < 16.0f ? 0.7f * (1.0f - dist / 16.0f) : 0.0f;
            if (vol > 0.02f) {
                snd_vol(g_snd_step, vol * 0.8f);
                snd_pitch(g_snd_step, 0.8f);
                snd_play(g_snd_step);
                snd_vol(g_snd_step, 1.0f);
                snd_pitch(g_snd_step, 1.0f);
            }
            j->bot_step_t[k] = 0.42f;
        }
    }
    /* B-F27: disparo de bot suena mas grave y lejano que el del jugador */
    {
        int dispara = fps_bots_last_shot();
        if (dispara >= 0) {
            /* B-F46: el disparo del bot se atenúa con la distancia */
            float bx = j->target_set.targets[dispara].x - j->player.x;
            float bz = j->target_set.targets[dispara].z - j->player.z;
            float dist = sqrtf(bx * bx + bz * bz);
            float vol = dist < 40.0f ? 0.55f * (1.0f - dist / 40.0f) + 0.05f : 0.0f;
            if (vol > 0.02f) {
                snd_vol(g_snd_shot, vol);
                snd_pitch(g_snd_shot, 0.7f);
                snd_play(g_snd_shot);
                snd_vol(g_snd_shot, 1.0f);
                snd_pitch(g_snd_shot, 1.0f);
            }
            /* B-F74: ping de radar hacia el tirador (muera lejos o cerca) */
            {
                float py2 = j->player.yaw;
                float fx2 = -sinf(py2), fz2 = -cosf(py2);
                float rx2 = cosf(py2), rz2 = -sinf(py2);
                j->ping_mx = (bx * rx2 + bz * rz2) / (dist > 0.1f ? dist : 1.0f);
                j->ping_my = -(bx * fx2 + bz * fz2) / (dist > 0.1f ? dist : 1.0f);
                j->ping_ttl = 0.6f;
            }
            /* B-F102: trazadora del bot — del tirador al jugador */
            {
                const FpsTarget *tb = &j->target_set.targets[dispara];
                trace_effect(j, (Vector3){ tb->x, tb->y, tb->z },
                                (Vector3){ j->player.x,
                                           j->player.y + j->player.eye,
                                           j->player.z });
            }
        }
    }
    if (j->granaderas.exploded) {
        efecto_push(j, (Vector3){ j->granaderas.boom[0], j->granaderas.boom[1],
                                  j->granaderas.boom[2] }, false);
        snd_play(g_snd_explosion);
        /* ronda 3: la explosión se OYE — bots cercanos se alertan */
        fps_bots_ruido(&j->target_set, j->granaderas.boom[0],
                       j->granaderas.boom[2], 18.0f);
        /* B-F105: onda expansiva — wireframe que crece y se apaga */
        {
            int idx = j->n_efectos < MAX_EFECTOS ? j->n_efectos
                                                 : (j->n_efectos % MAX_EFECTOS);
            Efecto e = { (Vector3){ j->granaderas.boom[0],
                                    j->granaderas.boom[1],
                                    j->granaderas.boom[2] },
                         0.35f, false, (Vector3){ 0, 0, 0 }, false, false,
                         false, false, false, (Vector3){ 0, 0, 0 },
                         false, false, true, 0 };
            j->efectos[idx] = e;
            j->n_efectos++;
        }
        /* B-F80: la explosión quema el suelo bajo el punto */
        if (j->granaderas.boom[1] < 1.0f)
            efecto_quemadura(j, (Vector3){ j->granaderas.boom[0], 0.03f,
                                           j->granaderas.boom[2] });
        /* B-F40: nube de smoke en el punto de la explosión */
        for (int s = 0; s < 6; s++) {
            float ox = (float)((s * 37) % 11 - 5) * 0.12f;
            float oz = (float)((s * 53) % 11 - 5) * 0.12f;
            efecto_push_ttl(j, (Vector3){ j->granaderas.boom[0] + ox,
                                          j->granaderas.boom[1] + 0.2f,
                                          j->granaderas.boom[2] + oz },
                            false, 1.4f, true);
        }
        /* B-F37: explosión cerca destella la pantalla */
        {
            float dx = j->granaderas.boom[0] - j->player.x;
            float dy = j->granaderas.boom[1] - (j->player.y + 1.6f);
            float dz = j->granaderas.boom[2] - j->player.z;
            if (dx * dx + dy * dy + dz * dz < 225.0f) {
                j->flash_ttl = 0.25f;
            }
        }
        /* B-F69: la granada propia cerca deja su marca en el feed */
        {
            float dx = j->granaderas.boom[0] - j->player.x;
            float dy = j->granaderas.boom[1] - (j->player.y + 1.6f);
            float dz = j->granaderas.boom[2] - j->player.z;
            if (dx * dx + dy * dy + dz * dz < 25.0f) {
                snprintf(j->feed[j->feed_head], sizeof j->feed[0],
                         "× TE HAS VOLADO");
                j->feed_ttl[j->feed_head] = 2.5f;
                j->feed_head = (j->feed_head + 1) % 4;
            }
        }
        /* B-F21: la explosión alerta a los bots en el doble de radio de daño */
        for (int i = j->target_set.n_static_entities; i < j->target_set.count; i++) {
            const FpsTarget *t = &j->target_set.targets[i];
            float dx = t->x - j->granaderas.boom[0];
            float dz = t->z - j->granaderas.boom[2];
            if (t->alive && dx * dx + dz * dz < 100.0f)
                fps_bots_alert(&j->target_set, i);
        }
    }
    /* B-F38: eyectar casquillo al disparar (no melee) */
    if (ev.impact && !fps_weapon_def(j->combat.actual)->melee) {
        float fx2 = -sinf(j->player.yaw), fz2 = -cosf(j->player.yaw);
        float rx2 = cosf(j->player.yaw), rz2 = -sinf(j->player.yaw);
        efecto_push(j, (Vector3){ j->player.x + fx2 * 0.4f + rx2 * 0.15f,
                                  j->player.y + j->player.eye - 0.1f,
                                  j->player.z + fz2 * 0.4f + rz2 * 0.15f },
                    false);
        Efecto *e = &j->efectos[(j->n_efectos - 1) % MAX_EFECTOS];
        e->vel = (Vector3){ rx2 * 1.8f, 2.2f, rz2 * 1.8f };
        e->ttl = 1.2f;   /* B-F67: vive hasta caer y rebotar */
        e->cw = j->combat.actual;  /* B-F112: tinte por arma */
        /* B-F100: trazadora del cañón al punto de impacto */
        if (ev.point[0] != 0.0f || ev.point[1] != 0.0f ||
            ev.point[2] != 0.0f)
            trace_effect(j, e->pos, (Vector3){ ev.point[0], ev.point[1],
                                               ev.point[2] });
        /* feedback admin r3: la escopeta VUELA un abanico — trazadora por
         * perdigón (patrón fijo en espiral áurea, sin RNG de la demo) */
        if (j->combat.actual == FPS_W_SHOTGUN) {
            float cp = cosf(j->player.pitch), sp = sinf(j->player.pitch);
            for (int k = 0; k < 8; k++) {
                float ang = (float)k * 2.39996f;   /* espiral áurea */
                float rr = 0.038f * sqrtf((float)(k + 1) / 8.0f);
                float ox = cosf(ang) * rr, oy = sinf(ang) * rr;
                /* dir = forward rotado (ox en el eje right, oy en up) */
                float dfx = (-sinf(j->player.yaw) * cp
                             + cosf(j->player.yaw) * ox
                             - sinf(j->player.yaw) * sp * oy);
                float dfy = (sp + cp * oy);
                float dfz = (-cosf(j->player.yaw) * cp
                             - sinf(j->player.yaw) * ox
                             - cosf(j->player.yaw) * sp * oy);
                float dl = sqrtf(dfx * dfx + dfy * dfy + dfz * dfz);
                dfx /= dl; dfy /= dl; dfz /= dl;
                float org[3] = { j->player.x, j->player.y + 1.55f,
                                 j->player.z };
                float d[3] = { dfx, dfy, dfz };
                FpsRayHit hit = fps_stub_raycast(&j->map, org, d, 40.0f);
                float tfin = hit.impact ? hit.t : 40.0f;
                trace_effect(j, e->pos,
                             (Vector3){ org[0] + dfx * tfin,
                                        org[1] + dfy * tfin,
                                        org[2] + dfz * tfin });
            }
        }
    }
    /* B-F119: soplo de smoke en la boca en cada disparo (no melee) */
    if (ev.impact && !fps_weapon_def(j->combat.actual)->melee) {
        float fx3 = -sinf(j->player.yaw), fz3 = -cosf(j->player.yaw);
        efecto_push_ttl(j, (Vector3){ j->player.x + fx3 * 0.5f,
                                      j->player.y + 1.55f,
                                      j->player.z + fz3 * 0.5f },
                        false, 0.6f, true);
    }
    /* B-F90: contador de precision de la ronda (sin cuchillo) */
    if (ev.impact && !fps_weapon_def(j->combat.actual)->melee) {
        j->shots++;
        if (ev.target_hit) j->impactos++;
        /* ronda 3: tu disparo se OYE — bots en 20 m se alertan */
        fps_bots_ruido(&j->target_set, j->player.x, j->player.z, 20.0f);
    }
    if (ev.impact) {
        /* B-F35: el cuchillo suena distinto que las armas de fuego */
        if (fps_weapon_def(j->combat.actual)->melee) {
            snd_vol(g_snd_melee, 0.9f);
            snd_play(g_snd_melee);
            snd_vol(g_snd_melee, 1.0f);
        } else {
            snd_play(g_snd_shot);
        }
        j->vm_kick = 1.0f; j->cam_kick = 1.0f;
    }
    if (j->vm_kick > 0.0f) {
        j->vm_kick -= (float)dt * 8.0f;
        if (j->vm_kick < 0.0f) j->vm_kick = 0.0f;
    }
    if (j->cam_kick > 0.0f) {
        j->cam_kick -= (float)dt * 10.0f;
        if (j->cam_kick < 0.0f) j->cam_kick = 0.0f;
    }
    {
        static float prev_rec = 0.0f;
        float rec = j->combat.weapons[j->combat.actual].reloading;
        if (rec > 0.0f && prev_rec <= 0.0f) snd_play(g_snd_reload);
        /* B-F48: la recarga terminada cierra con un clac seco */
        if (rec <= 0.0f && prev_rec > 0.0f) {
            snd_vol(g_snd_change, 0.7f);
            snd_pitch(g_snd_change, 0.9f);
            snd_play(g_snd_change);
            snd_vol(g_snd_change, 1.0f);
            snd_pitch(g_snd_change, 1.0f);
        }
        prev_rec = rec;
    }
    /* B-F83: cambiar de arma con la recarga a medias suena como blip de cancelacion */
    {
        static int prev_actual = -1;
        int actual = (int)j->combat.actual;
        if (prev_actual >= 0 && actual != prev_actual
            && j->combat.weapons[prev_actual].reloading > 0.0f)
            snd_play(g_snd_cancel);
        prev_actual = actual;
    }
    if (j->flash_ttl > 0.0f) {
        j->flash_ttl -= (float)dt;
        if (j->flash_ttl < 0.0f) j->flash_ttl = 0.0f;
    }
    /* B-F32: salto y aterrizaje suenan */
    {
        static bool prev_grounded = true;
        if (j->player.grounded && !prev_grounded) {
            snd_vol(g_snd_jump, 0.8f);
            snd_pitch(g_snd_jump, 0.9f);
            snd_play(g_snd_jump);
            /* B-F116: polvo al aterrizar (más duradero que el del paso) */
            {
                int idx = j->n_efectos < MAX_EFECTOS
                              ? j->n_efectos
                              : (j->n_efectos % MAX_EFECTOS);
                Efecto e = { (Vector3){ j->player.x, j->player.y + 0.08f,
                                        j->player.z },
                             0.9f, false, (Vector3){ 0, 0, 0 }, false,
                             false, false, false, false,
                             (Vector3){ 0, 0, 0 }, false, true, false, 0 };
                j->efectos[idx] = e;
                j->n_efectos++;
            }
        } else if (!j->player.grounded && prev_grounded && j->input.jump) {
            snd_vol(g_snd_jump, 0.35f);
            snd_pitch(g_snd_jump, 1.5f);
            snd_play(g_snd_jump);
        }
        snd_vol(g_snd_jump, 1.0f);
        snd_pitch(g_snd_jump, 1.0f);
        prev_grounded = j->player.grounded;
    }
    /* B-F28: la vida que cae enciende la viñeta de daño */
    {
        static int prev_health = -1;
        if (prev_health >= 0 && j->stats.health < prev_health) {
            j->damage_ttl = 0.5f;
            j->blood_ttl = 1.2f;   /* B-F92: salpicadura de sangre */
            /* B-F65: el golpe recibido empuja la cámara */
            if (j->cam_kick < 0.6f) j->cam_kick = 0.6f;
            snd_play(g_snd_dolor);   /* B-F41 */
        }
        prev_health = j->stats.health;
    }
    if (j->damage_ttl > 0.0f) {
        j->damage_ttl -= (float)dt;
        if (j->damage_ttl < 0.0f) j->damage_ttl = 0.0f;
    }
    if (j->blood_ttl > 0.0f) {
        j->blood_ttl -= (float)dt;
        if (j->blood_ttl < 0.0f) j->blood_ttl = 0.0f;
    }
    /* B-F72: jingle al cerrar la ronda (victoria o derrota) */
    if ((j->round_ok || j->round_lost) && !j->jingle_hecho) {
        snd_play(j->round_ok ? g_snd_win : g_snd_lose);
        j->jingle_hecho = true;
    }

    /* B-F61: smoke del canon al soltar tras una rafaga (>=3) */
    if (j->input.fire) {
        j->rafaga++;
    } else {
        if (j->fire_prev && j->rafaga >= 3) {
            float fx2 = -sinf(j->player.yaw), fz2 = -cosf(j->player.yaw);
            efecto_push_ttl(j, (Vector3){ j->player.x + fx2 * 0.6f,
                                          j->player.y + 1.55f,
                                          j->player.z + fz2 * 0.6f },
                            false, 1.4f, true);
        }
        j->rafaga = 0;
    }
    /* B-F117: tajo del cuchillo en el flanco de disparo */
    if (j->input.fire && !j->fire_prev
        && fps_weapon_def(j->combat.actual)->melee)
        j->tajo_ttl = 0.18f;
    j->fire_prev = j->input.fire;

    /* B-F60: latido grave cuando la vida baja de 25 */
    if (j->stats.alive && j->stats.health < 25) {
        j->latido_t -= (float)dt;
        if (j->latido_t <= 0.0f) {
            snd_vol(g_snd_latido, 0.7f);
            snd_play(g_snd_latido);
            j->latido_t = 0.9f;
        }
    } else
        j->latido_t = 0.0f;

    /* B-F25: clac al cambiar de arma */
    {
        static int prev_weapon = -1;
        int actual = (int)j->combat.actual;
        if (prev_weapon >= 0 && actual != prev_weapon) snd_play(g_snd_change);
        prev_weapon = actual;
    }
    /* B-F12: feedback de impacto y de dano recibido */
    if (ev.target_hit) {
        j->hitmark = 0.15f;
        j->hitkill = ev.target_id >= 0 && !j->target_set.targets[ev.target_id].alive;
        /* B-F96: racha de bajas en menos de 1 s */
        if (j->hitkill) {
            j->racha = (j->round_t - j->ult_baja_t < 1.0f) ? j->racha + 1 : 1;
            if (j->racha > j->max_racha)
                j->max_racha = j->racha;
            j->bajas_round++;
            j->ult_baja_t = j->round_t;
        }
        /* B-F59: el blanco caído deja charco en el suelo */
        if (j->hitkill && ev.target_id >= 0) {
            efecto_blood(j, (Vector3){ j->target_set.targets[ev.target_id].x,
                                        0.04f,
                                        j->target_set.targets[ev.target_id].z });
            /* B-F77: el blanco cae con un golpe sordo */
            snd_pitch(g_snd_jump, 0.55f);
            snd_vol(g_snd_jump, 0.8f);
            snd_play(g_snd_jump);
            snd_pitch(g_snd_jump, 1.0f);
            snd_vol(g_snd_jump, 1.0f);
        }
        fps_bots_alert(&j->target_set, ev.target_id);
        snd_vol(g_snd_hit, j->hitkill ? 1.0f : 0.6f);
        snd_play(g_snd_hit);
    }
    {
        static int prev_health_bots = -1;
        if (prev_health_bots >= 0 && j->stats.health < prev_health_bots) {
            /* fuente del dano: el bot vivo mas cercano */
            float best = 1e9f; int mi = -1;
            for (int i = j->target_set.n_static_entities; i < j->target_set.count; i++) {
                const FpsTarget *t = &j->target_set.targets[i];
                if (!t->alive) continue;
                float dx = t->x - j->player.x, dz = t->z - j->player.z;
                float d2 = dx * dx + dz * dz;
                if (d2 < best) { best = d2; mi = i; }
            }
            if (mi >= 0) {
                float dx = j->target_set.targets[mi].x - j->player.x;
                float dz = j->target_set.targets[mi].z - j->player.z;
                float fx = -sinf(j->player.yaw), fz = -cosf(j->player.yaw);
                float dot = dx * fx + dz * fz;
                float cross = dx * fz - dz * fx;
                j->dmg_dir = atan2f(cross, dot);
                j->dmg_ttl = 1.0f;
            }
        }
        prev_health_bots = j->stats.health;
    }
    /* kill feed (B-F15): baja = transicion vivo -> muerto de cualquier target */
    for (int i = 0; i < j->target_set.count; i++) {
        if (j->alive_prev[i] && !j->target_set.targets[i].alive) {
            /* B-F89: el feed nombra el arma del derribo
             * (B-F106: si hubo explosión en este paso, la baja es de la
             * granada, no del arma en mano) */
            const char *weapon = j->granaderas.exploded
                                   ? "GRANADA"
                                   : fps_weapon_def(j->combat.actual)->name;
            if (i < j->target_set.n_static_entities)
                snprintf(j->feed[j->feed_head], sizeof j->feed[0],
                         "BLANCO %d DERRIBADO (%s)", i + 1, weapon);
            else
                snprintf(j->feed[j->feed_head], sizeof j->feed[0],
                         "BOT-%d ELIMINADO (%s)", i - j->target_set.n_static_entities + 1,
                         weapon);
            j->feed_ttl[j->feed_head] = 2.5f;
            j->feed_head = (j->feed_head + 1) % 4;
        }
        j->alive_prev[i] = j->target_set.targets[i].alive;
        /* B-F108: cronómetro de la baja para el hundimiento */
        if (j->target_set.targets[i].alive) j->dead_t[i] = 0.0f;
        else j->dead_t[i] += (float)dt;
    }
    for (int i = 0; i < 4; i++)
        if (j->feed_ttl[i] > 0.0f) j->feed_ttl[i] -= (float)dt;
    if (j->hitmark > 0.0f) j->hitmark -= (float)dt;
    if (j->tajo_ttl > 0.0f) j->tajo_ttl -= (float)dt;
    if (j->dmg_ttl > 0.0f) j->dmg_ttl -= (float)dt;
    if (ev.impact && (ev.point[0] != 0.0f || ev.point[1] != 0.0f ||
                     ev.point[2] != 0.0f)) {
        efecto_push(j, (Vector3){ ev.point[0], ev.point[1], ev.point[2] },
                    ev.target_hit);
        j->last_hit = ev;
        j->flash = 0.05f;
        /* B-F55: la bala en pared deja agujero */
        if (!ev.target_hit) {
            efecto_marca(j, (Vector3){ ev.point[0], ev.point[1],
                                       ev.point[2] });
            /* B-F103: chispas que saltan del impacto */
            efecto_chispa(j, (Vector3){ ev.point[0], ev.point[1],
                                        ev.point[2] });
            /* B-F104: nube de polvo que crece y se apaga */
            {
                int idx = j->n_efectos < MAX_EFECTOS
                              ? j->n_efectos
                              : (j->n_efectos % MAX_EFECTOS);
                Efecto e = { (Vector3){ ev.point[0], ev.point[1] + 0.1f,
                                        ev.point[2] },
                             0.7f, false, (Vector3){ 0, 0, 0 }, false,
                             false, false, false, false,
                             (Vector3){ 0, 0, 0 }, false, true, false, 0 };
                j->efectos[idx] = e;
                j->n_efectos++;
            }
        }
    }
    /* pisadas (B-F18): cada cruce de fase PI del head-bob es un paso */
    {
        float phase = j->player.bob_phase;
        if (j->bob_prev != 0.0f && phase > j->bob_prev
            && (int)(phase / 3.14159265f) > (int)(j->bob_prev / 3.14159265f)
            && j->player.bob_amp > 0.2f && !j->sigilo) {
            snd_vol(g_snd_step, j->player.crouching ? 0.25f
                                 : (j->player.sprinting ? 0.9f : 0.5f));
            snd_play(g_snd_step);
            /* B-F115: polvo en cada paso al esprintar */
            if (j->player.sprinting && j->player.grounded) {
                int idx = j->n_efectos < MAX_EFECTOS
                              ? j->n_efectos
                              : (j->n_efectos % MAX_EFECTOS);
                Efecto e = { (Vector3){ j->player.x, j->player.y + 0.05f,
                                        j->player.z },
                             0.7f, false, (Vector3){ 0, 0, 0 }, false,
                             false, false, false, false,
                             (Vector3){ 0, 0, 0 }, false, true, false, 0 };
                j->efectos[idx] = e;
                j->n_efectos++;
            }
        }
        j->bob_prev = phase;
    }
    /* ronda (B-F22): cronometro y estado; DM A 10: primero a 10, todos
     * reaparecen (bots a los 4 s como la galería, jugador a los 3 s) */
    if (g_notice_t > 0.0f) g_notice_t -= (float)dt;
    if (g_mode == 1) {
        if (!j->round_ok && !j->round_lost) {
            if (j->stats.kills >= 10) {
                j->round_ok = true;
                notice("VICTORIA", 4.0f);
            } else if (g_dm_deaths >= 10) {
                j->round_lost = true;
                notice("DERROTA", 4.0f);
            }
        }
        if (!j->stats.alive && g_dm_respawn_j <= 0.0f) {
            g_dm_deaths++;
            g_dm_respawn_j = 3.0f;
        }
        if (!j->stats.alive && g_dm_respawn_j > 0.0f) {
            g_dm_respawn_j -= (float)dt;
            if (g_dm_respawn_j <= 0.0f) {
                int kills = j->stats.kills;
                fps_stats_init(&j->stats);
                j->stats.kills = kills;
                j->stats.invulnerability_time = 2.5f;   /* proteccion de respawn */
                fps_player_init(&j->player, 8.0f, 14.0f);
                j->player.yaw = 0.3217f;
                fps_weapons_init(&j->combat);
                g_dm_respawn_j = 0.0f;
            }
        }
    } else if (!j->round_ok && !j->round_lost) {
        j->round_t += (float)dt;
        if (!j->stats.alive) {
            if (!j->round_lost) {
                j->rounds_perd++;
                notice("RONDA PERDIDA", 3.0f);
            }
            j->round_lost = true;
        }
        else if (j->target_set.count > 0) {
            bool alive = false;
            for (int i = 0; i < j->target_set.count && !alive; i++)
                alive = j->target_set.targets[i].alive;
            if (!alive) {
                if (!j->round_ok) {
                    j->rounds_ok++;
                    /* ronda 3 admin: superar cura (vida + armadura) */
                    j->stats.health = 100;
                    j->stats.armor = 50;
                    snprintf(g_notice_txt, sizeof g_notice_txt,
                             "RONDA %d SUPERADA", g_round_n);
                    g_notice_t = 3.0f;
                }
                j->round_ok = true;
            }
        }
    }
    /* B-F54: los blancos de la galeria se levantan a los 4 s (practica
     * infinita); la ronda cerrada (ronda_ok/perdida) ya no repone;
     * DM: los bots también reaparecen */
    {
        int tope = (g_mode == 1) ? j->target_set.count : j->target_set.n_static_entities;
        for (int i = 0; i < tope && i < FPS_MAX_TARGETS; i++) {
            if (j->round_ok || j->round_lost) break;
            if (j->target_set.targets[i].alive) {
                j->respawn_t[i] = 0.0f;
                continue;
            }
            j->respawn_t[i] += (float)dt;
            if (j->respawn_t[i] >= 4.0f) {
                j->target_set.targets[i] = j->respawn_def[i];
                j->respawn_t[i] = 0.0f;
                j->spawn_flash[i] = 0.4f;  /* B-F110: destello de reaparición */
            }
        }
    }
    for (int i = 0; i < FPS_MAX_TARGETS; i++)
        if (j->spawn_flash[i] > 0.0f) j->spawn_flash[i] -= (float)dt;
    for (int i = 0; i < MAX_EFECTOS; i++) {
        if (j->efectos[i].ttl > 0.0f) {
            j->efectos[i].ttl -= (float)dt;
            /* B-F38: los casquillos vuelan con gravedad */
            if (j->efectos[i].vel.x != 0.0f || j->efectos[i].vel.y != 0.0f
                || j->efectos[i].vel.z != 0.0f) {
                j->efectos[i].vel.y -= 9.8f * (float)dt;
                j->efectos[i].pos.x += j->efectos[i].vel.x * (float)dt;
                j->efectos[i].pos.y += j->efectos[i].vel.y * (float)dt;
                j->efectos[i].pos.z += j->efectos[i].vel.z * (float)dt;
                /* B-F67: el casquillo rebota en el suelo y se frena */
                if (j->efectos[i].pos.y < 0.02f && j->efectos[i].vel.y < 0.0f) {
                    j->efectos[i].pos.y = 0.02f;
                    j->efectos[i].vel.y *= -0.4f;
                    j->efectos[i].vel.x *= 0.7f;
                    j->efectos[i].vel.z *= 0.7f;
                    /* B-F68: el casquillo suena al botar
                     * (B-F103: la chispa rebota en silencio) */
                    if (!j->efectos[i].chispa) {
                        snd_vol(g_snd_clink, 0.5f);
                        snd_pitch(g_snd_clink,
                                      0.9f + 0.02f * (i * 37 % 10));
                        snd_play(g_snd_clink);
                        /* B-F120: destello al botar (2 micro chispas) */
                        for (int k = 0; k < 2; k++) {
                            int idx = j->n_efectos < MAX_EFECTOS
                                          ? j->n_efectos
                                          : (j->n_efectos % MAX_EFECTOS);
                            Efecto e = { j->efectos[i].pos, 0.35f, false,
                                         (Vector3){ (k == 0 ? 0.4f : -0.4f),
                                                    1.2f,
                                                    (k == 0 ? 0.3f : -0.3f) },
                                         false, false, false, false, false,
                                         (Vector3){ 0, 0, 0 }, true, false,
                                         false, 0 };
                            j->efectos[idx] = e;
                            j->n_efectos++;
                        }
                    }
                }
            }
        }
    }
    if (j->flash > 0.0f) j->flash -= (float)dt;
    if (j->ping_ttl > 0.0f) j->ping_ttl -= (float)dt;

    /* B-F56: ESPACIO reinicia la ronda terminada (estilo CS); ronda 3
     * admin: el contador avanza y los bots vuelven más fuertes */
    if ((j->round_ok || j->round_lost) && IsKeyPressed(KEY_SPACE)) {
        if (j->round_ok && g_mode == 0) g_round_n++;
        round_reset();
    }

    if (IsKeyPressed(KEY_ESCAPE)) GM_Quit(m, 0);
}

/* El backend RLSW rasteriza el texto con Y invertida (screen = wh - y_draw);
 * este helper recibe la Y de pantalla deseada y pre-flippea. */
static void hud_text(const char *t, int x, int y, int size, Color c) {
    DrawText(t, x, GetScreenHeight() - y - size, size, c);
}

/* Igual que hud_text: recibe Y de pantalla y pre-flippea el quad. */
static void hud_rect(int x, int y, int w, int h, Color c) {
    DrawRectangle(x, GetScreenHeight() - y - h, w, h, c);
}

/* B-F64: ¿el rayo central pasa por la caja de un blanco vivo? */
static bool look_over_target(const Game *j, float ex, float ey, float ez,
                              float yaw, float pitch) {
    float cp = cosf(pitch);
    float fx = -sinf(yaw) * cp, fy = sinf(pitch), fz = -cosf(yaw) * cp;
    for (int i = 0; i < j->target_set.count; i++) {
        const FpsTarget *t = &j->target_set.targets[i];
        if (!t->alive) continue;
        float ox = t->x - ex, oy = t->y - ey, oz = t->z - ez;
        float proj = ox * fx + oy * fy + oz * fz;
        if (proj < 0.0f || proj > 60.0f) continue;
        float qx = ox - fx * proj, qy = oy - fy * proj, qz = oz - fz * proj;
        float r2 = t->hx * t->hx + t->hy * t->hy + t->hz * t->hz;
        if (qx * qx + qy * qy + qz * qz <= r2) return true;
    }
    return false;
}

/* caja rotada yaw/pitch: 8 vertices horneados + 6 caras con DrawTriangle3D
 * (RLSW ignora matrices por-draw; el admin usa raylib real, ambos OK) */
static void draw_box_rot(Vector3 base, float lx, float ly, float lz,
                          float yaw, float pitch, Color c) {
    static const int faces[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 },
                                     { 0, 2, 6, 4 }, { 1, 5, 7, 3 },
                                     { 0, 4, 5, 1 }, { 2, 3, 7, 6 } };
    float hx = lx * 0.5f, hy = ly * 0.5f, hz = lz * 0.5f;
    Vector3 loc[8] = {
        { -hx, -hy, -hz }, { hx, -hy, -hz }, { -hx, hy, -hz }, { hx, hy, -hz },
        { -hx, -hy,  hz }, { hx, -hy,  hz }, { -hx, hy,  hz }, { hx, hy,  hz }
    };
    Matrix rot = MatrixMultiply(MatrixRotateY(yaw), MatrixRotateX(pitch));
    Vector3 w[8];
    for (int i = 0; i < 8; i++)
        w[i] = Vector3Add(Vector3Transform(loc[i], rot), base);
    for (int f = 0; f < 6; f++) {
        DrawTriangle3D(w[faces[f][0]], w[faces[f][1]], w[faces[f][2]], c);
        DrawTriangle3D(w[faces[f][0]], w[faces[f][2]], w[faces[f][3]], c);
    }
}

static void fps_render(GMotor *m, double alpha, void *ud) {
    (void)m; (void)ud;
    Game *j = &g_j;
    float ex, ey, ez, yaw, pitch;
    fps_player_render_pose(&j->player, (float)alpha, &ex, &ey, &ez, &yaw, &pitch);
    pitch += 0.018f * j->cam_kick;   /* B-F30: punch visual de camara */

    /* lean/bordeo (B-F8): ojos desplazados y roll de camara */
    float lean = fps_player_render_lean(&j->player, (float)alpha);
    float rx = cosf(yaw), rz = -sinf(yaw);
    ex += rx * FPS_LEAN_DIST * lean;
    ez += rz * FPS_LEAN_DIST * lean;

    /* head-bob (B-F9): balanceo vertical al caminar */
    ey += fps_player_render_bob(&j->player, (float)alpha);

    /* screen-shake (B-F9): determinista por fotograma, al recibir dano */
    static float shake = 0.0f;
    static int prev_health = -1;
    if (prev_health >= 0 && j->stats.health < prev_health) shake = 0.30f;
    prev_health = j->stats.health;
    if (shake > 0.0f) {
        float f = (float)g_frame;
        ex += sinf(f * 91.3f) * 0.02f * shake;
        ey += sinf(f * 77.7f) * 0.02f * shake;
        shake -= 1.0f / 60.0f;
        if (shake < 0.0f) shake = 0.0f;
    }

    Camera3D cam = { 0 };
    cam.position = (Vector3){ ex, ey, ez };
    cam.target   = (Vector3){
        ex - sinf(yaw) * cosf(pitch),
        ey + sinf(pitch),
        ez - cosf(yaw) * cosf(pitch)
    };
    cam.up = (Vector3){ rx * FPS_LEAN_TILT * lean, 1.0f, rz * FPS_LEAN_TILT * lean };
    float ads_p = j->combat.ads_progress;
    const FpsWeaponDef *wdef = fps_weapon_def(j->combat.actual);
    /* kick de FOV al correr (B-F9) */
    static float fov_kick = 0.0f;
    float kick_obj = (j->player.sprinting && j->player.grounded) ? 8.0f : 0.0f;
    fov_kick += (kick_obj - fov_kick) * 6.0f * (1.0f / 60.0f);
    cam.fovy = g_fov + fov_kick + (wdef->ads_fov - g_fov) * ads_p;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginDrawing();
    ClearBackground((Color){ 110, 130, 150, 255 }); /* cielo gris-azulado 1.6 */

    BeginMode3D(cam);
    /* terreno (ronda 4): malla procedural sombreada por altura; las
     * baldosas del suelo ya no se dibujan (siguen en el mapa para el
     * raycast de balas y para resolver el suelo del núcleo) */
    if (g_ter_mesh >= 0) {
        int nv = 0;
        const float *v = RLR3_MeshVerts(g_ter_mesh, &nv);
        const uint32_t *ix = 0;
        int ni = RLR3_MeshIndices(g_ter_mesh, &ix);
        if (v && ix && ni > 0) {
            for (int t = 0; t + 2 < ni; t += 3) {
                const float *a = v + ix[t] * 3;
                const float *b = v + ix[t + 1] * 3;
                const float *c = v + ix[t + 2] * 3;
                float havg = (a[1] + b[1] + c[1]) / 3.0f;
                Color ct = (havg > 1.2f) ? (Color){ 96, 116, 84, 255 }
                         : (havg > 0.35f) ? (Color){ 134, 128, 96, 255 }
                                          : (Color){ 157, 140, 110, 255 };
                DrawTriangle3D((Vector3){ a[0], a[1], a[2] },
                               (Vector3){ b[0], b[1], b[2] },
                               (Vector3){ c[0], c[1], c[2] }, ct);
            }
        }
    }
    for (int i = 0; i < j->map.count; i++) {
        const FpsBox *b = &j->map.boxes[i];
        if (b->hy == 0.5f && b->y == -0.5f) continue;   /* suelo = terreno */
        Color c = (Color){ 130, 125, 115, 255 };                /* bloques gris */
        if (b->hy == 0.5f && b->y == -0.5f)
            c = (Color){ 157, 140, 110, 255 };                  /* suelo arena */
        else if (b->hy == 1.0f && b->y == 1.0f)
            c = (Color){ 140, 100, 70, 255 };                   /* cajas madera */
        else if (b->hy == 1.0f && b->y == 3.0f)
            c = (Color){ 140, 100, 70, 255 };                   /* apilada */
        DrawCube((Vector3){ b->x, b->y, b->z },
                 b->hx * 2.0f, b->hy * 2.0f, b->hz * 2.0f, c);
        DrawCubeWires((Vector3){ b->x, b->y, b->z },
                      b->hx * 2.0f, b->hy * 2.0f, b->hz * 2.0f,
                      (Color){ 60, 55, 50, 255 });
    }
    /* granadas en vuelo (cube oliva, B-F6) */
    for (int i = 0; i < FPS_MAX_GRENADES; i++) {
        const FpsGrenade *g = &j->granaderas.g[i];
        if (!g->active) continue;
        /* B-F111: sombra de contacto bajo la granada en vuelo */
        if (g->y > 0.0f && g->y < 6.0f)
            DrawCube((Vector3){ g->x, 0.02f, g->z }, 0.5f, 0.02f, 0.5f,
                     (Color){ 26, 23, 20, 255 });
        if (g_grenade_iqm.ok)
            fps_iqm_draw(&g_grenade_iqm, -1, &g_grenade_clock,
                            1.0f / 60.0f,
                            (Vector3){ g->x, g->y, g->z },
                            (float)g_frame * 0.15f, 0.0f, 0.0f, 0.32f,
                            false);
        else
            DrawCube((Vector3){ g->x, g->y, g->z }, 0.18f, 0.18f, 0.18f,
                     (Color){ 60, 70, 40, 255 });
        /* B-F85: mecha parpadeante — el ritmo se acelera al agotarse */
        {
            float fr = g->fuse / FPS_GRENADE_FUSE;
            int pf = (int)((0.06f + 0.24f * fr) * 60.0f) + 1;
            if (g_frame % pf < pf / 2)
                DrawCube((Vector3){ g->x, g->y, g->z }, 0.19f, 0.19f, 0.19f,
                         (Color){ 255, 60, 40, 255 });
        }
    }
    /* blancos de la galería (rojo vivo, gris muerto) */
    for (int i = 0; i < j->target_set.count; i++) {
        const FpsTarget *t = &j->target_set.targets[i];
        Color c = t->alive ? (Color){ 190, 60, 50, 255 }
                          : (Color){ 90, 85, 80, 255 };
        /* B-F108: el muerto se hunde en el suelo (cuerpo que cae, CS) */
        float yh = t->alive ? 0.0f
                           : -(j->dead_t[i] < 0.5f ? j->dead_t[i] * 0.9f
                                                     : 0.45f);
        /* B-F110: el recién reaparecido destella en blanco 0.4 s */
        if (t->alive && j->spawn_flash[i] > 0.0f)
            c = (Color){ 250, 250, 250, 255 };
        if (i >= j->target_set.n_static_entities && j->spawn_flash[i] <= 0.0f) {
            /* actores IQM de Red Eclipse: cada bot usa uno de los 7 tipos
             * (soldier, bailarín, conserje, roller, sentría, dron, torreta)
             * con animación de esqueleto según su estado */
            FpsActor *act = &g_actores[i % 7];
            if (act->iqm.ok) {
                float dpl = sqrtf((j->player.x - t->x) * (j->player.x - t->x)
                                + (j->player.z - t->z) * (j->player.z - t->z));
                float yaw = atan2f(j->player.x - t->x,
                                   j->player.z - t->z);
                float dx = t->x - act->px, dz = t->z - act->pz;
                bool moviendo = dx * dx + dz * dz > 0.0004f;
                act->px = t->x; act->pz = t->z;
                /* tablas por tipo de actor: idle / correr / disparo / muerte
                 * (-1 = ese actor no tiene la animación: pose de bind) */
                static const int a_idle[7] = { 0,  0,  0,  0,  0, -1, -1 };
                static const int a_run[7]  = { 1,  1, -1,  1,  1, -1, -1 };
                static const int a_fire[7] = { 2, -1,  1, -1, -1, -1, -1 };
                static const int a_dead[7] = { 3, -1, -1,  2,  2, -1, -1 };
                int anim;
                if (!t->alive) anim = a_dead[i % 7];
                else if (moviendo) anim = a_run[i % 7];
                else if (a_fire[i % 7] >= 0 && dpl < 14.0f)
                    anim = a_fire[i % 7];
                else anim = a_idle[i % 7];
                Vector3 pb = { t->x, t->alive ? 0.0f : yh + 0.45f, t->z };
                fps_iqm_draw(&act->iqm, anim, &act->clock, 1.0f / 60.0f,
                                pb, yaw, 0.0f, 0.0f, 1.0f, true);
            } else {
            /* feedback admin r1: los bots se leen como SOLDADOS (cuerpo +
             * cabeza), no como bloques; la galería sigue siendo bloques */
            draw_box_rot((Vector3){ t->x, 0.65f + yh, t->z },
                          0.55f, 1.3f, 0.35f, 0.0f, 0.0f,
                          (Color){ 150, 45, 38, 255 });
            draw_box_rot((Vector3){ t->x, 1.47f + yh, t->z },
                          0.32f, 0.32f, 0.32f, 0.0f, 0.0f,
                          (Color){ 205, 165, 130, 255 });
            /* ronda 3 admin: rifle en las manos, apuntando a su objetivo
             * visual (el jugador); culata + cañón, ya no manos vacías */
            {
                float ryaw = atan2f(j->player.x - t->x,
                                    j->player.z - t->z);
                float rx = t->x + sinf(ryaw) * 0.34f;
                float rz = t->z + cosf(ryaw) * 0.34f;
                draw_box_rot((Vector3){ rx, 1.08f + yh, rz },
                              0.07f, 0.09f, 0.55f, ryaw, 0.0f,
                              (Color){ 45, 42, 40, 255 });
                draw_box_rot((Vector3){ rx - sinf(ryaw) * 0.28f,
                                         1.0f + yh,
                                         rz - cosf(ryaw) * 0.28f },
                              0.06f, 0.14f, 0.1f, ryaw, -0.4f,
                              (Color){ 60, 40, 28, 255 });
            }
            }
        } else {
            DrawCube((Vector3){ t->x, t->y + yh, t->z },
                     t->hx * 2, t->hy * 2, t->hz * 2, c);
        }
        /* B-F86: sombra de contacto bajo cada blanco o bot vivo */
        if (t->alive)
            DrawCube((Vector3){ t->x, 0.02f, t->z },
                     t->hx * 2.6f, 0.02f, t->hz * 2.6f,
                     (Color){ 26, 23, 20, 255 });
    }
    /* efectos de impacto + fogonazo */
    for (int i = 0; i < MAX_EFECTOS; i++) {
        if (j->efectos[i].ttl <= 0.0f) continue;
        Color c = j->efectos[i].target_hit ? (Color){ 255, 80, 60, 255 }
                                       : (Color){ 255, 220, 120, 255 };
        float s = j->efectos[i].target_hit ? 0.12f : 0.06f;
        /* B-F55: agujero de bala gris que se desvanece */
        if (j->efectos[i].marca) {
            float fa = j->efectos[i].ttl < 2.0f ? j->efectos[i].ttl / 2.0f
                                                : 1.0f;
            Color cm = { 40, 40, 40, (unsigned char)(220.0f * fa) };
            DrawCube(j->efectos[i].pos, 0.05f, 0.05f, 0.05f, cm);
        }
        /* B-F80: quemadura gris muy oscura que se desvanece */
        else if (j->efectos[i].quema) {
            float fq = j->efectos[i].ttl < 3.0f ? j->efectos[i].ttl / 3.0f
                                                : 1.0f;
            Color cq = { 25, 25, 25, (unsigned char)(190.0f * fq) };
            DrawCube(j->efectos[i].pos, 1.4f, 0.03f, 1.4f, cq);
        }
        /* B-F59: charco de sangre oscuro que se apaga */
        else if (j->efectos[i].blood) {
            float fs = j->efectos[i].ttl < 2.0f ? j->efectos[i].ttl / 2.0f
                                                : 1.0f;
            Color cs = { 120, 20, 15, (unsigned char)(200.0f * fs) };
            DrawCube(j->efectos[i].pos, 0.7f, 0.03f, 0.7f, cs);
        }
        /* B-F38: casquillo = cubo alargado dorado */
        else if (j->efectos[i].smoke) {
            /* B-F40: nube gris que crece y se apaga */
            Color gh = { 130, 130, 130,
                         (unsigned char)(150.0f * (j->efectos[i].ttl / 1.4f)) };
            float sh = 0.25f + (1.4f - j->efectos[i].ttl) * 0.5f;
            DrawCube(j->efectos[i].pos, sh, sh, sh, gh);
        } else if (j->efectos[i].trace) {
            /* B-F100: trazadora punteada — 8 cubos del cañón al impacto
             * (opaco: el alfa en RLSW se mezcla errático, B-F86) */
            Color ct = { 255, 240, 170, 255 };
            for (int k = 0; k < 8; k++) {
                float t = (k + 0.5f) / 8.0f;
                DrawCube((Vector3){
                             j->efectos[i].pos.x
                                 + (j->efectos[i].fin.x - j->efectos[i].pos.x) * t,
                             j->efectos[i].pos.y
                                 + (j->efectos[i].fin.y - j->efectos[i].pos.y) * t,
                             j->efectos[i].pos.z
                                 + (j->efectos[i].fin.z - j->efectos[i].pos.z) * t },
                         0.035f, 0.035f, 0.035f, ct);
            }
        } else if (j->efectos[i].chispa) {
            /* B-F103: chispa naranja que se encoge (opaco, lección B-F86) */
            float fp = j->efectos[i].ttl / 2.0f;
            float sp = 0.12f + 0.20f * fp;
            DrawCube(j->efectos[i].pos, sp, sp, sp,
                     (Color){ 255, 180, 60, 255 });
        } else if (j->efectos[i].wave) {
            /* B-F105: wireframe naranja que crece con la onda */
            float fo = 1.0f - j->efectos[i].ttl / 0.35f;
            float so = 0.4f + fo * 3.2f;
            DrawCubeWires(j->efectos[i].pos, so, so, so,
                          (Color){ 255, 120, 60, 255 });
        } else if (j->efectos[i].polvo) {
            /* B-F104: polvo beige que crece (opaco, lección B-F86) */
            float fd = j->efectos[i].ttl / 0.7f;
            float sd = 0.25f + (1.0f - fd) * 0.7f;
            Color cd = { 188, 178, 158, 255 };
            DrawCube(j->efectos[i].pos, sd, sd, sd, cd);
        } else if (!j->efectos[i].target_hit && j->efectos[i].vel.x != 0.0f) {
            /* B-F67: el casquillo se desvanece al agotarse
             * B-F112: latón por arma (pistola plateada, escopeta cobre)
             * B-F114: SMG rosada, sniper acerada, LMG oscura */
            float fc = j->efectos[i].ttl < 0.3f ? j->efectos[i].ttl / 0.3f
                                                : 1.0f;
            Color cc = c;
            if (j->efectos[i].cw == FPS_W_PISTOL)
                cc = (Color){ 210, 210, 215, 255 };
            else if (j->efectos[i].cw == FPS_W_SHOTGUN)
                cc = (Color){ 200, 120, 70, 255 };
            else if (j->efectos[i].cw == FPS_W_SMG)
                cc = (Color){ 230, 170, 115, 255 };
            else if (j->efectos[i].cw == FPS_W_SNIPER)
                cc = (Color){ 185, 200, 225, 255 };
            else if (j->efectos[i].cw == FPS_W_LMG)
                cc = (Color){ 140, 110, 60, 255 };
            cc.a = (unsigned char)(255.0f * fc);
            DrawCube(j->efectos[i].pos, 0.03f, 0.03f, 0.08f, cc);
        }
        else
            DrawCube(j->efectos[i].pos, s, s, s, c);
    }
    EndMode3D();

    /* mira telescópica (B-F14): en sniper con ADS pleno el arma se oculta */
    bool scoped = j->combat.actual == FPS_W_SNIPER && ads_p > 0.95f;
    /* B-F50: con el scope puesto la respiración balancea la mirilla */
    if (scoped) {
        float t2 = (float)GetTime();
        yaw += 0.0022f * sinf(t2 * 1.7f);
        pitch += 0.0018f * cosf(t2 * 1.3f);
    }

    /* viewmodel low-poly por arma (anclado a la cámara, pase 3D propio) */
    if (!scoped) {
    BeginMode3D(cam);
    {
        const FpsWeaponDef *d = fps_weapon_def(j->combat.actual);
        float fx = -sinf(yaw) * cosf(pitch);
        float fy2 = sinf(pitch);
        float fz = -cosf(yaw) * cosf(pitch);
        float rx = cosf(yaw), rz = -sinf(yaw);
        float side = 0.28f * (1.0f - ads_p);
        /* B-F71: el arma se queda atrás al hacer strafe */
        side -= j->input.move_x * 0.03f * (1.0f - ads_p);
        float down_pressed = 0.28f * (1.0f - ads_p);
        /* B-F76: respiración del arma en reposo (sin head-bob) */
        down_pressed -= 0.012f * (1.0f - ads_p)
               * sinf((float)GetTime() * 1.8f) * (1.0f - j->player.bob_amp);
        float adelante = (d->melee ? 0.45f : 0.55f) - 0.15f * ads_p
                       - 0.09f * j->vm_kick;
        /* B-F94: sacar el arma — sube desde abajo durante el cooldown del cambio */
        {
            const FpsWeapon *wd = &j->combat.weapons[j->combat.actual];
            down_pressed += 0.14f * (wd->cooldown > 0.0f
                              ? wd->cooldown / 0.35f : 0.0f);
        }
        /* B-F88: pose de carrera — el arma baja y se recoge al esprintar */
        static float sprint_p = 0.0f;
        float sp_obj = (j->player.sprinting && j->player.grounded
                        && ads_p < 0.1f) ? 1.0f : 0.0f;
        sprint_p += (sp_obj - sprint_p) * 8.0f * (1.0f / 60.0f);
        down_pressed += 0.10f * sprint_p;
        adelante += 0.08f * sprint_p;
        Vector3 base = {
            ex + fx * adelante + rx * side,
            ey + fy2 * adelante - down_pressed,
            ez + fz * adelante + rz * side
        };
        Color cWeapon = (Color){ 70, 70, 75, 255 };
        float lx = 0.1f, ly = 0.1f, lz = 0.5f;
        if (j->combat.actual == FPS_W_RIFLE) lz = 0.7f;
        if (j->combat.actual == FPS_W_SNIPER) { lz = 0.9f; cWeapon = (Color){ 60, 65, 60, 255 }; }
        if (j->combat.actual == FPS_W_SMG) lz = 0.45f;
        if (j->combat.actual == FPS_W_SHOTGUN) { lz = 0.8f; cWeapon = (Color){ 80, 62, 45, 255 }; }
        if (j->combat.actual == FPS_W_LMG) { lz = 0.85f; cWeapon = (Color){ 58, 60, 55, 255 }; }
        if (d->melee) { lx = 0.04f; ly = 0.04f; lz = 0.35f; cWeapon = (Color){ 180, 180, 190, 255 }; }
        if (j->flash > 0.0f && !d->melee) {
            /* feedback admin r3: fogonazo menos "boxel" — núcleo + dos
             * aletas en cruz alineadas con la vista, encogiéndose */
            Vector3 mouth = { base.x + fx * lz, base.y + fy2 * lz,
                             base.z + fz * lz };
            float fs = j->flash / 0.05f;   /* 1 -> 0 */
            float n = 0.10f + 0.10f * fs;
            DrawCube(mouth, n, n, n, (Color){ 255, 240, 160, 255 });
            draw_box_rot(mouth, 0.28f * fs + 0.06f, 0.035f, 0.035f,
                          yaw, pitch, (Color){ 255, 200, 90, 255 });
            draw_box_rot(mouth, 0.035f, 0.24f * fs + 0.06f, 0.035f,
                          yaw, pitch, (Color){ 255, 200, 90, 255 });
        }
        /* armas IQM de Red Eclipse: modelo real del arma actual con anim
         * de disparo/recarga; -90°: convención Cube Engine (el modelo mira
         * +X, nuestro yaw 0 mira +Z) */
        {
            int wid = j->combat.actual;
            FpsIqm *wq = &g_weapons_iqm[wid];
            if (wq->ok) {
                static float clk[FPS_W_COUNT];
                int anim = -1;
                if (j->combat.weapons[wid].reloading > 0.0f
                    && g_weapon_anim[wid][2] >= 0)
                    anim = g_weapon_anim[wid][2];
                else if (j->flash > 0.0f && g_weapon_anim[wid][1] >= 0)
                    anim = g_weapon_anim[wid][1];
                else if (g_weapon_anim[wid][0] >= 0)
                    anim = g_weapon_anim[wid][0];
                fps_iqm_draw(wq, anim, &clk[wid], 1.0f / 60.0f, base,
                                yaw, pitch, -1.5707963f, g_weapon_mult[wid],
                                false);
            } else if (j->combat.actual == FPS_W_RIFLE && g_model_ok) {
            /* el AK apunta -Z: rotY(yaw)·rotX(pitch) alinea con la vista;
             * el giro extra muestra el costado (el modelo es fino en X) */
            Matrix rot = MatrixMultiply(MatrixMultiply(MatrixRotateY(yaw),
                                                       MatrixRotateX(pitch)),
                                        MatrixRotateY(0.55f));
            for (int i = 0; i < g_ak_w.meshCount; i++) {
                const Mesh *fr = &g_model_rifle.meshes[i];
                Mesh *wk = &g_ak_w.meshes[i];
                for (int v = 0; v < fr->vertexCount; v++) {
                    Vector3 p = { fr->vertices[v * 3 + 0],
                                  fr->vertices[v * 3 + 1],
                                  fr->vertices[v * 3 + 2] };
                    Vector3 wv = Vector3Add(Vector3Transform(p, rot), base);
                    wk->vertices[v * 3 + 0] = wv.x;
                    wk->vertices[v * 3 + 1] = wv.y;
                    wk->vertices[v * 3 + 2] = wv.z;
                }
            }
            for (int i = 0; i < g_ak_w.meshCount; i++)
                DrawMesh(g_ak_w.meshes[i],
                         g_model_rifle.materials[g_model_rifle.meshMaterial
                                                     ? g_model_rifle.meshMaterial[i]
                                                     : 0],
                         MatrixIdentity());
        } else {
            /* feedback admin r2: el arma low-poly no acompanaba a la camara
             * (DrawCube no rota). Horneado CPU-side, misma leccion RLSW del
             * AK: rot = rotY(yaw)·rotX(pitch) alinea el cañón (-Z) con la
             * vista. */
            draw_box_rot(base, lx, ly, lz, yaw, pitch, cWeapon);
        }
        }
    }
    EndMode3D();
    }

    /* mira telescópica (B-F14): overlay negro con aro y retícula en cruz */
    if (scoped) {
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        int cx = sw / 2, cy = sh / 2;
        int r = (int)(sh * 0.32f);
        Color black = { 8, 10, 8, 255 };
        hud_rect(0, 0, sw, cy - r, black);
        hud_rect(0, cy + r, sw, sh - (cy + r), black);
        hud_rect(0, cy - r, cx - r, 2 * r, black);
        hud_rect(cx + r, cy - r, sw - (cx + r), 2 * r, black);
        DrawLineEx((Vector2){ (float)(cx - r), (float)cy },
                   (Vector2){ (float)(cx + r), (float)cy }, 1, black);
        DrawLineEx((Vector2){ (float)cx, (float)(cy - r) },
                   (Vector2){ (float)cx, (float)(cy + r) }, 1, black);
    }

    /* ---- HUD estilo CS 1.6 (B-F4) ---- */
    Color hud = (Color){ 200, 220, 210, 255 };
    int ww = GetScreenWidth(), wh = GetScreenHeight();

    if (j->pause)
        hud_text("PAUSA", ww / 2 - 50, wh / 2 - 120, 24, hud);
    /* B-F37: destello blanco de la explosión */
    if (j->flash_ttl > 0.0f) {
        Color fl = { 255, 245, 220,
                     (unsigned char)(200.0f * (j->flash_ttl / 0.25f)) };
        hud_rect(0, 0, ww, wh, fl);
    }
    /* B-F28: viñeta de daño (borde rojo al recibir) y vida baja (pulso) */
    {
        float a = j->damage_ttl > 0.0f ? 0.65f * (j->damage_ttl / 0.5f) : 0.0f;
        if (j->stats.health > 0 && j->stats.health < 30) {
            /* B-F84: el pulso late con el corazon (ciclo de 0.9 s del latido
             * B-F60) y su intensidad crece al caer la vida */
            float gravity = 1.0f - j->stats.health / 30.0f;
            float phase = 1.0f - fmodf(j->latido_t, 0.9f) / 0.9f;
            float latido = expf(-phase * 4.0f);
            a = fmaxf(a, 0.18f + 0.10f * gravity
                          + latido * (0.12f + 0.22f * gravity));
        }
        if (a > 0.01f) {
            Color vz = { 200, 30, 25, (unsigned char)(a * 255.0f) };
            int g = 46;
            hud_rect(0, 0, ww, g, vz);
            hud_rect(0, wh - g, ww, g, vz);
            hud_rect(0, g, g, wh - 2 * g, vz);
            hud_rect(ww - g, g, g, wh - 2 * g, vz);
        }
    }
    /* B-F92: salpicadura de sangre — gotas que resbalan y se desvanecen */
    if (j->blood_ttl > 0.0f) {
        static const float gx[6] = { 0.30f, 0.55f, 0.68f, 0.42f, 0.62f, 0.35f };
        static const float gy[6] = { 0.30f, 0.22f, 0.45f, 0.55f, 0.65f, 0.75f };
        float age = 1.2f - j->blood_ttl;
        for (int i = 0; i < 6; i++) {
            float retardo = i * 0.08f;
            if (age < retardo) continue;
            float t = age - retardo;
            int x = (int)(ww * gx[i]);
            int y = (int)(wh * gy[i] + t * 55.0f);
            unsigned char alpha_byte =
                (unsigned char)(180.0f * (j->blood_ttl / 1.2f));
            hud_rect(x, y, 4 + (i & 1) * 2, 10 + i * 2,
                     (Color){ 150, 20, 15, alpha_byte });
        }
    }
    /* crosshair dinámico: el hueco crece con el spread real (moverse/disparar) */
    float gap = 4.0f + fps_spread_total(&j->combat, &j->player) * 2600.0f;
    /* B-F78: el retroceso del disparo abre la cruz un instante */
    gap += j->vm_kick * 5.0f;
    float len = 7.0f;
    Vector2 c = { ww / 2.0f, wh / 2.0f };
    Color ch = (Color){ 60, 230, 90, 255 };
    /* B-F64: la cruz se enciende roja sobre un blanco vivo */
    if (look_over_target(j, ex, ey, ez, yaw, pitch))
        ch = (Color){ 230, 60, 50, 255 };
    /* B-F36: con el cuchillo tampoco hay crosshair (estilo CS) */
    if (!scoped && !fps_weapon_def(j->combat.actual)->melee) {
        DrawLineEx((Vector2){ c.x - gap - len, c.y }, (Vector2){ c.x - gap, c.y }, 2, ch);
        DrawLineEx((Vector2){ c.x + gap, c.y }, (Vector2){ c.x + gap + len, c.y }, 2, ch);
        DrawLineEx((Vector2){ c.x, c.y - gap - len }, (Vector2){ c.x, c.y - gap }, 2, ch);
        DrawLineEx((Vector2){ c.x, c.y + gap }, (Vector2){ c.x, c.y + gap + len }, 2, ch);
    }
    /* B-F117: tajo del cuchillo — arco blanco que barre y se apaga
     * (flip manual por vertice, misma nota RLSW del hitmarker) */
    if (j->tajo_ttl > 0.0f) {
        float pt = j->tajo_ttl / 0.18f;
        float a0 = (-120.0f + 110.0f * (1.0f - pt)) * 3.14159265f / 180.0f;
        Color ct = (Color){ 235, 235, 240, (unsigned char)(255.0f * pt) };
        Vector2 prev = { 0, 0 };
        for (int k = 0; k <= 6; k++) {
            float aa = a0 + 55.0f * 3.14159265f / 180.0f * k / 6.0f;
            Vector2 pv = { c.x + 40.0f * cosf(aa),
                           wh - (c.y + 40.0f * sinf(aa)) };
            if (k > 0)
                DrawLineEx(prev, pv, 3, ct);
            prev = pv;
        }
    }
    /* hitmarker (B-F12): X sobre la cruz, roja si el golpe mato */
    /* OJO RLSW: los quads 2D de esta zona se rasterizan con Y invertida
     * (y' = wh - y, hueco del backend software ya pedido por buzon), por eso
     * estos indicadores llevan flip manual en cada vertice. */
    if (j->hitmark > 0.0f) {
        Color hm = j->hitkill ? (Color){ 230, 60, 50, 255 }
                              : (Color){ 255, 255, 255, 220 };
        float o = gap + 2.0f, l = 7.0f;
        float yf = (float)wh;
        DrawLineEx((Vector2){ c.x - o, yf - (c.y - o) },
                   (Vector2){ c.x - o + l, yf - (c.y - o + l) }, 2, hm);
        DrawLineEx((Vector2){ c.x + o, yf - (c.y - o) },
                   (Vector2){ c.x + o - l, yf - (c.y - o + l) }, 2, hm);
        DrawLineEx((Vector2){ c.x - o, yf - (c.y + o) },
                   (Vector2){ c.x - o + l, yf - (c.y + o - l) }, 2, hm);
        DrawLineEx((Vector2){ c.x + o, yf - (c.y + o) },
                   (Vector2){ c.x + o - l, yf - (c.y + o - l) }, 2, hm);
    }
    /* indicador de direccion del dano (B-F12): arco rojo hacia la fuente */
    if (j->dmg_ttl > 0.0f) {
        float a = j->dmg_ttl;
        Color red = { 230, 60, 50, (unsigned char)(160 * a) };
        float R = 90.0f;
        Vector2 cc = { ww / 2.0f, wh / 2.0f };
        /* OJO RLSW: el rasterizador de triangulos aplica su propio flip de Y
         * (screen = wh - y) y solo dibuja shoelace negativo en coords de
         * dibujo; con coords originales eso exige el orden p1,p2,p3. Hueco
         * del backend software, ya pedido por buzon. */
        Vector2 p1 = { cc.x + sinf(j->dmg_dir) * R,
                       cc.y - cosf(j->dmg_dir) * R };
        Vector2 p2 = { cc.x + sinf(j->dmg_dir - 0.28f) * (R - 14.0f),
                       cc.y - cosf(j->dmg_dir - 0.28f) * (R - 14.0f) };
        Vector2 p3 = { cc.x + sinf(j->dmg_dir + 0.28f) * (R - 14.0f),
                       cc.y - cosf(j->dmg_dir + 0.28f) * (R - 14.0f) };
        DrawTriangle(p1, p2, p3, red);
    }

    /* vida + armadura abajo-izquierda */
    /* B-F39: la cifra de vida parpadea en rojo con vida baja */
    Color cvida = hud;
    if (j->stats.health <= 30)
        cvida = (Color){ 230, 70, 60,
                         (unsigned char)(150 + 105 * sinf((float)GetTime() * 8.0f)) };
    hud_text(TextFormat("%d", j->stats.health), 24, wh - 52, 34, cvida);
    hud_text("HP", 24, wh - 84, 16, hud);
    hud_text(TextFormat("%d", j->stats.armor), 120, wh - 52, 34, hud);
    hud_text("ARMOR", 120, wh - 84, 16, hud);

    /* munición abajo-derecha */
    const FpsWeapon *w = &j->combat.weapons[j->combat.actual];
    if (wdef->melee) {
        hud_text(d_name(j), ww - 150, wh - 52, 30, hud);
    } else {
        /* B-F62: munición baja parpadea en rojo */
        Color ca = hud;
        const FpsWeaponDef *wdm = fps_weapon_def(j->combat.actual);
        if (wdm->magazine > 0
            && w->ammo <= wdm->magazine / 5
            && fmodf(GetTime() * 4.0f, 1.0f) < 0.5f)
            ca = (Color){ 230, 60, 50, 255 };
        hud_text(TextFormat("%d | %d", w->ammo, w->reserve),
                 ww - 180, wh - 52, 34, ca);
        hud_text(TextFormat("%s%s", wdef->name,
                 w->reloading > 0.0f ? " (RECARGA)" : ""),
                 ww - 180, wh - 84, 16, hud);
        /* B-F47: barra de progreso de la recarga */
        if (w->reloading > 0.0f && wdef->reload > 0.0f) {
            float p = 1.0f - w->reloading / wdef->reload;
            if (p < 0.0f) p = 0.0f;
            if (p > 1.0f) p = 1.0f;
            hud_rect(ww - 180, wh - 66, (int)(110 * p), 6,
                     (Color){ 90, 200, 110, 255 });
            hud_rect(ww - 180, wh - 66, 110, 6,
                     (Color){ 255, 255, 255, 40 });
        }
    }

    /* B-F31: granadas restantes junto a la municion */
    hud_text(TextFormat("G %d", j->granaderas.reserve), ww - 180, wh - 112, 16, hud);
    /* B-F73: mecha de la granada en vuelo, cuenta atrás en rojo */
    for (int gi = 0; gi < j->granaderas.count; gi++) {
        const FpsGrenade *gr = &j->granaderas.g[gi];
        if (!gr->active) continue;
        hud_text(TextFormat("%.1f", (double)gr->fuse), ww - 118, wh - 112,
                 16, (Color){ 240, 90, 70, 255 });
        break;
    }
    /* B-F49: cooldown de granada como barra que se vacía */
    if (j->granaderas.cd > 0.0f) {
        float p = j->granaderas.cd / FPS_GRENADE_CD;
        if (p > 1.0f) p = 1.0f;
        hud_rect(ww - 150, wh - 108, (int)(40 * p), 4,
                 (Color){ 220, 180, 70, 255 });
    }
    /* marcador arriba-derecha (kills) */
    hud_text(TextFormat("KILLS %d", j->stats.kills), ww - 130, 14, 20, hud);
    /* ronda 6: proteccion de spawn activa (aviso bajo el cronometro) */
    if (j->stats.invulnerability_time > 0.0f)
        hud_text(TextFormat("PROTECCION %.1f", (double)j->stats.invulnerability_time),
                 ww / 2 - 62, 64, 16, (Color){ 120, 220, 255, 230 });
    /* ronda (B-F22): cronometro arriba-centro y banner de estado */
    hud_text(TextFormat("W%d L%d", j->rounds_ok, j->rounds_perd),
             ww - 130, 40, 16, (Color){ 180, 200, 190, 220 });
    hud_text(TextFormat("%d:%02d", (int)j->round_t / 60, (int)j->round_t % 60),
             ww / 2 - 20, 14, 20, hud);
    /* B-F87: enemigos vivos bajo el cronometro */
    {
        int alive = 0;
        for (int i = 0; i < j->target_set.count; i++)
            if (j->target_set.targets[i].alive) alive++;
        hud_text(TextFormat("ENEMIGOS %d", alive), ww / 2 - 52, 40, 16,
                 (Color){ 180, 200, 190, 220 });
    }
    if (j->round_ok)
        hud_text("RONDA SUPERADA", ww / 2 - 110, wh / 2 - 90, 34, hud);
    if (j->round_lost)
        hud_text("HAS CAIDO", ww / 2 - 80, wh / 2 - 90, 34,
                 (Color){ 230, 70, 60, 255 });
    /* B-F97: indicador de silencio */
    if (g_mute)
        hud_text("SILENCIO (M)", 16, 16, 16, (Color){ 200, 200, 200, 220 });
    /* B-F96: aviso de racha de bajas */
    if (j->racha >= 2 && j->round_t - j->ult_baja_t < 1.5f) {
        const char *msg = j->racha == 2 ? "DOBLE BAJA"
                        : j->racha == 3 ? "TRIPLE BAJA" : "RACHA x4+";
        hud_text(msg, ww / 2 - 70, 120, 26, (Color){ 240, 200, 80, 255 });
    }
    /* B-F90: precision de la ronda al cerrar */
    if (j->round_ok || j->round_lost)
        hud_text(TextFormat("PRECISION %d%%",
                            100 * j->impactos / (j->shots > 0 ? j->shots : 1)),
                 ww / 2 - 62, wh / 2 - 48, 20, hud);
    /* B-F113: mejor racha de la ronda */
    if (j->round_ok || j->round_lost)
        hud_text(TextFormat("MEJOR RACHA %d", j->max_racha),
                 ww / 2 - 62, wh / 2 - 68, 16, hud);
    /* B-F118: bajas del jugador en la ronda */
    if (j->round_ok || j->round_lost)
        hud_text(TextFormat("BAJAS %d", j->bajas_round),
                 ww / 2 - 62, wh / 2 - 24, 16, hud);
    /* B-F63: pista de reinicio cuando la ronda cerró */
    if (j->round_ok || j->round_lost)
        hud_text("ESPACIO: nueva ronda", ww / 2 - 95, wh / 2 - 44, 16,
                 (Color){ 200, 200, 210, 220 });

    /* ronda 3 admin: aviso central (RONDA N / SUPERADA / PERDIDA) */
    if (g_notice_t > 0.0f && !g_in_menu) {
        int tw = (int)(strlen(g_notice_txt) * 14.0f) + 20;
        hud_rect(ww / 2 - tw / 2, wh / 2 - 130, tw, 34,
                 (Color){ 10, 12, 16, 200 });
        hud_text(g_notice_txt, ww / 2 - tw / 2 + 10, wh / 2 - 124, 22,
                 (Color){ 250, 220, 120, 255 });
    }

    /* radar estilo CS 1.6 (B-F16): feedback admin r1 — mal posicionado y
     * con el mapeo mundo->radar invertido. Ahora: pantalla REAL de raylib,
     * arriba-izquierda, y un blanco DELANTE del jugador se dibuja ARRIBA
     * del centro (antes: abajo-izquierda con blips en espejo). */
    {
        int rcx = 100, rcy = 100, rr = 80;
        DrawCircle(rcx, rcy, (float)rr, (Color){ 10, 12, 10, 170 });
        DrawCircleLines(rcx, rcy, (float)rr, (Color){ 60, 80, 60, 255 });
        float fx = -sinf(yaw), fz = -cosf(yaw);
        float rx = cosf(yaw), rz = -sinf(yaw);
        float escala = (float)rr / 25.0f;
        for (int i = 0; i < j->target_set.count; i++) {
            const FpsTarget *t = &j->target_set.targets[i];
            if (!t->alive) continue;
            float dx = t->x - ex, dz = t->z - ez;
            float mx = dx * rx + dz * rz;
            float mf = dx * fx + dz * fz;
            if (mx * mx + mf * mf > (float)rr * (float)rr) continue;
            Color blip = i < j->target_set.n_static_entities
                             ? (Color){ 80, 200, 90, 255 }
                             : (Color){ 230, 60, 50, 255 };
            if (i >= j->target_set.n_static_entities
                && fps_bots_alerted(&j->target_set, i)
                && (g_frame / 10) % 2 == 0)
                continue;
            DrawCircle(rcx + (int)(mx * escala), rcy - (int)(mf * escala),
                       3.0f, blip);
        }
        /* B-F45: blip amarillo de granadas en vuelo */
        for (int gi = 0; gi < FPS_MAX_GRENADES; gi++) {
            const FpsGrenade *gr = &j->granaderas.g[gi];
            if (!gr->active) continue;
            float gdx = gr->x - ex, gdz = gr->z - ez;
            float gmx = gdx * rx + gdz * rz;
            float gmf = gdx * fx + gdz * fz;
            if (gmx * gmx + gmf * gmf > (float)rr * (float)rr) continue;
            DrawCircle(rcx + (int)(gmx * escala), rcy - (int)(gmf * escala),
                       2.0f, (Color){ 230, 200, 60, 255 });
        }
        /* blip del jugador (centro) + B-F95: cono de direccion (hacia arriba) */
        DrawCircle(rcx, rcy, 2.0f, (Color){ 230, 220, 200, 255 });
        DrawLine(rcx, rcy, rcx, rcy - 16, (Color){ 230, 220, 200, 200 });
        /* B-F74: ping rojo en el borde hacia el bot que dispara
         * (ping_my llega con el signo viejo: -componente frontal) */
        if (j->ping_ttl > 0.0f) {
            Color cp = { 240, 70, 55,
                         (unsigned char)(255.0f * (j->ping_ttl / 0.6f)) };
            DrawCircle(rcx + (int)(j->ping_mx * (rr - 6)),
                       rcy + (int)(j->ping_my * (rr - 6)), 3.0f, cp);
        }
    }

    /* kill feed (B-F15) bajo el marcador */
    for (int i = 0; i < 4; i++) {
        if (j->feed_ttl[i] <= 0.0f) continue;
        Color fc = hud;
        fc.a = (unsigned char)(255 * (j->feed_ttl[i] > 0.5f ? 1.0f
                                                            : j->feed_ttl[i] / 0.5f));
        hud_text(j->feed[i], ww - 150, 40 + 18 * i, 14, fc);
    }

    /* B-F57: marcador con TAB (estilo CS) */
    if (IsKeyDown(KEY_TAB)) {
        int pw = 320, ph = 158, px = ww / 2 - pw / 2, py = 90;
        hud_rect(px, py, pw, ph, (Color){ 10, 10, 14, 200 });
        hud_rect(px, py, pw, 26, (Color){ 30, 30, 40, 220 });
        hud_text("MARCADOR", px + 12, py + 5, 16, RAYWHITE);
        hud_text(TextFormat("Kills          %d", j->stats.kills),
                 px + 12, py + 38, 15, RAYWHITE);
        hud_text(TextFormat("Ronda          %d:%02d",
                            (int)j->round_t / 60, (int)j->round_t % 60),
                 px + 12, py + 60, 15, RAYWHITE);
        hud_text(TextFormat("Armadura       %d", j->stats.armor),
                 px + 12, py + 82, 15, RAYWHITE);
        int bv = 0;
        for (int i = 0; i < j->target_set.count; i++)
            if (j->target_set.targets[i].alive) bv++;
        hud_text(TextFormat("Blancos vivos  %d/%d", bv, j->target_set.count),
                 px + 12, py + 104, 15, RAYWHITE);
        hud_text(TextFormat("Granadas       %d", j->granaderas.reserve),
                 px + 12, py + 126, 15, RAYWHITE);
    }

    /* B-F70: ayuda de controles los primeros 5 s de ronda */
    if (j->round_t < 5.0f) {
        Color ch2 = { 220, 220, 230, (unsigned char)(180 - 36 * j->round_t) };
        hud_text("WASD mover  SHIFT correr  CTRL agachar  ALT sigilo",
                 ww / 2 - 230, wh - 150, 14, ch2);
        hud_text("CLIC disparar  CLIC DER apuntar  R recargar  G granada",
                 ww / 2 - 230, wh - 130, 14, ch2);
        hud_text("P pausa  TAB marcador  ESPACIO reiniciar  M silencio",
                 ww / 2 - 230, wh - 110, 14, ch2);
        hud_text("Q/E bordear  1-7 armas (6 escopeta, 7 LMG)",
                 ww / 2 - 230, wh - 90, 14, ch2);
    }

    /* menú principal (feedback admin r1/r3): JUGAR / OPCIONES / SALIR */
    if (g_in_menu && !g_shot_mode) {
        int mw = 560, mh = 300;
        int mx2 = ww / 2 - mw / 2, my2 = wh / 2 - mh / 2;
        hud_rect(0, 0, ww, wh, (Color){ 8, 10, 12, 160 });
        hud_rect(mx2, my2, mw, mh, (Color){ 12, 14, 18, 235 });
        hud_rect(mx2, my2, mw, 44, (Color){ 30, 34, 44, 240 });
        if (g_menu_options) {
            hud_text("OPCIONES", mx2 + 20, my2 + 8, 26, RAYWHITE);
            const char* filas[3] = { "Sensibilidad", "Volumen", "FOV" };
            char val[3][32];
            snprintf(val[0], sizeof val[0], "< %.1f >", g_sens);
            snprintf(val[1], sizeof val[1], "< %d0%% >",
                     (int)(g_vol * 10.0f));
            snprintf(val[2], sizeof val[2], "< %.0f >", g_fov);
            for (int i = 0; i < 3; i++) {
                Color c = (g_opc_item == i) ? (Color){ 250, 220, 120, 255 }
                                            : hud;
                hud_text(filas[i], mx2 + 40, my2 + 80 + 40 * i, 20, c);
                hud_text(val[i], mx2 + mw - 180, my2 + 80 + 40 * i, 20, c);
            }
            hud_text("flechas: mover y ajustar   ESC: volver",
                     mx2 + 20, my2 + mh - 34, 15,
                     (Color){ 150, 155, 165, 220 });
        } else {
            hud_text("PROTOLAB FPS", mx2 + 20, my2 + 8, 26, RAYWHITE);
            const char* items[MENU_N_ITEMS] = {
                "JUGAR",
                (g_mode == 0) ? "MODO: RONDA" : "MODO: DM A 10",
                "OPCIONES", "SALIR"
            };
            for (int i = 0; i < MENU_N_ITEMS; i++) {
                Color c = (g_menu_item == i) ? (Color){ 250, 220, 120, 255 }
                                             : hud;
                hud_text(items[i], mx2 + 40, my2 + 76 + 40 * i, 22, c);
            }
            hud_text("WASD mover   RATON mirar   CLIC disparar",
                     mx2 + 20, my2 + mh - 56, 15,
                     (Color){ 150, 155, 165, 220 });
            hud_text("flechas + ENTER (o clic): elegir   ESC en partida: menu",
                     mx2 + 20, my2 + mh - 34, 15,
                     (Color){ 150, 155, 165, 220 });
        }
    }

    /* debug mínimo (B-F1) */
    hud_text(TextFormat("pos %.1f %.1f %.1f", ex, ey, ez), 10, 32, 14, LIME);
    DrawFPS(ww - 70, wh - 64);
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
    /* menú de bienvenida: el cursor queda libre hasta entrar al juego
     * (capturas headless: entra directo, sin menú) */
    if (g_shot_mode) DisableCursor();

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
    while (!WindowShouldClose() && !g_exit && !GM_ShouldExit(&m) &&
           (!shotFrames || frame < shotFrames)) {
        float dt = shotFrames ? 1.0f / 60.0f : GetFrameTime();
        GI2_Poll();
        GI_Update();
        GM_Tick(&m, dt);
        GM_Draw(&m);
        frame++;
    }
    if (shotFrames && frame == shotFrames) TakeScreenshot(shotPath);

    if (__atomic_load_n(&g_audio_ok, __ATOMIC_ACQUIRE)) {
        UnloadSound(g_snd_step); UnloadSound(g_snd_hit); UnloadSound(g_snd_change);
        UnloadSound(g_snd_bounce); UnloadSound(g_snd_jump); UnloadSound(g_snd_melee);
        UnloadSound(g_snd_dolor); UnloadSound(g_snd_launch);
        UnloadSound(g_snd_latido); UnloadSound(g_snd_clink);
        UnloadSound(g_snd_win); UnloadSound(g_snd_lose);
    UnloadSound(g_snd_shot); UnloadSound(g_snd_reload);
    UnloadSound(g_snd_cancel);
        UnloadSound(g_snd_explosion);
        CloseAudioDevice();
    }
    GI_Shutdown();
    CloseWindow();
    return 0;
}
