/* pong_core — implementación (ver .h). Cada subsistema del juego es una
 * llamada a un módulo; este archivo es el pegamento, nada más.
 */
#include "pong_core.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ginput.h"
#include "gphys.h"
#include "gevent.h"
#include "gui.h"
#include "gconf.h"
#include "gsave.h"
#include "rlpt.h"
#include "rlc.h"
#include "rlp.h"
#include "rla.h"
#include "rlt.h"
#include "rl_tex.h"
#include "hooks.h"
#include "rl_ai.h"
#include "rlpg.h"
#include "rlr3.h"

Pong P;

#define FIELD_W PONG_FIELD_W
#define FIELD_H PONG_FIELD_H
#define PADDLE_W 22.0f
#define PADDLE_H 120.0f
#define PADDLE_X 70.0f
#define BALL_R 11.0f
#define POINTS_WIN 7
#define VEL_PADDLE 560.0f
#define BALL_VX_MIN 0.20f      /* fracción mínima de velocidad horizontal:
                                * mata el rebote degenerado ~90° (feedback 2) */

static GPWorld* physics;
static int emisorEstela = -1, emisorChispas = -1;
static int agenteAI = -1;
static int trail_voice = -1, anchor_tail = -1, anchor_muzzle_left = -1, anchor_muzzle_right = -1;
static int hostBall = -1, hostLeft = -1, hostRight = -1;
static int shotGame = -1, shotCine = -1;
/* gracia de input tras PONG_Init: el clic con el que se enfoca la ventana
 * cae dentro y el menu lo toma como JUGAR (partido fantasma al abrir) */
static float inputGrace = 0.0f;
static int texLogo = -1, decalLogo = -1;
static int cfgFxOn = -1, cfgFxInt = -1, cfgAiLevel = -1, cfgVol = -1;
static int cfgVel = -1, cfgCal = -1, cfgLanguage = -1, cfgMode = -1;
static int accUp = -1, accDown = -1, accPause = -1, accLaunch = -1;
static int accFx = -1, accReset = -1;
static PongSoundFn soundHook;
static PongNoteFn noteHook;
static RLPG_Rng rngServe, rngPower, rngAI;
static GPBody* ballBody;
static GPBody* left_paddle_body;
static GPBody* right_paddle_body;
static float prevVx, prevVy, coolWall, coolPaddle;
static float curveForce = 0.0f;   /* curva activa: aceleracion vertical por golpe de pala */
static float sacaDir = 1.0f;
static int impactsPaddleDesdePower;

/* --- estadio variable (feedback 7/9/10) -------------------------------- */
typedef struct {
    PongObstState state;
    float x, y, w, h, t, notice, phase;
    GPBody* body;
} PongObs;
static PongObs obs[PONG_MAX_OBS];
typedef struct {           /* pared interior del set (AABB; 0 = fija) */
    float x, y, w, h;
    float baseY, oscAmp, oscFreq;
} PongWallI;
static PongWallI walls[PONG_MAX_WALLS];
static GPBody* wallBody[PONG_MAX_WALLS];
static int wallsN;
typedef struct {
    int active;
    float ax, ay, bx, by, r;
} PongPortalI;
static PongPortalI portals[PONG_MAX_PORTALS];
static int portalsN;

typedef struct { float x, y; int side; int power; } PongFx;
static PongFx fxRing[4];
static int fxFecha;

static void PONG_applyLevelAI(void);
static void banner(const char* text, float seg);
static void stadium_build(void);
static void powerup_apply(PongPowerup kind);
static void cfg_save(void);

/* ------------------------------------------------------------------ */
static PongFx* fx_reservar(float x, float y, int side, int power)
{
    PongFx* f = &fxRing[fxFecha++ & 3];
    f->x = x; f->y = y; f->side = side; f->power = power;
    return f;
}

static void fx_burst(const PongFx* f, int n)
{
    if (emisorChispas < 0) return;
    float pos[3] = { f->x, f->y, 0.0f };
    /* doble SetEmitterPos: el primero guarda PP=old, el segundo hace
     * PP=new=current. Sin esto, rlpt_spawn (t=0 para bursts) spawnea en
     * PP = posicion del evento ANTERIOR (p.ej. la otra raqueta). */
    RLPT_SetEmitterPos(emisorChispas, pos);
    RLPT_SetEmitterPos(emisorChispas, pos);
    (void)n;
    RLPT_Burst(emisorChispas);
}

static void in_ball_wall(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.04f);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.55f, f->x, f->y, 0.0f);
        soundHook(voice, 1, f->x, f->y);
    }
}

static void in_ball_paddle(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.07f);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 3, 0, 0.9f, f->x, f->y, 0.0f);
        soundHook(voice, 0, f->x, f->y);
    }
}

static void in_obstacle_nace(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    banner("OBSTACULO EN EL CAMPO", 1.6f);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.9f, f->x, f->y, 0.0f);
        soundHook(voice, 5, f->x, f->y);
    }
}

static void banner(const char* text, float seg)
{
    snprintf(P.banner, sizeof P.banner, "%s", text);
    P.bannerT = seg;
}

static void stadium_build(void);

static void in_point(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.45f);
    if (shotCine >= 0) RLC_Go(shotCine, 0.5f);
    P.cineT = 1.4f;
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.95f, f->x, f->y, 0.0f);
        soundHook(voice, 2, f->x, f->y);
    }
    if (f->side == 0) { P.left_score++; banner("PUNTO IZQUIERDA", 1.4f); }
    else { P.right_score++; banner("PUNTO DERECHA", 1.4f); }
    P.rally = 0;
    if (P.left_score >= POINTS_WIN || P.right_score >= POINTS_WIN) {
        GEV_Emit("partida.fin", fx_reservar(f->x, f->y, f->side, 0), 0);
    } else {
        /* feedback admin r3: el estadio cambia en cada PUNTO anotado,
         * no en cada partida */
        P.setIdx = P.left_score + P.right_score;
        stadium_build();
    }
}

static void in_power_nace(const GEVEvent* ev, void* ud)
{
    (void)ev; (void)ud;
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 0.8f, 0.0f, 0.0f, 0.0f);
        soundHook(voice, 3, 0.0f, 0.0f);
    }
}

static void in_power_tomado(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.12f);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 3, 0, 0.95f, f->x, f->y, 0.0f);
        soundHook(voice, 3, f->x, f->y);
    }
    static const char* const names[4] = { "", "PALA GIGANTE", "BOLA RAPIDA", "BOLA CON CURVA" };
    if (f->power >= 1 && f->power <= 3) banner(names[f->power], 1.6f);
}

static void in_match_fin(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    P.state = PONG_FIN;
    P.power.alive = false;
    RLC_Trauma(0.6f);
    if (f->side == 0) {
        P.wins_left++;
        banner("GANA IZQUIERDA - R reinicia", 60.0f);
    } else {
        P.wins_right++;
        banner("GANA DERECHA - R reinicia", 60.0f);
    }
    P.sacaSide = 1 - f->side;   /* feedback 4: el perdedor del set saca el próximo */
    GSv_SetInt("victorias.izq", P.wins_left);
    GSv_SetInt("victorias.der", P.wins_right);
    GSv_SetInt("record.rally", P.maxRally);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 4, 0, 1.0f, 640.0f, 400.0f, 0.0f);
        soundHook(voice, 4, 640.0f, 400.0f);
    }
}

static void in_portal(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.15f);
    if (soundHook) {
        int voice = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 0.85f, f->x, f->y, 0.0f);
        soundHook(voice, 6, f->x, f->y);
    }
}

/* ------------------------------------------------------------------ */
static void cfg_save(void)
{
    uint8_t buf[256];
    uint32_t n = GC_DumpOverrides(buf, sizeof buf);
    if (n > 0) GSv_SetBytes("conf", buf, n);
}

static void in_cfg_change(const char* name, void* ud)
{
    (void)ud;
    if (!strcmp(name, "postfx.activado")) {
        P.fxActive = GC_GetBool(cfgFxOn, false);
        PONG_Note(P.fxActive ? "postfx ACTIVADO" : "postfx desactivado");
    } else if (!strcmp(name, "audio.volumen")) {
        RLA_SetBusVolume(RLA_BUS_MASTER, (float)GC_GetFloat(cfgVol, 0.8));
    } else if (!strcmp(name, "particulas.calidad")) {
        RLPT_SetQuality((int)GC_GetInt(cfgCal, 3));
    }
    cfg_save();
}

static void declarar_gui(void)
{
    const GUIDef defs[] = {
        { "hud.marcador", -1, 0.30f, 0.03f, 0.70f, 0.12f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "hud.banner",   -1, 0.15f, 0.40f, 0.85f, 0.56f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "hud.ayuda",    -1, 0.01f, 0.945f, 0.99f, 0.995f, 0, 0, 0, 0, 0.0f, 0.5f },
        { "hud.ai",       -1, 0.012f, 0.03f, 0.22f, 0.10f, 0, 0, 0, 0, 0.0f, 0.5f },
        { "menu.panel",   -1, 0.34f, 0.30f, 0.66f, 0.72f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.reanudar", 4, 0.10f, 0.10f, 0.90f, 0.32f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.modo",     4, 0.10f, 0.36f, 0.90f, 0.58f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.ianivel",  4, 0.10f, 0.62f, 0.90f, 0.80f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.salir",    4, 0.10f, 0.84f, 0.90f, 0.99f, 0, 0, 0, 0, 0.5f, 0.5f }
    };
    GUI_DefineAll(defs, (int)(sizeof defs / sizeof defs[0]));
    GUI_LocAdd("es", "menu.reanudar", "REANUDAR");
    GUI_LocAdd("es", "menu.salir", "SALIR");
    GUI_LocAdd("en", "menu.reanudar", "RESUME");
    GUI_LocAdd("en", "menu.salir", "QUIT");
    GUI_LocSet(GC_GetStr(cfgLanguage, "es"));
}

static void declarar_hooks(void)
{
    GHConfig gc = { 0 };
    GH_Init(&gc);
    const GHDef anchors[] = {
        { "bola", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.izq", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.der", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "bola.cola", 0, { -BALL_R - 2, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.izq.morro", 1, { PADDLE_W * 0.5f + 3, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.der.morro", 2, { -PADDLE_W * 0.5f - 3, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }
    };
    hostBall = GH_Define(&anchors[0]);
    hostLeft = GH_Define(&anchors[1]);
    hostRight = GH_Define(&anchors[2]);
    anchor_tail = GH_Define(&anchors[3]);
    anchor_muzzle_left = GH_Define(&anchors[4]);
    anchor_muzzle_right = GH_Define(&anchors[5]);
    const GHAttachDef attachments[] = {
        { "estela", anchor_tail, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GH_RIGID, 0, GH_SCALE_INHERIT },
        { "destello.izq", anchor_muzzle_left, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GH_RIGID, 0, GH_SCALE_INHERIT },
        { "destello.der", anchor_muzzle_right, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GH_RIGID, 0, GH_SCALE_INHERIT }
    };
    trail_voice = GH_Attach(&attachments[0]);
    GH_Attach(&attachments[1]);
    GH_Attach(&attachments[2]);
}

static void declarar_camera(void)
{
    RLC_Init();
    if (!P.demo3d) {
        shotGame = RLC_AddShot2D("juego", FIELD_W * 0.5f, FIELD_H * 0.5f, 1.0f, 0.0f);
        shotCine = RLC_AddShot2D("cine", FIELD_W * 0.5f, FIELD_H * 0.5f, 1.22f, 0.0f);
        RLC_SetHandheld(shotGame, 0.30f, 0.8f);
    } else {
        /* feedback 6: toma de juego CENITAL (desde arriba), recta y quieta;
         * el replay del punto (inclinación + giro 360°) lo arma la demo 3D
         * con una toma orbital de camera mientras dura el hito */
        const float p0[3] = { 0.0f, 15.5f, 0.35f }, t0[3] = { 0.0f, 0.0f, 0.0f };
        shotGame = RLC_AddShot3D("toma", p0, t0, 50.0f);
        shotCine = RLC_AddShot3D("cenital", p0, t0, 50.0f);
        RLC_SetHandheld(shotCine, 0.10f, 0.7f);
    }
    RLC_SetShake(1.8f, 14.0f, 2.4f);
    RLC_Go(shotGame, 0.0f);
}

static void declarar_postfx(void)
{
    RLP_Init();
    int scan = RLP_Add(RLP_SCANLINE, 0.30f, RLP_PRI_MID);
    int vin = RLP_Add(RLP_VIGNETTE, 0.40f, RLP_PRI_MID);
    int cua = RLP_Add(RLP_QUANTIZE, 0.18f, RLP_PRI_LOW);
    float k = (float)GC_GetFloat(cfgFxInt, 0.6);
    RLP_SetIntensity(scan, 0.30f * k);
    RLP_SetIntensity(vin, 0.45f * k);
    RLP_SetIntensity(cua, 0.15f * k);
}

/* Bindings de teclado, perezosos: GI_Init RESETEA las fuentes conectadas,
 * asi que el consumidor puede conectar el teclado antes o despues de
 * PONG_Init; reintenta en cada Update hasta que "teclado" exista. */
static bool bindsPending = false;

static void bind_keyboard(void)
{
    int keyboard = GI_FindSource("teclado");
    if (keyboard < 0) {
        bindsPending = true;
        return;
    }
    GI_Bind(accUp, keyboard, 87, false);   /* W */
    GI_Bind(accUp, keyboard, 265, false);  /* arriba */
    GI_Bind(accDown, keyboard, 83, false);    /* S */
    GI_Bind(accDown, keyboard, 264, false);   /* abajo */
    GI_Bind(accPause, keyboard, 80, false);    /* P */
    GI_Bind(accPause, keyboard, 256, false);   /* Esc */
    GI_Bind(accLaunch, keyboard, 32, false);   /* espacio */
    GI_Bind(accFx, keyboard, 70, false);       /* F */
    GI_Bind(accReset, keyboard, 82, false);    /* R */
    /* gamepad: dpad + botones estándar */
    int pad = GI_FindSource("gamepad0");
    if (pad >= 0) {
        GI_Bind(accUp, pad, 12, false);    /* dpad arriba */
        GI_Bind(accDown, pad, 13, false);  /* dpad abajo */
        GI_Bind(accLaunch, pad, 0, false); /* botón A */
        GI_Bind(accPause, pad, 9, false);  /* botón Start */
        GI_Bind(accReset, pad, 8, false);  /* botón Select/Back */
    }
    bindsPending = false;
}

static void declarar_audio(void)
{
    RLA_Init(16);
    RLA_SetBusVolume(RLA_BUS_MASTER, (float)GC_GetFloat(cfgVol, 0.8));
    RLA_SetBusVolume(RLA_BUS_MUSIC, (float)GC_GetFloat(GC_Id("musica.volumen"), 0.55f));
    RLA_SetListener(FIELD_W * 0.5f, 0.0f, 0.0f, RLA_DIM_2D);
    RLA_SetSpatial(900.0f, RLA_ROLL_LINEAR_CLAMPED, 0.15f);
    /* música: loop en el bus MUSIC (feedback 5); la demo ata el WAV a la voz */
    if (soundHook) {
        int music_voice = RLA_Play(RLA_BUS_MUSIC, 0, 1, 0.9f);
        if (music_voice >= 0) soundHook(music_voice, 7, 0.0f, 0.0f);
    }
}

/* textura del logo: anillo de ruido fBm (procedural -> textures) */
static void declarar_textures(void)
{
    RL_TEX_Init((uint32_t)P.seed + 2);
    static uint8_t px[64 * 64 * 4];
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            float dx = (float)x - 31.5f, dy = (float)y - 31.5f;
            float d = sqrtf(dx * dx + dy * dy) / 31.5f;
            float anillo = 1.0f - fabsf(d - 0.62f) * 4.5f;
            float ruido = RLPG_Fbm2(P.seed + 77, (float)x * 0.14f, (float)y * 0.14f, 3, 0.5f);
            float a = anillo * (0.55f + 0.45f * ruido);
            if (a < 0.0f) a = 0.0f;
            uint8_t* q = &px[(y * 64 + x) * 4];
            q[0] = (uint8_t)(60 * a); q[1] = (uint8_t)(230 * a);
            q[2] = (uint8_t)(255 * a); q[3] = (uint8_t)(255 * a);
        }
    }
    texLogo = RL_TEX_AddTexture(px, 64, 64);
    RL_TEX_Decal d = { 0 };
    d.texId = texLogo;
    d.u = 0.5f; d.v = 0.5f; d.w = 0.16f; d.h = 0.26f;
    d.blend = RL_TEX_BLEND_ADD; d.layer = 1; d.visible = true;
    decalLogo = RL_TEX_AddDecal(&d);
    RL_TEX_Anim an = { 0 };
    an.decalId = decalLogo;
    an.a = d; an.b = d; an.b.rotDeg = 360.0f;
    an.duration = 26.0f; an.ease = RL_TEX_EASE_LINEAR; an.playing = true;
    RL_TEX_AddAnim(&an);
}

/* ------------------------------------------------------------------ */
void PONG_Note(const char* line)
{
    if (noteHook) noteHook(line);
}

void PONG_SetSoundHook(PongSoundFn fn) { soundHook = fn; }

void PONG_SetNoteHook(PongNoteFn fn) { noteHook = fn; }

void PONG_SetViewport(float w, float h)
{
    P.viewportW = w;
    P.viewportH = h;
}

/* --- genoma IA (evolucion estilo antena ST5 de la NASA) -----------------
 * 6 genes por nivel: [0]=maxSpeed [1]=turnRate [2]=error [3]=reacc
 * [4]=muerto [5]=arriveRadius. Por defecto mandan las tablas horneadas;
 * el harness headless tools/evolve_ai.c evolve contra fitness
 * medido (tasa de devolucion objetivo) y fija otros valores. */
#define PONG_AI_GEN_N 18
static float aiGen[PONG_AI_GEN_N];
static int   aiGenOn = 0;

void PONG_SetAiGenome(const float g[PONG_AI_GEN_N])
{
    if (!g) { aiGenOn = 0; return; }
    memcpy(aiGen, g, sizeof(aiGen));
    aiGenOn = 1;
}

static void PONG_applyLevelAI(void)
{
    if (agenteAI < 0) return;
    int level = (int)GC_GetInt(cfgAiLevel, 1);
    RL_AI_AgentCfg ai = { 0 };
    ai.pos[0] = FIELD_W - PADDLE_X; ai.pos[1] = FIELD_H * 0.5f;
    static const float vel[3] = { 300.0f, 400.0f, 520.0f };
    static const float rotation[3] = { 2.2f, 3.4f, 5.0f };
    static const float zigzag[3] = { 0.04f, 0.04f, 0.02f };
    float ms = vel[level], tr = rotation[level], ar = 30.0f;
    if (aiGenOn) {
        ms = aiGen[level * 6 + 0];
        tr = aiGen[level * 6 + 1];
        ar = aiGen[level * 6 + 5];
    }
    ai.maxSpeed = ms; ai.turnRate = tr;
    ai.arriveRadius = ar;
    ai.seeRange = 3000.0f; ai.seeFovDeg = 180.0f; ai.panicRange = 0.0f;
    ai.wanderAmp = zigzag[level]; ai.wanderFreq = 0.55f;
    ai.seekEnabled = true; ai.plane = RL_AI_PLANE_2D;
    RL_AI_SetParams(agenteAI, &ai);
}

int PONG_CfgFxActivated(void) { return GC_GetBool(cfgFxOn, false); }
int PONG_CfgFxIntensity(void) { return (int)(GC_GetFloat(cfgFxInt, 0.6) * 100.0); }
int PONG_CfgAiLevel(void) { return (int)GC_GetInt(cfgAiLevel, 1); }

/* --- obstaculos dinamicos (feedback 9): hasta 2 a la vez en CAOS -------- */
static int obsMax(void) { return P.mode == PONG_MODE_CHAOS ? 2 : 1; }

static void remove_all_obstacles(void)
{
    for (int i = 0; i < PONG_MAX_OBS; i++) {
        obs[i].state = PONG_OBS_NONE;   /* sin cuerpo fisico */
    }
}

static void spawn_obstacle(void)
{
    int slot = -1;
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].state == PONG_OBS_NONE) { slot = i; break; }
    if (slot < 0) return;
    PongObs* o = &obs[slot];
    const float mx = 380.0f, Mx = FIELD_W - 380.0f;
    const float my = 150.0f, My = FIELD_H - 150.0f;
    o->w = 40.0f;
    o->h = 110.0f + (float)RLPG_NextRange(&rngPower, 0, 80);
    o->x = mx + (float)RLPG_NextRange(&rngPower, 0, (int)(Mx - mx));
    o->y = my + (float)RLPG_NextRange(&rngPower, 0, (int)(My - my));
    o->t = 9.0f;
    o->notice = 1.2f;
    o->phase = 0.0f;
    o->state = PONG_OBS_NOTICE;
}

static void obstacle_tick(float dt)
{
    if (P.state != PONG_JUGANDO) return;
    P.obsNext -= dt;
    int alive = 0;
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].state != PONG_OBS_NONE) alive++;
    if (P.obsNext <= 0.0f && alive < obsMax()) {
        spawn_obstacle();
        P.obsNext = 7.0f + (float)RLPG_NextRange(&rngPower, 0, 6);
    }
    for (int i = 0; i < PONG_MAX_OBS; i++) {
        PongObs* o = &obs[i];
        if (o->state == PONG_OBS_NONE) continue;
        if (o->state == PONG_OBS_NOTICE) {
            o->notice -= dt;
            o->phase = 1.0f - o->notice / 1.2f;
            if (o->notice <= 0.0f) {
                o->state = PONG_OBS_ALIVE;   /* sin cuerpo fisico */
                o->phase = 0.0f;
                GEV_Emit("obstaculo.nace", fx_reservar(o->x, o->y, -1, 0), 0);
            }
            continue;
        }
        o->t -= dt;
        o->phase += dt * 3.0f;
        if (o->state == PONG_OBS_ALIVE && o->t <= 1.0f) {
            o->state = PONG_OBS_DYING;   /* sin cuerpo fisico */
        }
        if (o->t <= 0.0f) {
            o->state = PONG_OBS_NONE;
        }
    }
}

/* --- estadio variable entre sets (feedback 7) + portales (8) ------------ */
static void add_wall(float x, float y, float w, float h,
                         float oscAmp, float oscFreq)
{
    if (wallsN >= PONG_MAX_WALLS) return;
    PongWallI* m = &walls[wallsN];
    m->x = x; m->baseY = y; m->y = y; m->w = w; m->h = h;
    m->oscAmp = oscAmp; m->oscFreq = oscFreq;
    wallsN++;
}

static void add_portal(float ax, float ay, float bx, float by)
{
    if (portalsN >= PONG_MAX_PORTALS) return;
    PongPortalI* p = &portals[portalsN++];
    p->active = 1;
    p->ax = ax; p->ay = ay; p->bx = bx; p->by = by; p->r = 34.0f;
}

/* Un estadio distinto por set (el primero siempre es el rectángulo normal).
 * Los muros evitan los carriles de las palas (x < 200 / x > W-200) y el
 * centro de saque (±90 px) para no encerrar la bola. */
static void stadium_build(void)
{
    /* walls no tienen cuerpos fisicos (colision manual). Solo reset. */
    wallsN = 0;
    portalsN = 0;
    if (P.mode != PONG_MODE_CHAOS) return;
    switch (P.setIdx % 4) {
        case 1: {   /* Z: barras horizontales cruzadas + diagonal escalonada */
            add_wall(FIELD_W * 0.72f, 150.0f, 300.0f, 26.0f, 0, 0);
            add_wall(FIELD_W * 0.28f, FIELD_H - 150.0f, 300.0f, 26.0f, 0, 0);
            add_wall(FIELD_W * 0.5f + 55.0f, FIELD_H * 0.44f, 150.0f, 24.0f, 0, 0);
            add_wall(FIELD_W * 0.5f - 55.0f, FIELD_H * 0.56f, 150.0f, 24.0f, 0, 0);
            add_portal(430.0f, FIELD_H * 0.5f, FIELD_W - 430.0f, FIELD_H * 0.5f);
            break;
        }
        case 2: {   /* pilares desde los muros + pilar central oscilante */
            add_wall(FIELD_W * 0.34f, 110.0f, 42.0f, 220.0f, 0, 0);
            add_wall(FIELD_W * 0.66f, FIELD_H - 110.0f, 42.0f, 220.0f, 0, 0);
            add_wall(FIELD_W * 0.5f, FIELD_H * 0.5f, 46.0f, 130.0f,
                         130.0f, 0.55f);
            add_portal(360.0f, 170.0f, FIELD_W - 360.0f, FIELD_H - 170.0f);
            break;
        }
        case 3: {   /* lados que cambian: muescas arriba/abajo + totems */
            add_wall(FIELD_W * 0.5f, 84.0f, 260.0f, 24.0f, 0, 0);
            add_wall(FIELD_W * 0.5f, FIELD_H - 84.0f, 260.0f, 24.0f, 0, 0);
            add_wall(250.0f, FIELD_H * 0.36f, 24.0f, 180.0f, 0, 0);
            add_wall(FIELD_W - 250.0f, FIELD_H * 0.64f, 24.0f, 180.0f, 0, 0);
            add_portal(FIELD_W * 0.5f, 190.0f, FIELD_W * 0.5f, FIELD_H - 190.0f);
            break;
        }
        default: break;   /* set 0: rectángulo normal */
    }
}

/* teletransporte con conservación de velocidad (feedback 8) */
/* anti-loop de portales (feedback admin): tras cada teleport el portal se
 * DESARMA y no vuelve a armar hasta que la bola se aleja de su punto de
 * salida una distancia >= la separacion entre las dos bocas (o seguro de
 * 2.5 s). Asi A->B->A->B sin tocar nada es imposible da igual la
 * geometria del estadio. */
static bool portalArmed = true;
static float portalExitX, portalExitY, portalArmDist;

static void portals_tick(float dt)
{
    if (portalsN == 0) return;
    if (!portalArmed) {
        P.portalCool -= dt;
        float dx = ballBody->x - portalExitX, dy = ballBody->y - portalExitY;
        if (dx * dx + dy * dy >= portalArmDist * portalArmDist || P.portalCool <= 0.0f)
            portalArmed = true;
        if (!portalArmed) return;
    }
    for (int i = 0; i < portalsN; i++) {
        const PongPortalI* p = &portals[i];
        const float pares[2][2] = { { p->ax, p->ay }, { p->bx, p->by } };
        for (int e = 0; e < 2; e++) {
            float dx = ballBody->x - pares[e][0];
            float dy = ballBody->y - pares[e][1];
            if (dx * dx + dy * dy > p->r * p->r) continue;
            const float* sale = pares[1 - e];
            float m = sqrtf(ballBody->vx * ballBody->vx + ballBody->vy * ballBody->vy);
            if (m < 1e-4f) { ballBody->vx = P.ball.speed; m = P.ball.speed; }
            ballBody->x = sale[0] + ballBody->vx / m * (p->r + 6.0f);
            ballBody->y = sale[1] + ballBody->vy / m * (p->r + 6.0f);
            if (ballBody->y < BALL_R) ballBody->y = BALL_R;
            if (ballBody->y > FIELD_H - BALL_R) ballBody->y = FIELD_H - BALL_R;
            portalArmed = false;
            portalExitX = ballBody->x; portalExitY = ballBody->y;
            float sx = pares[0][0] - pares[1][0], sy = pares[0][1] - pares[1][1];
            portalArmDist = sqrtf(sx * sx + sy * sy) + 2.0f * p->r + 12.0f;
            P.portalCool = 2.5f;
            prevVx = ballBody->vx; prevVy = ballBody->vy;
            GEV_Emit("portal", fx_reservar(sale[0], sale[1], -1, 0), 0);
            return;
        }
    }
}

/* oscilación del estadio (feedback 10): muros marcados se mueven en Y */
static void walls_tick(void)
{
    for (int i = 0; i < wallsN; i++) {
        PongWallI* m = &walls[i];
        if (m->oscAmp <= 0.0f) continue;
        float ny = m->baseY + sinf(P.clock * m->oscFreq * 6.2831f) * m->oscAmp;
        /* feedback admin r3: el pilar oscilante no avanza SOBRE la bola
         * (una estatica que empuja expulsa la bola de golpe = rebote
         * fantasma). Espera a que la bola salga de su barrido. */
        if (ballBody) {
            float dx = fabsf(ballBody->x - m->x) - (m->w * 0.5f + P.ball.r);
            float dy = fabsf(ballBody->y - ny) - (m->h * 0.5f + P.ball.r);
            if (dx < 0.0f && dy < 0.0f) continue;
        }
        m->y = ny;
    }
}

int PONG_Mode(void) { return (int)P.mode; }

void PONG_SetMode(int mode)
{
    if (mode < 0 || mode > 1) return;
    GC_SetInt(cfgMode, mode);
    P.mode = (PongMode)mode;   /* el estadio nuevo rige en la próxima partida */
    cfg_save();
}

int PONG_WallsN(void) { return wallsN; }

void PONG_Wall(int i, float* x, float* y, float* w, float* h)
{
    if (i < 0 || i >= wallsN) return;
    if (x) *x = walls[i].x;
    if (y) *y = walls[i].y;
    if (w) *w = walls[i].w;
    if (h) *h = walls[i].h;
}

int PONG_ObstaclesN(void) { return PONG_MAX_OBS; }

int PONG_ObstacleState(int i)
{
    if (i < 0 || i >= PONG_MAX_OBS) return PONG_OBS_NONE;
    return (int)obs[i].state;
}

void PONG_ObstacleN(int i, float* x, float* y, float* w, float* h, float* phase)
{
    if (i < 0 || i >= PONG_MAX_OBS) return;
    if (x) *x = obs[i].x;
    if (y) *y = obs[i].y;
    if (w) *w = obs[i].w;
    if (h) *h = obs[i].h;
    if (phase) *phase = obs[i].phase;
}

int PONG_PortalsN(void) { return portalsN; }

void PONG_Portal(int i, float* ax, float* ay, float* bx, float* by, float* r)
{
    if (i < 0 || i >= portalsN) return;
    if (ax) *ax = portals[i].ax;
    if (ay) *ay = portals[i].ay;
    if (bx) *bx = portals[i].bx;
    if (by) *by = portals[i].by;
    if (r) *r = portals[i].r;
}

/* --- inyección para el oráculo headless --------------------------------- */
void PONG_TestSacar(int side)
{
    P.sacaSide = side ? 1 : 0;
    P.state = PONG_SACANDO;
    P.sacaT = 0.2f;
}

void PONG_TestInjectBall(float x, float y, float vx, float vy)
{
    ballBody->x = x; ballBody->y = y;
    ballBody->vx = vx; ballBody->vy = vy;
    P.ball.x = x; P.ball.y = y;
    prevVx = vx; prevVy = vy;
}

void PONG_TestForzarPowerup(int kind)
{
    if (kind < 1 || kind > 3) return;
    P.last_hit = 0;
    powerup_apply((PongPowerup)kind);
}

void PONG_TestSet(int setIdx)
{
    /* el set se deriva de las victorias acumuladas en NuevaPartida */
    P.wins_left = 0;
    P.wins_right = setIdx;
}

void PONG_TestObstacleDying(void)
{
    /* oracle r3: obstaculo que nace y entra directo a MURIENDO */
    spawn_obstacle();
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].state == PONG_OBS_NOTICE) { obs[i].notice = 0.0f; obs[i].t = 0.5f; }
}

int PONG_Anchor(const char* name) { return GH_Id(name); }
void PONG_SetFx(bool on) { GC_SetBool(cfgFxOn, on); }

void PONG_Pointer(float x, float y, bool pressed)
{
    GUI_Pointer(x, y, pressed);
}

void PONG_FreshMatch(void)
{
    P.left_score = P.right_score = 0;
    P.rally = 0;
    P.clock = 0.0f;
    P.setIdx = P.wins_left + P.wins_right;   /* cada set, un estadio distinto */
    P.mode = (PongMode)GC_GetInt(cfgMode, 0);
    P.left.growT = P.right.growT = 0.0f;
    P.left.x = PADDLE_X;
    P.right.x = FIELD_W - PADDLE_X;
    P.left.h = PADDLE_H; P.right.h = PADDLE_H;
    P.left.w = PADDLE_W; P.right.w = PADDLE_W;
    P.ball.r = BALL_R;
    P.left.y = P.right.y = FIELD_H * 0.5f;
    if (agenteAI >= 0) {
        const float p0[3] = { P.right.x, P.right.y, 0.0f };
        RL_AI_SetPos(agenteAI, p0);   /* sin esto la IA conserva la velocidad
                                      * vieja y la pala salta tras el reset */
    }
    P.curveT = P.fastT = 0.0f;
    curveForce = 0.0f;
    P.power.alive = false;
    remove_all_obstacles();
    P.obsNext = 9.0f;
    P.portalCool = 0.0f;
    portalArmed = true;          /* nueva partida: portal listo */
    stadium_build();
    P.state = PONG_SACANDO;
    P.sacaT = 1.0f;
    /* feedback 4: la bola nace junto a quien saca y viaja hacia el rival;
     * el primer saque de la partida es al azar (hecho en PONG_Init) */
    sacaDir = P.sacaSide == 0 ? 1.0f : -1.0f;
    P.ball.speed = (float)GC_GetFloat(cfgVel, 420.0);
    P.ball.x = P.sacaSide == 0 ? FIELD_W * 0.5f - 180.0f : FIELD_W * 0.5f + 180.0f;
    P.ball.y = FIELD_H * 0.5f;
    P.ball.vx = P.ball.vy = 0.0f;
    impactsPaddleDesdePower = 0;
    if (shotCine >= 0 && shotGame >= 0) RLC_Go(shotGame, 0.7f);
    banner("", 0.0f);
}

void PONG_Init(uint64_t seed, const char* savePath, bool demo3d)
{
    memset(&P, 0, sizeof P);
    P.demo3d = demo3d;
    P.seed = seed;

    RLT_Init(16.6);

    bind_keyboard();

    GIConfig gic = { 0 };
    GI_Init(&gic);
    accUp = GI_AddAction("arriba");
    accDown = GI_AddAction("abajo");
    accPause = GI_AddAction("pausa");
    accLaunch = GI_AddAction("lanzar");
    accFx = GI_AddAction("fx");
    accReset = GI_AddAction("reiniciar");
    bind_keyboard();

    GCConfig gcc = { 0 };
    GC_Init(&gcc);
    GC_Define("postfx.activado", GC_BOOL, 0, NULL, 0, 1);
    GC_Define("postfx.intensidad", GC_FLOAT, 0.6, NULL, 0.0, 1.0);
    GC_Define("ai.nivel", GC_INT, 1, NULL, 0, 2);
    GC_Define("audio.volumen", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    GC_Define("velocidad.base", GC_FLOAT, 420.0, NULL, 200.0, 900.0);
    GC_Define("particulas.calidad", GC_INT, 3, NULL, 0, 3);
    GC_Define("idioma", GC_STR, 0, "es", 0, 0);
    GC_Define("modo.juego", GC_INT, 0, NULL, 0, 1);
    GC_Define("musica.volumen", GC_FLOAT, 0.55f, NULL, 0.0, 1.0);
    cfgFxOn = GC_Id("postfx.activado");
    cfgFxInt = GC_Id("postfx.intensidad");
    cfgAiLevel = GC_Id("ai.nivel");
    cfgVol = GC_Id("audio.volumen");
    cfgVel = GC_Id("velocidad.base");
    cfgCal = GC_Id("particulas.calidad");
    cfgLanguage = GC_Id("idioma");
    cfgMode = GC_Id("modo.juego");
    GC_OnChange("postfx.activado", in_cfg_change, NULL);
    GC_OnChange("audio.volumen", in_cfg_change, NULL);
    GC_OnChange("particulas.calidad", in_cfg_change, NULL);

    GSvConfig sc = { 0 };
    sc.path = savePath;
    sc.autosaveMs = 2000;
    GSv_Init(&sc);
    if (GSv_Load() == GSV_OK) {
        uint8_t buf[256];
        uint32_t n = GSv_GetBytes("conf", buf, sizeof buf);
        if (n > 0) GC_LoadOverrides(buf, n);
        P.maxRally = (int)GSv_GetInt("record.rally", 0);
        P.wins_left = (int)GSv_GetInt("victorias.izq", 0);
        P.wins_right = (int)GSv_GetInt("victorias.der", 0);
    }
    P.fxActive = GC_GetBool(cfgFxOn, false);

    GUIConfig guic = { 0 };
    GUI_Init(&guic);
    declarar_gui();

    GEVConfig evc = { 0 };
    GEV_Init(&evc);
    GEV_On("bola.muro", in_ball_wall, NULL, 0);
    GEV_On("bola.pala", in_ball_paddle, NULL, 0);
    GEV_On("punto", in_point, NULL, 0);
    GEV_On("powerup.nace", in_power_nace, NULL, 0);
    GEV_On("powerup.tomado", in_power_tomado, NULL, 0);
    GEV_On("obstaculo.nace", in_obstacle_nace, NULL, 0);
    GEV_On("partida.fin", in_match_fin, NULL, 0);
    GEV_On("portal", in_portal, NULL, 0);

    RLPT_Init((unsigned)seed);
    RLPT_SetQuality((int)GC_GetInt(cfgCal, 3));
    RLPT_Emitter e = { 0 };
    e.rate = 90.0f;
    e.life0 = 0.30f; e.life1 = 0.42f;
    e.size0 = 9.0f; e.size1 = 1.0f;
    e.col0[0] = 0.35f; e.col0[1] = 0.95f; e.col0[2] = 1.0f; e.col0[3] = 0.85f;
    e.col1[0] = 0.25f; e.col1[1] = 0.45f; e.col1[2] = 1.0f; e.col1[3] = 0.0f;
    e.drag = 2.5f;
    e.maxLive = 220;
    emisorEstela = RLPT_AddEmitter(&e);
    RLPT_Emitter c = { 0 };
    c.rate = 0.0f;
    c.burst = 26;
    c.life0 = 0.22f; c.life1 = 0.45f;
    c.size0 = 7.0f; c.size1 = 1.0f;
    c.col0[0] = 1.0f; c.col0[1] = 0.45f; c.col0[2] = 0.95f; c.col0[3] = 0.95f;
    c.col1[0] = 1.0f; c.col1[1] = 0.85f; c.col1[2] = 0.35f; c.col1[3] = 0.0f;
    c.speed = 260.0f; c.speedJitter = 140.0f; c.spread = 3.1416f;
    c.drag = 4.0f;
    c.maxLive = 120;
    emisorChispas = RLPT_AddEmitter(&c);

    declarar_hooks();
    declarar_camera();
    declarar_postfx();
    declarar_audio();
    declarar_textures();

    RL_AI_Init((uint32_t)seed + 1);
    RL_AI_AgentCfg ai = { 0 };
    ai.pos[0] = FIELD_W - PADDLE_X; ai.pos[1] = FIELD_H * 0.5f;
    ai.maxSpeed = 300.0f; ai.turnRate = 2.5f; ai.arriveRadius = 30.0f;
    ai.seeRange = 3000.0f; ai.seeFovDeg = 180.0f; ai.panicRange = 0.0f;
    ai.wanderAmp = 0.04f; ai.wanderFreq = 0.55f;
    ai.seekEnabled = true; ai.plane = RL_AI_PLANE_2D;
    agenteAI = RL_AI_AddAgent(&ai);
    PONG_applyLevelAI();

    RLPG_Seed(&rngServe, seed * 2654435761ull + 11);
    RLPG_Stream(&rngPower, seed, 9);
    RLPG_Stream(&rngAI, seed, 12);
    /* feedback 4: el primer saque de la partida es al azar */
    P.sacaSide = RLPG_NextRange(&rngServe, 0, 1);

    GPConfig pc = { 0 };
    pc.gravityY = 0.0f;
    pc.iterations = 8;
    pc.maxSubsteps = 8;
    physics = GP_WorldNew(&pc);
    GPBodyDesc bd = { 0 };
    bd.shape = GP_SHAPE_CIRCLE; bd.type = GP_DYNAMIC;
    bd.x = FIELD_W * 0.5f; bd.y = FIELD_H * 0.5f;
    bd.hx = BALL_R; bd.mass = 1.0f; bd.restitution = 1.0f; bd.friction = 0.0f;
    bd.layer = 1; bd.mask = 1;
    ballBody = GP_AddBody(physics, &bd);
    bd.shape = GP_SHAPE_BOX; bd.type = GP_STATIC;
    bd.x = PADDLE_X; bd.y = FIELD_H * 0.5f; bd.hx = PADDLE_W * 0.5f; bd.hy = PADDLE_H * 0.5f;
    left_paddle_body = GP_AddBody(physics, &bd);
    bd.x = FIELD_W - PADDLE_X;
    right_paddle_body = GP_AddBody(physics, &bd);
    bd.x = FIELD_W * 0.5f; bd.y = -40.0f; bd.hx = FIELD_W; bd.hy = 40.0f;
    GP_AddBody(physics, &bd);
    bd.y = FIELD_H + 40.0f;
    GP_AddBody(physics, &bd);

    /* walls y obstaculos NO tienen cuerpos fisicos: colisiones manuales
     * en logica_jugando(). GP_RemoveBody hace swap-remove que invalida
     * punteros, y exW/eyW (AABB broadphase) se calculan una vez en AddBody. */
    for (int i = 0; i < PONG_MAX_WALLS; i++) wallBody[i] = NULL;
    for (int i = 0; i < PONG_MAX_OBS; i++) obs[i].body = NULL;

    RLR3_Init((uint32_t)seed + 3);

    PONG_FreshMatch();
    P.state = PONG_MENU;    /* la demo decide saltarlo (PONG_AUTO) */
    inputGrace = 0.45f;      /* el clic de foco no arranca un partido */
}

/* ------------------------------------------------------------------ */
/* frame                                                               */
/* ------------------------------------------------------------------ */

static void normalizar_ball(void)
{
    float m = sqrtf(ballBody->vx * ballBody->vx + ballBody->vy * ballBody->vy);
    if (m < 1e-4f) return;
    /* mínimo horizontal: si la bola quedó casi vertical (rebote degenerado
     * ~90°), se recupera la componente X y se renormaliza al módulo */
    float minVx = P.ball.speed * BALL_VX_MIN;
    if (fabsf(ballBody->vx) < minVx)
        ballBody->vx = ballBody->vx >= 0.0f ? minVx : -minVx;
    m = sqrtf(ballBody->vx * ballBody->vx + ballBody->vy * ballBody->vy);
    ballBody->vx = ballBody->vx / m * P.ball.speed;
    ballBody->vy = ballBody->vy / m * P.ball.speed;
}

static void hooks_feed(void)
{
    GHTransform t;
    t.scale.x = t.scale.y = t.scale.z = 1.0f;
    t.rot = GH_QuatFromZRot(atan2f(ballBody->vy, ballBody->vx));
    t.pos.x = ballBody->x; t.pos.y = ballBody->y; t.pos.z = 0.0f;
    GH_SetHostTransform(hostBall, &t);
    t.rot = GH_QuatFromZRot(0.0f);
    t.pos.x = P.left.x; t.pos.y = P.left.y;
    GH_SetHostTransform(hostLeft, &t);
    t.pos.x = P.right.x; t.pos.y = P.right.y;
    GH_SetHostTransform(hostRight, &t);
}

static void move_paddle(PongPaddle* p, GPBody* b, float dy, float dt)
{
    float mitad = p->h * 0.5f;
    float before = p->y;
    p->y += dy;
    if (p->y < mitad) p->y = mitad;
    if (p->y > FIELD_H - mitad) p->y = FIELD_H - mitad;
    /* la pala NUNCA cruza la bola entre frames: si se la salta, el solver
     * invierte la normal de contacto y la expulsa por el otro lado.
     * PERO si la bola YA esta en contacto (solapada con la pala), el
     * clamp la patea: la pala "se teletransporta" al borde de la bola.
     * En contacto manda el solver (la rebota); el guard es solo para
     * aproximaciones sin contacto. */
    if (fabsf(ballBody->x - p->x) < p->w * 0.5f + ballBody->hx + 4.0f &&
        fabsf(ballBody->y - before) >= mitad + ballBody->hy) {
        float margen = mitad + ballBody->hx + 2.0f;
        float d0 = ballBody->y - before, d1 = ballBody->y - p->y;
        if (d0 > 0.0f && d1 < 0.0f) p->y = ballBody->y - margen;
        else if (d0 < 0.0f && d1 > 0.0f) p->y = ballBody->y + margen;
        if (p->y < mitad) p->y = mitad;
        if (p->y > FIELD_H - mitad) p->y = FIELD_H - mitad;
    }
    if (dt > 1e-5f) p->vy = (p->y - before) / dt;
    b->y = p->y;
    b->hy = p->h * 0.5f;
    b->vy = p->vy;
}

static void grow_apply(PongPaddle* p, GPBody* b)
{
    if (p->h > PADDLE_H * 1.5f) return;   /* ya creció */
    float nh = PADDLE_H * 1.6f;
    p->h = nh;
    b->hy = nh * 0.5f;
    /* Si la bola quedo dentro del area nueva (los extremos agrandados),
     * la empujamos suavemente hacia el borde mas cercano. La version
     * anterior diferia el crecimiento, lo que permitia que la bola
     * atravesara la pala agrandada a alta velocidad. */
    float dx = fabsf(ballBody->x - p->x);
    float dy = fabsf(ballBody->y - p->y);
    if (dx < p->w * 0.5f + ballBody->hx && dy < nh * 0.5f + ballBody->hx) {
        float dist_top = ballBody->y - (p->y - nh * 0.5f);
        float dist_bottom = (p->y + nh * 0.5f) - ballBody->y;
        if (dist_top < dist_bottom)
            ballBody->y = p->y - nh * 0.5f - ballBody->hx - 1.0f;
        else
            ballBody->y = p->y + nh * 0.5f + ballBody->hx + 1.0f;
        if (ballBody->y < ballBody->hx) ballBody->y = ballBody->hx;
        if (ballBody->y > FIELD_H - ballBody->hx) ballBody->y = FIELD_H - ballBody->hx;
    }
}

static void powerup_spawn(void)
{
    P.power.kind = (PongPowerup)RLPG_NextRange(&rngPower, 1, 3);
    P.power.x = FIELD_W * 0.5f + (float)RLPG_NextRange(&rngPower, -160, 160);
    P.power.y = 130.0f + (float)RLPG_NextRange(&rngPower, 0, 540);
    P.power.health = 9.0f;
    P.power.alive = true;
    P.power.phase = 0.0f;
    impactsPaddleDesdePower = 0;
    GEV_Emit("powerup.nace", fx_reservar(P.power.x, P.power.y, -1, (int)P.power.kind), 0);
}

static void powerup_apply(PongPowerup kind)
{
    if (kind == PONG_PW_GROW) {
        if (P.last_hit == 0) { P.left.growT = 8.0f; grow_apply(&P.left, left_paddle_body); }
        else { P.right.growT = 8.0f; grow_apply(&P.right, right_paddle_body); }
    } else if (kind == PONG_PW_FAST) {
        P.fastT = 8.0f;
        P.ball.speed *= 1.35f;
        if (P.ball.speed > 1200.0f) P.ball.speed = 1200.0f;
        normalizar_ball();
    } else if (kind == PONG_PW_CURVE) {
        P.curveT = 6.0f;
    }
}

static void detect_events(float dt)
{
    coolWall -= dt; coolPaddle -= dt;
    if (prevVy * ballBody->vy < 0.0f && coolWall <= 0.0f) {
        GEV_Emit("bola.muro", fx_reservar(ballBody->x, ballBody->y, -1, 0), 0);
        coolWall = 0.08f;
    }
    if (prevVx * ballBody->vx < 0.0f && coolPaddle <= 0.0f) {
        /* ¿rebote contra un obstaculo? no cuenta como golpe de pala */
        bool inObst = false;
        for (int i = 0; i < PONG_MAX_OBS; i++) {
            if (obs[i].state != PONG_OBS_ALIVE) continue;
            if (fabsf(ballBody->x - obs[i].x) < obs[i].w * 0.5f + BALL_R + 14.0f &&
                fabsf(ballBody->y - obs[i].y) < obs[i].h * 0.5f + BALL_R + 14.0f) {
                inObst = true;
                break;
            }
        }
        if (inObst) {
            GEV_Emit("bola.muro", fx_reservar(ballBody->x, ballBody->y, -1, 0), 0);
        } else {
        int side = ballBody->vx > 0.0f ? 0 : 1;
        P.last_hit = side;
        P.rally++;
        if (P.rally > P.maxRally) {
            P.maxRally = P.rally;
            GSv_SetInt("record.rally", P.maxRally);
        }
        P.ball.speed *= 1.045f;
        if (P.ball.speed > 1000.0f) P.ball.speed = 1000.0f;
        normalizar_ball();
        /* mecanica clasica del Pong: el angulo de salida depende del punto
         * de impacto en la pala (+ algo de "ingles" por su velocidad) */
        {
            const PongPaddle* pal = side == 0 ? &P.left : &P.right;
            float off = (ballBody->y - pal->y) / (pal->h * 0.5f);
            if (off > 1.0f) off = 1.0f;
            if (off < -1.0f) off = -1.0f;
            off += pal->vy / VEL_PADDLE * 0.20f;
            if (off > 1.15f) off = 1.15f;
            if (off < -1.15f) off = -1.15f;
            ballBody->vy = off * P.ball.speed * 0.72f;
            normalizar_ball();
            /* bola curva: el golpe define la curva segun el punto de
             * impacto (arriba = curva hacia arriba, abajo = hacia abajo) */
            if (P.curveT > 0.0f)
                curveForce = off * 260.0f;
        }
        impactsPaddleDesdePower++;
        if (impactsPaddleDesdePower >= 4 && !P.power.alive) powerup_spawn();
        GEV_Emit("bola.pala", fx_reservar(ballBody->x, ballBody->y, side, 0), 0);
        }
        coolPaddle = 0.08f;
    }
    prevVx = ballBody->vx;
    prevVy = ballBody->vy;
}

/* control del jugador (izq): teclado W/S o arrastre del puntero (prioritario) */
static void control_player(float dt)
{
    float dir = GI_Value("abajo") - GI_Value("arriba");
    float target_speed = dir * VEL_PADDLE;
    if (P.dragActive) {
        float d = P.dragY - P.left.y;
        if (d > VEL_PADDLE) d = VEL_PADDLE;
        if (d < -VEL_PADDLE) d = -VEL_PADDLE;
        target_speed = d * 12.0f;
        if (target_speed > VEL_PADDLE) target_speed = VEL_PADDLE;
        if (target_speed < -VEL_PADDLE) target_speed = -VEL_PADDLE;
    }
    float suave = 1.0f - expf(-14.0f * dt);
    P.left.vy += (target_speed - P.left.vy) * suave;
    move_paddle(&P.left, left_paddle_body, P.left.vy * dt, dt);
}

void PONG_Arrastrar(float worldY, bool active)
{
    P.dragY = worldY;
    P.dragActive = active;
}

/* colision manual circulo vs AABB: walls y obstaculos no tienen cuerpos
 * fisicos (GP_RemoveBody swap-remove invalida punteros, exW/eyW se cachean
 * en AddBody). Resuelve circulo-AABB: punto mas cercano, push-out, reflect. */
static void collide_ball_aabb(float cx, float cy, float hw, float hh)
{
    float px = ballBody->x, py = ballBody->y, r = ballBody->hx;
    float closestX = px < cx - hw ? cx - hw : (px > cx + hw ? cx + hw : px);
    float closestY = py < cy - hh ? cy - hh : (py > cy + hh ? cy + hh : py);
    float dx = px - closestX, dy = py - closestY;
    float dist2 = dx * dx + dy * dy;
    if (dist2 >= r * r) return;   /* sin colision */
    float dist = sqrtf(dist2);
    float nx, ny;
    if (dist < 1e-6f) {
        /* centro dentro del AABB: empujar por el eje mas cercano */
        float dl = px - (cx - hw), dr = (cx + hw) - px;
        float dt_ = py - (cy - hh), db = (cy + hh) - py;
        float m = fminf(fminf(dl, dr), fminf(dt_, db));
        if (m == dl) { nx = -1; ny = 0; }
        else if (m == dr) { nx = 1; ny = 0; }
        else if (m == dt_) { nx = 0; ny = -1; }
        else { nx = 0; ny = 1; }
        ballBody->x = closestX + nx * (r + 0.5f);
        ballBody->y = closestY + ny * (r + 0.5f);
    } else {
        nx = dx / dist; ny = dy / dist;
        ballBody->x = closestX + nx * r;
        ballBody->y = closestY + ny * r;
    }
    /* reflect velocity si va hacia la superficie */
    float vn = ballBody->vx * nx + ballBody->vy * ny;
    if (vn < 0.0f) {
        ballBody->vx -= 2.0f * vn * nx;
        ballBody->vy -= 2.0f * vn * ny;
    }
}

static void collide_ball_world(void)
{
    for (int i = 0; i < wallsN; i++) {
        collide_ball_aabb(walls[i].x, walls[i].y, walls[i].w * 0.5f, walls[i].h * 0.5f);
    }
    for (int i = 0; i < PONG_MAX_OBS; i++) {
        if (obs[i].state != PONG_OBS_ALIVE) continue;
        collide_ball_aabb(obs[i].x, obs[i].y, obs[i].w * 0.5f, obs[i].h * 0.5f);
    }
}

static void logica_jugando(float dt)
{
    /* palas: jugador (izq) e IA (der) */
    control_player(dt);

    if (agenteAI >= 0) {
        /* IA por INTERCEPTACIÓN PREDICTIVA (feedback 1): proyecta la bola con
         * reflexiones en muros hasta el carril de la pala. El error se tira
         * UNA vez por pase (hysteresis): mientras la bola viene, el objetivo
         * no se re-sortea a menos que se mueva más que la zona muerta — eso
         * mata la oscilación "tapa bien y se aparta en el momento justo". */
        static float aiObjY = 0.0f, aiRetarget = 0.0f;
        static bool aiPaseValid = false;
        int level = (int)GC_GetInt(cfgAiLevel, 1);
        static const float error[3] = { 160.0f, 60.0f, 14.0f };
        static const float reacc[3] = { 0.38f, 0.20f, 0.07f };
        static const float dead[3] = { 70.0f, 42.0f, 18.0f };
        float err = error[level], re = reacc[level], mu = dead[level];
        if (aiGenOn) {
            err = aiGen[level * 6 + 2];
            re  = aiGen[level * 6 + 3];
            mu  = aiGen[level * 6 + 4];
        }
        float ty;
        if (ballBody->vx > 60.0f) {
            float t = (P.right.x - ballBody->x) / ballBody->vx;
            float py = ballBody->y + ballBody->vy * t;
            float per = FIELD_H - 2.0f * BALL_R;
            py -= BALL_R;
            py = fmodf(py, 2.0f * per);
            if (py < 0.0f) py += 2.0f * per;
            if (py > per) py = 2.0f * per - py;
            py += BALL_R;
            aiRetarget -= dt;
            if (!aiPaseValid || fabsf(py - aiObjY) > mu ||
                aiRetarget <= 0.0f) {
                /* error proporcional a distancia y velocidad de la bola */
                float dist = fabsf(py - P.right.y);
                if (dist > 1200.0f) dist = 1200.0f;
                float esc = 0.4f + 0.6f * dist / 1200.0f;
                float velEsc = P.ball.speed / 420.0f;
                if (velEsc < 0.7f) velEsc = 0.7f;
                if (velEsc > 1.5f) velEsc = 1.5f;
                aiObjY = py + (RLPG_NextFloat(&rngAI) * 2.0f - 1.0f) *
                               err * esc * velEsc;
                aiPaseValid = true;
                aiRetarget = re;
            }
            ty = aiObjY;
        } else {
            /* la bola se aleja: volver al centro con deriva lenta */
            aiPaseValid = false;
            ty = FIELD_H * 0.5f;
        }
        const float ai_target[3] = { P.right.x, ty, 0.0f };
        RL_AI_SetTarget(agenteAI, ai_target);
        RL_AI_Tick(dt);
        const float* posAI = RL_AI_GetPos(agenteAI);
        float before = P.right.y;
        move_paddle(&P.right, right_paddle_body, posAI[1] - before, dt);
    }

    /* powerups */
    if (P.power.alive) {
        P.power.health -= dt;
        P.power.phase += dt;
        if (P.power.health <= 0.0f) P.power.alive = false;
        else {
            float dx = ballBody->x - P.power.x, dy2 = ballBody->y - P.power.y;
            if (dx * dx + dy2 * dy2 < (BALL_R + 26.0f) * (BALL_R + 26.0f)) {
                PongPowerup kind = P.power.kind;
                P.power.alive = false;
                powerup_apply(kind);
                GEV_Emit("powerup.tomado",
                         fx_reservar(P.power.x, P.power.y, P.last_hit, (int)kind), 0);
            }
        }
    }

    /* física: paso fijo determinista */
    /* guardar posiciones previas para interpolacion de render */
    P.ball.px = P.ball.x; P.ball.py = P.ball.y;
    P.left.px = P.left.x; P.left.py = P.left.y;
    P.right.px = P.right.x; P.right.py = P.right.y;
    {
        RLT_SCOPE(zf, "tick.fisica");
        GP_Step(physics, dt);
        RLT_ENDZ(zf);
    }
    collide_ball_world();   /* walls/obstaculos: colision manual */
    P.ball.x = ballBody->x; P.ball.y = ballBody->y;
    P.ball.vx = ballBody->vx; P.ball.vy = ballBody->vy;
    normalizar_ball();     /* anti-rebote degenerado ~90°, también tras muros */

    P.clock += dt;
    walls_tick();
    portals_tick(dt);

    if (P.curveT > 0.0f) {
        P.curveT -= dt;
        ballBody->vy += curveForce * dt;
    } else {
        curveForce = 0.0f;
    }
    if (P.fastT > 0.0f) P.fastT -= dt;

    detect_events(dt);
    obstacle_tick(dt);

    /* crecimiento de pala: expira, y mientras esté vigente se reintenta si
     * quedó diferido por tener la bola encima */
    if (P.left.growT > 0.0f) {
        P.left.growT -= dt;
        if (P.left.h <= PADDLE_H * 1.5f) grow_apply(&P.left, left_paddle_body);
        if (P.left.growT <= 0.0f) { P.left.h = PADDLE_H; left_paddle_body->hy = PADDLE_H * 0.5f; }
    }
    if (P.right.growT > 0.0f) {
        P.right.growT -= dt;
        if (P.right.h <= PADDLE_H * 1.5f) grow_apply(&P.right, right_paddle_body);
        if (P.right.growT <= 0.0f) { P.right.h = PADDLE_H; right_paddle_body->hy = PADDLE_H * 0.5f; }
    }

    /* gol: la bola salió por un lateral. Saca el perdedor del punto
     * (feedback 4): la bola nace junto a su pala y viaja hacia el rival. */
    if (ballBody->x < 6.0f || ballBody->x > FIELD_W - 6.0f) {
        int side = ballBody->x < 300.0f ? 1 : 0;
        P.sacaSide = 1 - side;
        sacaDir = P.sacaSide == 0 ? 1.0f : -1.0f;
        ballBody->x = FIELD_W * 0.5f; ballBody->y = FIELD_H * 0.5f;
        ballBody->vx = ballBody->vy = 0.0f;
        P.ball.speed = (float)GC_GetFloat(cfgVel, 420.0);
        P.state = PONG_SACANDO;
        P.sacaT = 1.0f;
        remove_all_obstacles();   /* el timer NO se reinicia: el obstaculo
                                     * vuelve cuando toque, aunque se anote */
        portalArmed = true;         /* tras un gol, el portal vuelve a armar */
        GEV_Emit("punto", fx_reservar(FIELD_W * 0.5f, FIELD_H * 0.5f, side, 0), 0);
    }
}

static void logica_sacando(float dt)
{
    control_player(dt);
    if (agenteAI >= 0) {
        const float center[3] = { FIELD_W * 0.5f, FIELD_H * 0.5f, 0.0f };
        RL_AI_SetTarget(agenteAI, center);
        RL_AI_Tick(dt);
        const float* posAI = RL_AI_GetPos(agenteAI);
        move_paddle(&P.right, right_paddle_body, posAI[1] - P.right.y, dt);
    }
    P.ball.x = P.sacaSide == 0 ? FIELD_W * 0.5f - 180.0f : FIELD_W * 0.5f + 180.0f;
    P.ball.y = FIELD_H * 0.5f;
    ballBody->x = P.ball.x; ballBody->y = P.ball.y;   /* el cuerpo sigue al saque */
    P.sacaT -= dt;
    if (P.sacaT <= 0.0f || GI_Pressed("lanzar")) {
        sacaDir = P.sacaSide == 0 ? 1.0f : -1.0f;   /* siempre desde P.sacaLado */
        float ang = ((float)RLPG_NextFloat(&rngServe) - 0.5f) * 1.0f;
        ballBody->vx = cosf(ang) * P.ball.speed * sacaDir;
        ballBody->vy = sinf(ang) * P.ball.speed;
        prevVx = ballBody->vx; prevVy = ballBody->vy;
        P.state = PONG_JUGANDO;
    }
}

static void gui_menu(float dt)
{
    bool inMenu = P.state == PONG_PAUSE || P.state == PONG_FIN || P.state == PONG_MENU;
    GUI_SetVisible(GUI_Id("menu.panel"), inMenu);
    GUI_Resolve(P.viewportW, P.viewportH);
    GUI_Tick(dt);
    if (inMenu) {
        if (P.state == PONG_MENU) {
            if (inputGrace <= 0.0f &&
                (GUI_Clicked("menu.reanudar") || GI_Pressed("lanzar")))
                PONG_FreshMatch();
        } else if (GUI_Clicked("menu.reanudar")) {
            P.state = P.sacaT > 0.0f ? PONG_SACANDO : PONG_JUGANDO;
        }
        if (GUI_Clicked("menu.modo")) {
            PONG_SetMode(P.mode == PONG_MODE_CHAOS ? PONG_MODE_CLASSIC : PONG_MODE_CHAOS);
        }
        if (GUI_Clicked("menu.ianivel")) {
            int n = (int)GC_GetInt(cfgAiLevel, 1) + 1;
            if (n > 2) n = 0;
            GC_SetInt(cfgAiLevel, n);
            PONG_applyLevelAI();
            cfg_save();
        }
        if (GUI_Clicked("menu.salir")) P.exit = true;
    }
}

void PONG_Update(float dt)
{
    if (dt <= 0.0f) dt = 1.0f / 60.0f;
    if (bindsPending) bind_keyboard();
    RLT_FrameBegin();

    /* teclas globales */
    if (GI_Pressed("pausa")) {
        if (P.state == PONG_PAUSE)
            P.state = P.sacaT > 0.0f ? PONG_SACANDO : PONG_JUGANDO;
        else if (P.state == PONG_SACANDO || P.state == PONG_JUGANDO)
            P.state = PONG_PAUSE;
    }
    if (inputGrace > 0.0f) inputGrace -= dt;
    if (GI_Pressed("fx"))
        GC_SetBool(cfgFxOn, !GC_GetBool(cfgFxOn, false));
    if (GI_Pressed("reiniciar") && P.state != PONG_MENU) PONG_FreshMatch();

    gui_menu(dt);

    if (P.bannerT > 0.0f) P.bannerT -= dt;
    if (P.cineT > 0.0f) {
        /* feedback 6 (3D): replay de punto — la cámara se inclina y gira
         * 360° con una toma orbital; al terminar vuelve a la cenital */
        if (P.demo3d) {
            RLC_Orbit o = { 0 };
            o.target[0] = 0.0f; o.target[1] = 0.4f; o.target[2] = 0.0f;
            o.radius = 13.0f;
            o.elevationDeg = 34.0f;
            o.azimuthDeg = (1.4f - P.cineT) / 1.4f * 360.0f;
            o.fov = 50.0f;
            RLC_SetOrbitShot("replay", &o);
        }
        P.cineT -= dt;
        if (P.cineT <= 0.0f && shotCine >= 0 && shotGame >= 0)
            RLC_Go(shotGame, 0.7f);
    }

    /* feedback admin (3D): durante la cinemática del replay el partido está
     * CONGELADO (ni saque ni física): la animación de punto manda y al
     * terminar continúa el juego en su estado (saca el perdedor) */
    bool inCine = P.demo3d && P.cineT > 0.0f;
    if (!inCine) {
        if (P.state == PONG_SACANDO) {
            RLT_SCOPE(zs, "tick.saque");
            logica_sacando(dt);
            RLT_ENDZ(zs);
        } else if (P.state == PONG_JUGANDO) {
            logica_jugando(dt);
        }
    }

    /* hooks -> estela anclada a la bola */
    {
        RLT_SCOPE(zg, "tick.hooks");
        hooks_feed();
        GH_Resolve(dt);
        RLT_ENDZ(zg);
    }
    if (trail_voice >= 0) {
        const GHTransform* tw = GH_GetAttachWorld(trail_voice);
        if (tw) {
            float p3[3] = { tw->pos.x, tw->pos.y, 0.0f };
            RLPT_SetEmitterPos(emisorEstela, p3);
        }
    }

    /* despacho de eventos en el punto fijo del frame */
    GEV_Tick(dt * 1000.0f);

    {
        RLT_SCOPE(zp, "tick.particulas");
        RLPT_Tick(dt);
        RL_TEX_AnimTick(dt);
        RLT_ENDZ(zp);
    }

    RLC_Tick(dt);
    RLA_Tick(dt);

    {
        RLT_SCOPE(zs2, "tick.guardado");
        GSv_Tick(dt);
        RLT_ENDZ(zs2);
    }

    RLT_Gauge("particulas.vivas", RLPT_LiveCount());
    RLT_Gauge("rally", P.rally);
    RLT_FrameEnd();
}

void PONG_Shutdown(void)
{
    cfg_save();
    GSv_Commit();
    RL_TEX_Shutdown();
    RLR3_Shutdown();
    GH_Shutdown();
    RL_AI_Shutdown();
    RLPT_Shutdown();
    RLA_Shutdown();
    RLP_Shutdown();
    RLC_Shutdown();
    GUI_Shutdown();
    GEV_Shutdown();
    GC_Shutdown();
    GSv_Shutdown();
    GI_Shutdown();
    RLT_Shutdown();
    if (physics) { GP_WorldFree(physics); physics = NULL; }
}
