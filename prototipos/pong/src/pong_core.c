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
#include "rltx.h"
#include "ganchos.h"
#include "rlia.h"
#include "rlpg.h"
#include "rlr3.h"

Pong P;

#define CAMPO_W PONG_CAMPO_W
#define CAMPO_H PONG_CAMPO_H
#define PALA_W 22.0f
#define PALA_H 120.0f
#define PALA_X 70.0f
#define BOLA_R 11.0f
#define PUNTOS_GANAR 7
#define VEL_PALA 560.0f
#define BOLA_VX_MIN 0.20f      /* fracción mínima de velocidad horizontal:
                                * mata el rebote degenerado ~90° (feedback 2) */

static GPWorld* fisica;
static int emisorEstela = -1, emisorChispas = -1;
static int agenteIA = -1;
static int vozEstela = -1, anclaCola = -1, anclaMorroI = -1, anclaMorroD = -1;
static int hostBola = -1, hostIzq = -1, hostDer = -1;
static int shotJuego = -1, shotCine = -1;
/* gracia de input tras PONG_Init: el clic con el que se enfoca la ventana
 * cae dentro y el menu lo toma como JUGAR (partido fantasma al abrir) */
static float inputGrace = 0.0f;
static int texLogo = -1, decalLogo = -1;
static int confFxOn = -1, confFxInt = -1, confIaNivel = -1, confVol = -1;
static int confVel = -1, confCal = -1, confIdioma = -1, confModo = -1;
static int accArriba = -1, accAbajo = -1, accPausa = -1, accLanzar = -1;
static int accFx = -1, accReset = -1;
static PongSonidoFn sonidoHook;
static PongNotaFn notaHook;
static RLPG_Rng rngSaque, rngPower, rngIA;
static GPBody* bolaBody;
static GPBody* palaIzqBody;
static GPBody* palaDerBody;
static float prevVx, prevVy, coolMuro, coolPala;
static float sacaDir = 1.0f;
static int golpesPalaDesdePower;

/* --- estadio variable (feedback 7/9/10) -------------------------------- */
typedef struct {
    PongObstEstado estado;
    float x, y, w, h, t, aviso, fase;
    GPBody* body;
} PongObs;
static PongObs obs[PONG_MAX_OBS];
typedef struct {           /* pared interior del set (AABB; 0 = fija) */
    float x, y, w, h;
    float baseY, oscAmp, oscFreq;
} PongMuroI;
static PongMuroI muros[PONG_MAX_MUROS];
static GPBody* muroBody[PONG_MAX_MUROS];
static int murosN;
typedef struct {
    int activo;
    float ax, ay, bx, by, r;
} PongPortalI;
static PongPortalI portales[PONG_MAX_PORTALES];
static int portalesN;

typedef struct { float x, y; int lado; int power; } PongFx;
static PongFx fxRing[4];
static int fxFecha;

static void PONG_aplicarNivelIA(void);
static void banner(const char* texto, float seg);
static void estadio_construir(void);
static void powerup_aplicar(PongPowerup tipo);
static void conf_guardar(void);

/* ------------------------------------------------------------------ */
static PongFx* fx_reservar(float x, float y, int lado, int power)
{
    PongFx* f = &fxRing[fxFecha++ & 3];
    f->x = x; f->y = y; f->lado = lado; f->power = power;
    return f;
}

static void fx_burst(const PongFx* f, int n)
{
    if (emisorChispas < 0) return;
    float pos[3] = { f->x, f->y, 0.0f };
    RLPT_SetEmitterPos(emisorChispas, pos);
    (void)n;
    RLPT_Burst(emisorChispas);
}

static void en_bola_muro(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.04f);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.55f, f->x, f->y, 0.0f);
        sonidoHook(voz, 1, f->x, f->y);
    }
}

static void en_bola_pala(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.07f);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 3, 0, 0.9f, f->x, f->y, 0.0f);
        sonidoHook(voz, 0, f->x, f->y);
    }
}

static void en_obstaculo_nace(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    banner("OBSTACULO EN EL CAMPO", 1.6f);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.9f, f->x, f->y, 0.0f);
        sonidoHook(voz, 5, f->x, f->y);
    }
}

static void banner(const char* texto, float seg)
{
    snprintf(P.banner, sizeof P.banner, "%s", texto);
    P.bannerT = seg;
}

static void estadio_construir(void);

static void en_punto(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.45f);
    if (shotCine >= 0) RLC_Go(shotCine, 0.5f);
    P.cineT = 1.4f;
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 2, 0, 0.95f, f->x, f->y, 0.0f);
        sonidoHook(voz, 2, f->x, f->y);
    }
    if (f->lado == 0) { P.puntosI++; banner("PUNTO IZQUIERDA", 1.4f); }
    else { P.puntosD++; banner("PUNTO DERECHA", 1.4f); }
    P.rally = 0;
    if (P.puntosI >= PUNTOS_GANAR || P.puntosD >= PUNTOS_GANAR) {
        GEV_Emit("partida.fin", fx_reservar(f->x, f->y, f->lado, 0), 0);
    } else {
        /* feedback admin r3: el estadio cambia en cada PUNTO anotado,
         * no en cada partida */
        P.setIdx = P.puntosI + P.puntosD;
        estadio_construir();
    }
}

static void en_power_nace(const GEVEvent* ev, void* ud)
{
    (void)ev; (void)ud;
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 0.8f, 0.0f, 0.0f, 0.0f);
        sonidoHook(voz, 3, 0.0f, 0.0f);
    }
}

static void en_power_tomado(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.25f);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 3, 0, 0.95f, f->x, f->y, 0.0f);
        sonidoHook(voz, 3, f->x, f->y);
    }
    static const char* const nombres[4] = { "", "PALA GIGANTE", "BOLA RAPIDA", "BOLA CON CURVA" };
    if (f->power >= 1 && f->power <= 3) banner(nombres[f->power], 1.6f);
}

static void en_partida_fin(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    P.estado = PONG_FIN;
    P.power.viva = false;
    RLC_Trauma(0.6f);
    if (f->lado == 0) {
        P.victoriasI++;
        banner("GANA IZQUIERDA - R reinicia", 60.0f);
    } else {
        P.victoriasD++;
        banner("GANA DERECHA - R reinicia", 60.0f);
    }
    P.sacaLado = 1 - f->lado;   /* feedback 4: el perdedor del set saca el próximo */
    GSv_SetInt("victorias.izq", P.victoriasI);
    GSv_SetInt("victorias.der", P.victoriasD);
    GSv_SetInt("record.rally", P.maxRally);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 4, 0, 1.0f, 640.0f, 400.0f, 0.0f);
        sonidoHook(voz, 4, 640.0f, 400.0f);
    }
}

static void en_portal(const GEVEvent* ev, void* ud)
{
    const PongFx* f = (const PongFx*)ev->payload;
    (void)ud;
    fx_burst(f, 0);
    RLC_Trauma(0.15f);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 1, 0, 0.85f, f->x, f->y, 0.0f);
        sonidoHook(voz, 6, f->x, f->y);
    }
}

/* ------------------------------------------------------------------ */
static void conf_guardar(void)
{
    uint8_t buf[256];
    uint32_t n = GC_DumpOverrides(buf, sizeof buf);
    if (n > 0) GSv_SetBytes("conf", buf, n);
}

static void en_conf_cambio(const char* nombre, void* ud)
{
    (void)ud;
    if (!strcmp(nombre, "postfx.activado")) {
        P.fxActivas = GC_GetBool(confFxOn, false);
        PONG_Nota(P.fxActivas ? "postfx ACTIVADO" : "postfx desactivado");
    } else if (!strcmp(nombre, "audio.volumen")) {
        RLA_SetBusVolume(RLA_BUS_MASTER, (float)GC_GetFloat(confVol, 0.8));
    } else if (!strcmp(nombre, "particulas.calidad")) {
        RLPT_SetQuality((int)GC_GetInt(confCal, 3));
    }
    conf_guardar();
}

static void declarar_gui(void)
{
    const GUIDef defs[] = {
        { "hud.marcador", -1, 0.30f, 0.03f, 0.70f, 0.12f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "hud.banner",   -1, 0.15f, 0.40f, 0.85f, 0.56f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "hud.ayuda",    -1, 0.01f, 0.945f, 0.99f, 0.995f, 0, 0, 0, 0, 0.0f, 0.5f },
        { "hud.ia",       -1, 0.012f, 0.03f, 0.22f, 0.10f, 0, 0, 0, 0, 0.0f, 0.5f },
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
    GUI_LocSet(GC_GetStr(confIdioma, "es"));
}

static void declarar_ganchos(void)
{
    GAConfig gc = { 0 };
    GA_Init(&gc);
    const GADef anclas[] = {
        { "bola", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.izq", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.der", -1, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "bola.cola", 0, { -BOLA_R - 2, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.izq.morro", 1, { PALA_W * 0.5f + 3, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } },
        { "pala.der.morro", 2, { -PALA_W * 0.5f - 3, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }
    };
    hostBola = GA_Define(&anclas[0]);
    hostIzq = GA_Define(&anclas[1]);
    hostDer = GA_Define(&anclas[2]);
    anclaCola = GA_Define(&anclas[3]);
    anclaMorroI = GA_Define(&anclas[4]);
    anclaMorroD = GA_Define(&anclas[5]);
    const GAAttachDef acoples[] = {
        { "estela", anclaCola, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GA_RIGID, 0, GA_SCALE_INHERIT },
        { "destello.izq", anclaMorroI, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GA_RIGID, 0, GA_SCALE_INHERIT },
        { "destello.der", anclaMorroD, { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 }, GA_RIGID, 0, GA_SCALE_INHERIT }
    };
    vozEstela = GA_Attach(&acoples[0]);
    GA_Attach(&acoples[1]);
    GA_Attach(&acoples[2]);
}

static void declarar_camara(void)
{
    RLC_Init();
    if (!P.demo3d) {
        shotJuego = RLC_AddShot2D("juego", CAMPO_W * 0.5f, CAMPO_H * 0.5f, 1.0f, 0.0f);
        shotCine = RLC_AddShot2D("cine", CAMPO_W * 0.5f, CAMPO_H * 0.5f, 1.22f, 0.0f);
        RLC_SetHandheld(shotJuego, 0.30f, 0.8f);
    } else {
        /* feedback 6: toma de juego CENITAL (desde arriba), recta y quieta;
         * el replay del punto (inclinación + giro 360°) lo arma la demo 3D
         * con una toma orbital de camera mientras dura el hito */
        const float p0[3] = { 0.0f, 15.5f, 0.35f }, t0[3] = { 0.0f, 0.0f, 0.0f };
        shotJuego = RLC_AddShot3D("toma", p0, t0, 50.0f);
        shotCine = RLC_AddShot3D("cenital", p0, t0, 50.0f);
        RLC_SetHandheld(shotCine, 0.10f, 0.7f);
    }
    RLC_SetShake(1.8f, 14.0f, 2.4f);
    RLC_Go(shotJuego, 0.0f);
}

static void declarar_postfx(void)
{
    RLP_Init();
    int scan = RLP_Add(RLP_SCANLINE, 0.30f, RLP_PRI_MID);
    int vin = RLP_Add(RLP_VIGNETTE, 0.40f, RLP_PRI_MID);
    int cua = RLP_Add(RLP_QUANTIZE, 0.18f, RLP_PRI_LOW);
    float k = (float)GC_GetFloat(confFxInt, 0.6);
    RLP_SetIntensity(scan, 0.30f * k);
    RLP_SetIntensity(vin, 0.45f * k);
    RLP_SetIntensity(cua, 0.15f * k);
}

/* Bindings de teclado, perezosos: GI_Init RESETEA las fuentes conectadas,
 * asi que el consumidor puede conectar el teclado antes o despues de
 * PONG_Init; reintenta en cada Update hasta que "teclado" exista. */
static bool bindsPendientes = false;

static void bind_teclado(void)
{
    int teclado = GI_FindSource("teclado");
    if (teclado < 0) {
        bindsPendientes = true;
        return;
    }
    GI_Bind(accArriba, teclado, 87, false);   /* W */
    GI_Bind(accArriba, teclado, 265, false);  /* arriba */
    GI_Bind(accAbajo, teclado, 83, false);    /* S */
    GI_Bind(accAbajo, teclado, 264, false);   /* abajo */
    GI_Bind(accPausa, teclado, 80, false);    /* P */
    GI_Bind(accPausa, teclado, 256, false);   /* Esc */
    GI_Bind(accLanzar, teclado, 32, false);   /* espacio */
    GI_Bind(accFx, teclado, 70, false);       /* F */
    GI_Bind(accReset, teclado, 82, false);    /* R */
    bindsPendientes = false;
}

static void declarar_audio(void)
{
    RLA_Init(16);
    RLA_SetBusVolume(RLA_BUS_MASTER, (float)GC_GetFloat(confVol, 0.8));
    RLA_SetBusVolume(RLA_BUS_MUSIC, (float)GC_GetFloat(GC_Id("musica.volumen"), 0.55f));
    RLA_SetListener(CAMPO_W * 0.5f, 0.0f, 0.0f, RLA_DIM_2D);
    RLA_SetSpatial(900.0f, RLA_ROLL_LINEAR_CLAMPED, 0.15f);
    /* música: loop en el bus MUSIC (feedback 5); la demo ata el WAV a la voz */
    if (sonidoHook) {
        int vozMusica = RLA_Play(RLA_BUS_MUSIC, 0, 1, 0.9f);
        if (vozMusica >= 0) sonidoHook(vozMusica, 7, 0.0f, 0.0f);
    }
}

/* textura del logo: anillo de ruido fBm (procedural -> texturas) */
static void declarar_texturas(void)
{
    RLTX_Init((uint32_t)P.semilla + 2);
    static uint8_t px[64 * 64 * 4];
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            float dx = (float)x - 31.5f, dy = (float)y - 31.5f;
            float d = sqrtf(dx * dx + dy * dy) / 31.5f;
            float anillo = 1.0f - fabsf(d - 0.62f) * 4.5f;
            float ruido = RLPG_Fbm2(P.semilla + 77, (float)x * 0.14f, (float)y * 0.14f, 3, 0.5f);
            float a = anillo * (0.55f + 0.45f * ruido);
            if (a < 0.0f) a = 0.0f;
            uint8_t* q = &px[(y * 64 + x) * 4];
            q[0] = (uint8_t)(60 * a); q[1] = (uint8_t)(230 * a);
            q[2] = (uint8_t)(255 * a); q[3] = (uint8_t)(255 * a);
        }
    }
    texLogo = RLTX_AddTexture(px, 64, 64);
    RLTX_Decal d = { 0 };
    d.texId = texLogo;
    d.u = 0.5f; d.v = 0.5f; d.w = 0.16f; d.h = 0.26f;
    d.blend = RLTX_BLEND_ADD; d.layer = 1; d.visible = true;
    decalLogo = RLTX_AddDecal(&d);
    RLTX_Anim an = { 0 };
    an.decalId = decalLogo;
    an.a = d; an.b = d; an.b.rotDeg = 360.0f;
    an.duration = 26.0f; an.ease = RLTX_EASE_LINEAR; an.playing = true;
    RLTX_AddAnim(&an);
}

/* ------------------------------------------------------------------ */
void PONG_Nota(const char* linea)
{
    if (notaHook) notaHook(linea);
}

void PONG_SetSonidoHook(PongSonidoFn fn) { sonidoHook = fn; }

void PONG_SetNotaHook(PongNotaFn fn) { notaHook = fn; }

void PONG_SetViewport(float w, float h)
{
    P.viewportW = w;
    P.viewportH = h;
}

/* --- genoma IA (evolucion estilo antena ST5 de la NASA) -----------------
 * 6 genes por nivel: [0]=maxSpeed [1]=turnRate [2]=error [3]=reacc
 * [4]=muerto [5]=arriveRadius. Por defecto mandan las tablas horneadas;
 * el harness headless tools/evoluciona_ia.c evoluciona contra fitness
 * medido (tasa de devolucion objetivo) y fija otros valores. */
#define PONG_IA_GEN_N 18
static float iaGen[PONG_IA_GEN_N];
static int   iaGenOn = 0;

void PONG_SetIaGenoma(const float g[PONG_IA_GEN_N])
{
    if (!g) { iaGenOn = 0; return; }
    memcpy(iaGen, g, sizeof(iaGen));
    iaGenOn = 1;
}

static void PONG_aplicarNivelIA(void)
{
    if (agenteIA < 0) return;
    int nivel = (int)GC_GetInt(confIaNivel, 1);
    RLIA_AgentCfg ia = { 0 };
    ia.pos[0] = CAMPO_W - PALA_X; ia.pos[1] = CAMPO_H * 0.5f;
    static const float vel[3] = { 300.0f, 400.0f, 520.0f };
    static const float giro[3] = { 2.2f, 3.4f, 5.0f };
    static const float zigzag[3] = { 0.04f, 0.04f, 0.02f };
    float ms = vel[nivel], tr = giro[nivel], ar = 30.0f;
    if (iaGenOn) {
        ms = iaGen[nivel * 6 + 0];
        tr = iaGen[nivel * 6 + 1];
        ar = iaGen[nivel * 6 + 5];
    }
    ia.maxSpeed = ms; ia.turnRate = tr;
    ia.arriveRadius = ar;
    ia.seeRange = 3000.0f; ia.seeFovDeg = 180.0f; ia.panicRange = 0.0f;
    ia.wanderAmp = zigzag[nivel]; ia.wanderFreq = 0.55f;
    ia.seekEnabled = true; ia.plane = RLIA_PLANE_2D;
    RLIA_SetParams(agenteIA, &ia);
}

int PONG_ConfFxActivado(void) { return GC_GetBool(confFxOn, false); }
int PONG_ConfFxIntensidad(void) { return (int)(GC_GetFloat(confFxInt, 0.6) * 100.0); }
int PONG_ConfIaNivel(void) { return (int)GC_GetInt(confIaNivel, 1); }

/* --- obstaculos dinamicos (feedback 9): hasta 2 a la vez en CAOS -------- */
static int obsMaximo(void) { return P.modo == PONG_MODO_CAOS ? 2 : 1; }

static void obstaculo_quitar_todos(void)
{
    for (int i = 0; i < PONG_MAX_OBS; i++) {
        if (obs[i].body) { GP_RemoveBody(fisica, obs[i].body); obs[i].body = NULL; }
        obs[i].estado = PONG_OBS_NADA;
    }
}

static void obstaculo_nacer(void)
{
    int slot = -1;
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].estado == PONG_OBS_NADA) { slot = i; break; }
    if (slot < 0) return;
    PongObs* o = &obs[slot];
    const float mx = 380.0f, Mx = CAMPO_W - 380.0f;
    const float my = 150.0f, My = CAMPO_H - 150.0f;
    o->w = 40.0f;
    o->h = 110.0f + (float)RLPG_NextRange(&rngPower, 0, 80);
    o->x = mx + (float)RLPG_NextRange(&rngPower, 0, (int)(Mx - mx));
    o->y = my + (float)RLPG_NextRange(&rngPower, 0, (int)(My - my));
    o->t = 9.0f;
    o->aviso = 1.2f;
    o->fase = 0.0f;
    o->estado = PONG_OBS_AVISO;
}

static void obstaculo_tick(float dt)
{
    if (P.estado != PONG_JUGANDO) return;
    P.obsProximo -= dt;
    int vivas = 0;
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].estado != PONG_OBS_NADA) vivas++;
    if (P.obsProximo <= 0.0f && vivas < obsMaximo()) {
        obstaculo_nacer();
        P.obsProximo = 7.0f + (float)RLPG_NextRange(&rngPower, 0, 6);
    }
    for (int i = 0; i < PONG_MAX_OBS; i++) {
        PongObs* o = &obs[i];
        if (o->estado == PONG_OBS_NADA) continue;
        if (o->estado == PONG_OBS_AVISO) {
            o->aviso -= dt;
            o->fase = 1.0f - o->aviso / 1.2f;
            if (o->aviso <= 0.0f) {
                GPBodyDesc bd = { 0 };
                bd.shape = GP_SHAPE_BOX; bd.type = GP_STATIC;
                bd.x = o->x; bd.y = o->y;
                bd.hx = o->w * 0.5f; bd.hy = o->h * 0.5f;
                bd.restitution = 1.0f; bd.layer = 1; bd.mask = 1;
                o->body = GP_AddBody(fisica, &bd);
                o->estado = PONG_OBS_VIVA;
                o->fase = 0.0f;
                GEV_Emit("obstaculo.nace", fx_reservar(o->x, o->y, -1, 0), 0);
            }
            continue;
        }
        o->t -= dt;
        o->fase += dt * 3.0f;
        if (o->estado == PONG_OBS_VIVA && o->t <= 1.0f) {
            o->estado = PONG_OBS_MURIENDO;
            /* feedback admin r3: el parpadeo final NO colisiona; antes el
             * cuerpo seguia vivo y era una pared invisible */
            if (o->body) { GP_RemoveBody(fisica, o->body); o->body = NULL; }
        }
        if (o->t <= 0.0f) {
            if (o->body) { GP_RemoveBody(fisica, o->body); o->body = NULL; }
            o->estado = PONG_OBS_NADA;
        }
    }
}

/* --- estadio variable entre sets (feedback 7) + portales (8) ------------ */
static void muro_agregar(float x, float y, float w, float h,
                         float oscAmp, float oscFreq)
{
    if (murosN >= PONG_MAX_MUROS) return;
    PongMuroI* m = &muros[murosN];
    m->x = x; m->baseY = y; m->y = y; m->w = w; m->h = h;
    m->oscAmp = oscAmp; m->oscFreq = oscFreq;
    GPBodyDesc bd = { 0 };
    bd.shape = GP_SHAPE_BOX; bd.type = GP_STATIC;
    bd.x = m->x; bd.y = m->y;
    bd.hx = w * 0.5f; bd.hy = h * 0.5f;
    bd.restitution = 1.0f; bd.layer = 1; bd.mask = 1;
    muroBody[murosN] = GP_AddBody(fisica, &bd);
    murosN++;
}

static void portal_agregar(float ax, float ay, float bx, float by)
{
    if (portalesN >= PONG_MAX_PORTALES) return;
    PongPortalI* p = &portales[portalesN++];
    p->activo = 1;
    p->ax = ax; p->ay = ay; p->bx = bx; p->by = by; p->r = 34.0f;
}

/* Un estadio distinto por set (el primero siempre es el rectángulo normal).
 * Los muros evitan los carriles de las palas (x < 200 / x > W-200) y el
 * centro de saque (±90 px) para no encerrar la bola. */
static void estadio_construir(void)
{
    for (int i = 0; i < murosN; i++)
        if (muroBody[i]) { GP_RemoveBody(fisica, muroBody[i]); muroBody[i] = NULL; }
    murosN = 0;
    portalesN = 0;
    if (P.modo != PONG_MODO_CAOS) return;
    switch (P.setIdx % 4) {
        case 1: {   /* Z: barras horizontales cruzadas + diagonal escalonada */
            muro_agregar(CAMPO_W * 0.72f, 150.0f, 300.0f, 26.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.28f, CAMPO_H - 150.0f, 300.0f, 26.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.5f + 55.0f, CAMPO_H * 0.44f, 150.0f, 24.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.5f - 55.0f, CAMPO_H * 0.56f, 150.0f, 24.0f, 0, 0);
            portal_agregar(430.0f, CAMPO_H * 0.5f, CAMPO_W - 430.0f, CAMPO_H * 0.5f);
            break;
        }
        case 2: {   /* pilares desde los muros + pilar central oscilante */
            muro_agregar(CAMPO_W * 0.34f, 110.0f, 42.0f, 220.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.66f, CAMPO_H - 110.0f, 42.0f, 220.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.5f, CAMPO_H * 0.5f, 46.0f, 130.0f,
                         130.0f, 0.55f);
            portal_agregar(360.0f, 170.0f, CAMPO_W - 360.0f, CAMPO_H - 170.0f);
            break;
        }
        case 3: {   /* lados que cambian: muescas arriba/abajo + totems */
            muro_agregar(CAMPO_W * 0.5f, 84.0f, 260.0f, 24.0f, 0, 0);
            muro_agregar(CAMPO_W * 0.5f, CAMPO_H - 84.0f, 260.0f, 24.0f, 0, 0);
            muro_agregar(250.0f, CAMPO_H * 0.36f, 24.0f, 180.0f, 0, 0);
            muro_agregar(CAMPO_W - 250.0f, CAMPO_H * 0.64f, 24.0f, 180.0f, 0, 0);
            portal_agregar(CAMPO_W * 0.5f, 190.0f, CAMPO_W * 0.5f, CAMPO_H - 190.0f);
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

static void portales_tick(float dt)
{
    if (portalesN == 0) return;
    if (!portalArmed) {
        P.portalCool -= dt;
        float dx = bolaBody->x - portalExitX, dy = bolaBody->y - portalExitY;
        if (dx * dx + dy * dy >= portalArmDist * portalArmDist || P.portalCool <= 0.0f)
            portalArmed = true;
        if (!portalArmed) return;
    }
    for (int i = 0; i < portalesN; i++) {
        const PongPortalI* p = &portales[i];
        const float pares[2][2] = { { p->ax, p->ay }, { p->bx, p->by } };
        for (int e = 0; e < 2; e++) {
            float dx = bolaBody->x - pares[e][0];
            float dy = bolaBody->y - pares[e][1];
            if (dx * dx + dy * dy > p->r * p->r) continue;
            const float* sale = pares[1 - e];
            float m = sqrtf(bolaBody->vx * bolaBody->vx + bolaBody->vy * bolaBody->vy);
            if (m < 1e-4f) { bolaBody->vx = P.bola.velocidad; m = P.bola.velocidad; }
            bolaBody->x = sale[0] + bolaBody->vx / m * (p->r + 6.0f);
            bolaBody->y = sale[1] + bolaBody->vy / m * (p->r + 6.0f);
            if (bolaBody->y < BOLA_R) bolaBody->y = BOLA_R;
            if (bolaBody->y > CAMPO_H - BOLA_R) bolaBody->y = CAMPO_H - BOLA_R;
            portalArmed = false;
            portalExitX = bolaBody->x; portalExitY = bolaBody->y;
            float sx = pares[0][0] - pares[1][0], sy = pares[0][1] - pares[1][1];
            portalArmDist = sqrtf(sx * sx + sy * sy) + 2.0f * p->r + 12.0f;
            P.portalCool = 2.5f;
            prevVx = bolaBody->vx; prevVy = bolaBody->vy;
            GEV_Emit("portal", fx_reservar(sale[0], sale[1], -1, 0), 0);
            return;
        }
    }
}

/* oscilación del estadio (feedback 10): muros marcados se mueven en Y */
static void muros_tick(void)
{
    for (int i = 0; i < murosN; i++) {
        PongMuroI* m = &muros[i];
        if (m->oscAmp <= 0.0f) continue;
        float ny = m->baseY + sinf(P.reloj * m->oscFreq * 6.2831f) * m->oscAmp;
        /* feedback admin r3: el pilar oscilante no avanza SOBRE la bola
         * (una estatica que empuja expulsa la bola de golpe = rebote
         * fantasma). Espera a que la bola salga de su barrido. */
        if (bolaBody) {
            float dx = fabsf(bolaBody->x - m->x) - (m->w * 0.5f + P.bola.r);
            float dy = fabsf(bolaBody->y - ny) - (m->h * 0.5f + P.bola.r);
            if (dx < 0.0f && dy < 0.0f) continue;
        }
        m->y = ny;
        if (muroBody[i]) muroBody[i]->y = m->y;
    }
}

int PONG_Modo(void) { return (int)P.modo; }

void PONG_SetModo(int modo)
{
    if (modo < 0 || modo > 1) return;
    GC_SetInt(confModo, modo);
    P.modo = (PongModo)modo;   /* el estadio nuevo rige en la próxima partida */
    conf_guardar();
}

int PONG_MurosN(void) { return murosN; }

void PONG_Muro(int i, float* x, float* y, float* w, float* h)
{
    if (i < 0 || i >= murosN) return;
    if (x) *x = muros[i].x;
    if (y) *y = muros[i].y;
    if (w) *w = muros[i].w;
    if (h) *h = muros[i].h;
}

int PONG_ObstaculosN(void) { return PONG_MAX_OBS; }

int PONG_ObstaculoEstado(int i)
{
    if (i < 0 || i >= PONG_MAX_OBS) return PONG_OBS_NADA;
    return (int)obs[i].estado;
}

void PONG_ObstaculoN(int i, float* x, float* y, float* w, float* h, float* fase)
{
    if (i < 0 || i >= PONG_MAX_OBS) return;
    if (x) *x = obs[i].x;
    if (y) *y = obs[i].y;
    if (w) *w = obs[i].w;
    if (h) *h = obs[i].h;
    if (fase) *fase = obs[i].fase;
}

int PONG_PortalesN(void) { return portalesN; }

void PONG_Portal(int i, float* ax, float* ay, float* bx, float* by, float* r)
{
    if (i < 0 || i >= portalesN) return;
    if (ax) *ax = portales[i].ax;
    if (ay) *ay = portales[i].ay;
    if (bx) *bx = portales[i].bx;
    if (by) *by = portales[i].by;
    if (r) *r = portales[i].r;
}

/* --- inyección para el oráculo headless --------------------------------- */
void PONG_TestSacar(int lado)
{
    P.sacaLado = lado ? 1 : 0;
    P.estado = PONG_SACANDO;
    P.sacaT = 0.2f;
}

void PONG_TestInyectarBola(float x, float y, float vx, float vy)
{
    bolaBody->x = x; bolaBody->y = y;
    bolaBody->vx = vx; bolaBody->vy = vy;
    P.bola.x = x; P.bola.y = y;
    prevVx = vx; prevVy = vy;
}

void PONG_TestForzarPowerup(int tipo)
{
    if (tipo < 1 || tipo > 3) return;
    P.ultimoGolpe = 0;
    powerup_aplicar((PongPowerup)tipo);
}

void PONG_TestSet(int setIdx)
{
    /* el set se deriva de las victorias acumuladas en NuevaPartida */
    P.victoriasI = 0;
    P.victoriasD = setIdx;
}

void PONG_TestObstaculoMuriendo(void)
{
    /* oraculo r3: obstaculo que nace y entra directo a MURIENDO */
    obstaculo_nacer();
    for (int i = 0; i < PONG_MAX_OBS; i++)
        if (obs[i].estado == PONG_OBS_AVISO) { obs[i].aviso = 0.0f; obs[i].t = 0.5f; }
}

int PONG_Ancla(const char* nombre) { return GA_Id(nombre); }
void PONG_SetFx(bool on) { GC_SetBool(confFxOn, on); }

void PONG_Pointer(float x, float y, bool pressed)
{
    GUI_Pointer(x, y, pressed);
}

void PONG_NuevaPartida(void)
{
    P.puntosI = P.puntosD = 0;
    P.rally = 0;
    P.reloj = 0.0f;
    P.setIdx = P.victoriasI + P.victoriasD;   /* cada set, un estadio distinto */
    P.modo = (PongModo)GC_GetInt(confModo, 0);
    P.izq.crecerT = P.der.crecerT = 0.0f;
    P.izq.x = PALA_X;
    P.der.x = CAMPO_W - PALA_X;
    P.izq.h = PALA_H; P.der.h = PALA_H;
    P.izq.w = PALA_W; P.der.w = PALA_W;
    P.bola.r = BOLA_R;
    P.izq.y = P.der.y = CAMPO_H * 0.5f;
    if (agenteIA >= 0) {
        const float p0[3] = { P.der.x, P.der.y, 0.0f };
        RLIA_SetPos(agenteIA, p0);   /* sin esto la IA conserva la velocidad
                                      * vieja y la pala salta tras el reset */
    }
    P.curvaT = P.rapidaT = 0.0f;
    P.power.viva = false;
    obstaculo_quitar_todos();
    P.obsProximo = 9.0f;
    P.portalCool = 0.0f;
    portalArmed = true;          /* nueva partida: portal listo */
    estadio_construir();
    P.estado = PONG_SACANDO;
    P.sacaT = 1.0f;
    /* feedback 4: la bola nace junto a quien saca y viaja hacia el rival;
     * el primer saque de la partida es al azar (hecho en PONG_Init) */
    sacaDir = P.sacaLado == 0 ? 1.0f : -1.0f;
    P.bola.velocidad = (float)GC_GetFloat(confVel, 420.0);
    P.bola.x = P.sacaLado == 0 ? CAMPO_W * 0.5f - 180.0f : CAMPO_W * 0.5f + 180.0f;
    P.bola.y = CAMPO_H * 0.5f;
    P.bola.vx = P.bola.vy = 0.0f;
    golpesPalaDesdePower = 0;
    if (shotCine >= 0 && shotJuego >= 0) RLC_Go(shotJuego, 0.7f);
    banner("", 0.0f);
}

void PONG_Init(uint64_t semilla, const char* savePath, bool demo3d)
{
    memset(&P, 0, sizeof P);
    P.demo3d = demo3d;
    P.semilla = semilla;

    RLT_Init(16.6);

    bind_teclado();

    GIConfig gic = { 0 };
    GI_Init(&gic);
    accArriba = GI_AddAction("arriba");
    accAbajo = GI_AddAction("abajo");
    accPausa = GI_AddAction("pausa");
    accLanzar = GI_AddAction("lanzar");
    accFx = GI_AddAction("fx");
    accReset = GI_AddAction("reiniciar");
    bind_teclado();

    GCConfig gcc = { 0 };
    GC_Init(&gcc);
    GC_Define("postfx.activado", GC_BOOL, 0, NULL, 0, 1);
    GC_Define("postfx.intensidad", GC_FLOAT, 0.6, NULL, 0.0, 1.0);
    GC_Define("ia.nivel", GC_INT, 1, NULL, 0, 2);
    GC_Define("audio.volumen", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    GC_Define("velocidad.base", GC_FLOAT, 420.0, NULL, 200.0, 900.0);
    GC_Define("particulas.calidad", GC_INT, 3, NULL, 0, 3);
    GC_Define("idioma", GC_STR, 0, "es", 0, 0);
    GC_Define("modo.juego", GC_INT, 0, NULL, 0, 1);
    GC_Define("musica.volumen", GC_FLOAT, 0.55f, NULL, 0.0, 1.0);
    confFxOn = GC_Id("postfx.activado");
    confFxInt = GC_Id("postfx.intensidad");
    confIaNivel = GC_Id("ia.nivel");
    confVol = GC_Id("audio.volumen");
    confVel = GC_Id("velocidad.base");
    confCal = GC_Id("particulas.calidad");
    confIdioma = GC_Id("idioma");
    confModo = GC_Id("modo.juego");
    GC_OnChange("postfx.activado", en_conf_cambio, NULL);
    GC_OnChange("audio.volumen", en_conf_cambio, NULL);
    GC_OnChange("particulas.calidad", en_conf_cambio, NULL);

    GSvConfig sc = { 0 };
    sc.path = savePath;
    sc.autosaveMs = 2000;
    GSv_Init(&sc);
    if (GSv_Load() == GSV_OK) {
        uint8_t buf[256];
        uint32_t n = GSv_GetBytes("conf", buf, sizeof buf);
        if (n > 0) GC_LoadOverrides(buf, n);
        P.maxRally = (int)GSv_GetInt("record.rally", 0);
        P.victoriasI = (int)GSv_GetInt("victorias.izq", 0);
        P.victoriasD = (int)GSv_GetInt("victorias.der", 0);
    }
    P.fxActivas = GC_GetBool(confFxOn, false);

    GUIConfig guic = { 0 };
    GUI_Init(&guic);
    declarar_gui();

    GEVConfig evc = { 0 };
    GEV_Init(&evc);
    GEV_On("bola.muro", en_bola_muro, NULL, 0);
    GEV_On("bola.pala", en_bola_pala, NULL, 0);
    GEV_On("punto", en_punto, NULL, 0);
    GEV_On("powerup.nace", en_power_nace, NULL, 0);
    GEV_On("powerup.tomado", en_power_tomado, NULL, 0);
    GEV_On("obstaculo.nace", en_obstaculo_nace, NULL, 0);
    GEV_On("partida.fin", en_partida_fin, NULL, 0);
    GEV_On("portal", en_portal, NULL, 0);

    RLPT_Init((unsigned)semilla);
    RLPT_SetQuality((int)GC_GetInt(confCal, 3));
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

    declarar_ganchos();
    declarar_camara();
    declarar_postfx();
    declarar_audio();
    declarar_texturas();

    RLIA_Init((uint32_t)semilla + 1);
    RLIA_AgentCfg ia = { 0 };
    ia.pos[0] = CAMPO_W - PALA_X; ia.pos[1] = CAMPO_H * 0.5f;
    ia.maxSpeed = 300.0f; ia.turnRate = 2.5f; ia.arriveRadius = 30.0f;
    ia.seeRange = 3000.0f; ia.seeFovDeg = 180.0f; ia.panicRange = 0.0f;
    ia.wanderAmp = 0.04f; ia.wanderFreq = 0.55f;
    ia.seekEnabled = true; ia.plane = RLIA_PLANE_2D;
    agenteIA = RLIA_AddAgent(&ia);
    PONG_aplicarNivelIA();

    RLPG_Seed(&rngSaque, semilla * 2654435761ull + 11);
    RLPG_Stream(&rngPower, semilla, 9);
    RLPG_Stream(&rngIA, semilla, 12);
    /* feedback 4: el primer saque de la partida es al azar */
    P.sacaLado = RLPG_NextRange(&rngSaque, 0, 1);

    GPConfig pc = { 0 };
    pc.gravityY = 0.0f;
    pc.iterations = 8;
    pc.maxSubsteps = 8;
    fisica = GP_WorldNew(&pc);
    GPBodyDesc bd = { 0 };
    bd.shape = GP_SHAPE_CIRCLE; bd.type = GP_DYNAMIC;
    bd.x = CAMPO_W * 0.5f; bd.y = CAMPO_H * 0.5f;
    bd.hx = BOLA_R; bd.mass = 1.0f; bd.restitution = 1.0f; bd.friction = 0.0f;
    bd.layer = 1; bd.mask = 1;
    bolaBody = GP_AddBody(fisica, &bd);
    bd.shape = GP_SHAPE_BOX; bd.type = GP_STATIC;
    bd.x = PALA_X; bd.y = CAMPO_H * 0.5f; bd.hx = PALA_W * 0.5f; bd.hy = PALA_H * 0.5f;
    palaIzqBody = GP_AddBody(fisica, &bd);
    bd.x = CAMPO_W - PALA_X;
    palaDerBody = GP_AddBody(fisica, &bd);
    bd.x = CAMPO_W * 0.5f; bd.y = -40.0f; bd.hx = CAMPO_W; bd.hy = 40.0f;
    GP_AddBody(fisica, &bd);
    bd.y = CAMPO_H + 40.0f;
    GP_AddBody(fisica, &bd);

    RLR3_Init((uint32_t)semilla + 3);

    PONG_NuevaPartida();
    P.estado = PONG_MENU;    /* la demo decide saltarlo (PONG_AUTO) */
    inputGrace = 0.45f;      /* el clic de foco no arranca un partido */
}

/* ------------------------------------------------------------------ */
/* frame                                                               */
/* ------------------------------------------------------------------ */

static void normalizar_bola(void)
{
    float m = sqrtf(bolaBody->vx * bolaBody->vx + bolaBody->vy * bolaBody->vy);
    if (m < 1e-4f) return;
    /* mínimo horizontal: si la bola quedó casi vertical (rebote degenerado
     * ~90°), se recupera la componente X y se renormaliza al módulo */
    float minVx = P.bola.velocidad * BOLA_VX_MIN;
    if (fabsf(bolaBody->vx) < minVx)
        bolaBody->vx = bolaBody->vx >= 0.0f ? minVx : -minVx;
    m = sqrtf(bolaBody->vx * bolaBody->vx + bolaBody->vy * bolaBody->vy);
    bolaBody->vx = bolaBody->vx / m * P.bola.velocidad;
    bolaBody->vy = bolaBody->vy / m * P.bola.velocidad;
}

static void ganchos_feed(void)
{
    GATransform t;
    t.scale.x = t.scale.y = t.scale.z = 1.0f;
    t.rot = GA_QuatFromZRot(atan2f(bolaBody->vy, bolaBody->vx));
    t.pos.x = bolaBody->x; t.pos.y = bolaBody->y; t.pos.z = 0.0f;
    GA_SetHostTransform(hostBola, &t);
    t.rot = GA_QuatFromZRot(0.0f);
    t.pos.x = P.izq.x; t.pos.y = P.izq.y;
    GA_SetHostTransform(hostIzq, &t);
    t.pos.x = P.der.x; t.pos.y = P.der.y;
    GA_SetHostTransform(hostDer, &t);
}

static void pala_mover(PongPala* p, GPBody* b, float dy, float dt)
{
    float mitad = p->h * 0.5f;
    float antes = p->y;
    p->y += dy;
    if (p->y < mitad) p->y = mitad;
    if (p->y > CAMPO_H - mitad) p->y = CAMPO_H - mitad;
    /* la pala NUNCA cruza la bola entre frames: si se la salta, el solver
     * invierte la normal de contacto y la expulsa por el otro lado.
     * PERO si la bola YA esta en contacto (solapada con la pala), el
     * clamp la patea: la pala "se teletransporta" al borde de la bola.
     * En contacto manda el solver (la rebota); el guard es solo para
     * aproximaciones sin contacto. */
    if (fabsf(bolaBody->x - p->x) < p->w * 0.5f + bolaBody->hx + 4.0f &&
        fabsf(bolaBody->y - antes) >= mitad + bolaBody->hy) {
        float margen = mitad + bolaBody->hx + 2.0f;
        float d0 = bolaBody->y - antes, d1 = bolaBody->y - p->y;
        if (d0 > 0.0f && d1 < 0.0f) p->y = bolaBody->y - margen;
        else if (d0 < 0.0f && d1 > 0.0f) p->y = bolaBody->y + margen;
        if (p->y < mitad) p->y = mitad;
        if (p->y > CAMPO_H - mitad) p->y = CAMPO_H - mitad;
    }
    if (dt > 1e-5f) p->vy = (p->y - antes) / dt;
    b->y = p->y;
    b->hy = p->h * 0.5f;
    b->vy = p->vy;
}

static void crecer_aplicar(PongPala* p, GPBody* b)
{
    if (p->h > PALA_H * 1.5f) return;   /* ya creció */
    float nh = PALA_H * 1.6f;
    /* feedback 3: nunca crecer POR ENCIMA de la bola — el nuevo borde la
     * dejaría dentro de la pala y el solver la expulsaría con la normal
     * invertida (teleport). Se difiere al tick hasta que la bola esté fuera. */
    if (fabsf(bolaBody->x - p->x) < p->w * 0.5f + bolaBody->hx + 3.0f &&
        fabsf(bolaBody->y - p->y) < nh * 0.5f + bolaBody->hx + 3.0f) return;
    p->h = nh;
    b->hy = nh * 0.5f;
}

static void powerup_spawn(void)
{
    P.power.tipo = (PongPowerup)RLPG_NextRange(&rngPower, 1, 3);
    P.power.x = CAMPO_W * 0.5f + (float)RLPG_NextRange(&rngPower, -160, 160);
    P.power.y = 130.0f + (float)RLPG_NextRange(&rngPower, 0, 540);
    P.power.vida = 9.0f;
    P.power.viva = true;
    P.power.fase = 0.0f;
    golpesPalaDesdePower = 0;
    GEV_Emit("powerup.nace", fx_reservar(P.power.x, P.power.y, -1, (int)P.power.tipo), 0);
}

static void powerup_aplicar(PongPowerup tipo)
{
    if (tipo == PONG_PW_CRECER) {
        if (P.ultimoGolpe == 0) { P.izq.crecerT = 8.0f; crecer_aplicar(&P.izq, palaIzqBody); }
        else { P.der.crecerT = 8.0f; crecer_aplicar(&P.der, palaDerBody); }
    } else if (tipo == PONG_PW_RAPIDA) {
        P.rapidaT = 8.0f;
        P.bola.velocidad *= 1.35f;
        if (P.bola.velocidad > 1200.0f) P.bola.velocidad = 1200.0f;
        normalizar_bola();
    } else if (tipo == PONG_PW_CURVA) {
        P.curvaT = 6.0f;
    }
}

static void detectar_eventos(float dt)
{
    coolMuro -= dt; coolPala -= dt;
    if (prevVy * bolaBody->vy < 0.0f && coolMuro <= 0.0f) {
        GEV_Emit("bola.muro", fx_reservar(bolaBody->x, bolaBody->y, -1, 0), 0);
        coolMuro = 0.08f;
    }
    if (prevVx * bolaBody->vx < 0.0f && coolPala <= 0.0f) {
        /* ¿rebote contra un obstaculo? no cuenta como golpe de pala */
        bool enObst = false;
        for (int i = 0; i < PONG_MAX_OBS; i++) {
            if (obs[i].estado != PONG_OBS_VIVA) continue;
            if (fabsf(bolaBody->x - obs[i].x) < obs[i].w * 0.5f + BOLA_R + 14.0f &&
                fabsf(bolaBody->y - obs[i].y) < obs[i].h * 0.5f + BOLA_R + 14.0f) {
                enObst = true;
                break;
            }
        }
        if (enObst) {
            GEV_Emit("bola.muro", fx_reservar(bolaBody->x, bolaBody->y, -1, 0), 0);
        } else {
        int lado = bolaBody->vx > 0.0f ? 0 : 1;
        P.ultimoGolpe = lado;
        P.rally++;
        if (P.rally > P.maxRally) {
            P.maxRally = P.rally;
            GSv_SetInt("record.rally", P.maxRally);
        }
        P.bola.velocidad *= 1.045f;
        if (P.bola.velocidad > 1000.0f) P.bola.velocidad = 1000.0f;
        normalizar_bola();
        /* mecanica clasica del Pong: el angulo de salida depende del punto
         * de impacto en la pala (+ algo de "ingles" por su velocidad) */
        {
            const PongPala* pal = lado == 0 ? &P.izq : &P.der;
            float off = (bolaBody->y - pal->y) / (pal->h * 0.5f);
            if (off > 1.0f) off = 1.0f;
            if (off < -1.0f) off = -1.0f;
            off += pal->vy / VEL_PALA * 0.20f;
            if (off > 1.15f) off = 1.15f;
            if (off < -1.15f) off = -1.15f;
            bolaBody->vy = off * P.bola.velocidad * 0.72f;
            normalizar_bola();
        }
        golpesPalaDesdePower++;
        if (golpesPalaDesdePower >= 4 && !P.power.viva) powerup_spawn();
        GEV_Emit("bola.pala", fx_reservar(bolaBody->x, bolaBody->y, lado, 0), 0);
        }
        coolPala = 0.08f;
    }
    prevVx = bolaBody->vx;
    prevVy = bolaBody->vy;
}

/* control del jugador (izq): teclado W/S o arrastre del puntero (prioritario) */
static void control_jugador(float dt)
{
    float dir = GI_Value("abajo") - GI_Value("arriba");
    float objetivo = dir * VEL_PALA;
    if (P.dragActivo) {
        float d = P.dragY - P.izq.y;
        if (d > VEL_PALA) d = VEL_PALA;
        if (d < -VEL_PALA) d = -VEL_PALA;
        objetivo = d * 12.0f;
        if (objetivo > VEL_PALA) objetivo = VEL_PALA;
        if (objetivo < -VEL_PALA) objetivo = -VEL_PALA;
    }
    float suave = 1.0f - expf(-14.0f * dt);
    P.izq.vy += (objetivo - P.izq.vy) * suave;
    pala_mover(&P.izq, palaIzqBody, P.izq.vy * dt, dt);
}

void PONG_Arrastrar(float mundoY, bool activo)
{
    P.dragY = mundoY;
    P.dragActivo = activo;
}

static void logica_jugando(float dt)
{
    /* palas: jugador (izq) e IA (der) */
    control_jugador(dt);

    if (agenteIA >= 0) {
        /* IA por INTERCEPTACIÓN PREDICTIVA (feedback 1): proyecta la bola con
         * reflexiones en muros hasta el carril de la pala. El error se tira
         * UNA vez por pase (hysteresis): mientras la bola viene, el objetivo
         * no se re-sortea a menos que se mueva más que la zona muerta — eso
         * mata la oscilación "tapa bien y se aparta en el momento justo". */
        static float iaObjY = 0.0f, iaRetarget = 0.0f;
        static bool iaPaseValido = false;
        int nivel = (int)GC_GetInt(confIaNivel, 1);
        static const float error[3] = { 160.0f, 60.0f, 14.0f };
        static const float reacc[3] = { 0.38f, 0.20f, 0.07f };
        static const float muerto[3] = { 70.0f, 42.0f, 18.0f };
        float err = error[nivel], re = reacc[nivel], mu = muerto[nivel];
        if (iaGenOn) {
            err = iaGen[nivel * 6 + 2];
            re  = iaGen[nivel * 6 + 3];
            mu  = iaGen[nivel * 6 + 4];
        }
        float ty;
        if (bolaBody->vx > 60.0f) {
            float t = (P.der.x - bolaBody->x) / bolaBody->vx;
            float py = bolaBody->y + bolaBody->vy * t;
            float per = CAMPO_H - 2.0f * BOLA_R;
            py -= BOLA_R;
            py = fmodf(py, 2.0f * per);
            if (py < 0.0f) py += 2.0f * per;
            if (py > per) py = 2.0f * per - py;
            py += BOLA_R;
            iaRetarget -= dt;
            if (!iaPaseValido || fabsf(py - iaObjY) > mu ||
                iaRetarget <= 0.0f) {
                /* error proporcional a distancia y velocidad de la bola */
                float dist = fabsf(py - P.der.y);
                if (dist > 1200.0f) dist = 1200.0f;
                float esc = 0.4f + 0.6f * dist / 1200.0f;
                float velEsc = P.bola.velocidad / 420.0f;
                if (velEsc < 0.7f) velEsc = 0.7f;
                if (velEsc > 1.5f) velEsc = 1.5f;
                iaObjY = py + (RLPG_NextFloat(&rngIA) * 2.0f - 1.0f) *
                               err * esc * velEsc;
                iaPaseValido = true;
                iaRetarget = re;
            }
            ty = iaObjY;
        } else {
            /* la bola se aleja: volver al centro con deriva lenta */
            iaPaseValido = false;
            ty = CAMPO_H * 0.5f;
        }
        const float objetivoIA[3] = { P.der.x, ty, 0.0f };
        RLIA_SetTarget(agenteIA, objetivoIA);
        RLIA_Tick(dt);
        const float* posIA = RLIA_GetPos(agenteIA);
        float antes = P.der.y;
        pala_mover(&P.der, palaDerBody, posIA[1] - antes, dt);
    }

    /* powerups */
    if (P.power.viva) {
        P.power.vida -= dt;
        P.power.fase += dt;
        if (P.power.vida <= 0.0f) P.power.viva = false;
        else {
            float dx = bolaBody->x - P.power.x, dy2 = bolaBody->y - P.power.y;
            if (dx * dx + dy2 * dy2 < (BOLA_R + 26.0f) * (BOLA_R + 26.0f)) {
                PongPowerup tipo = P.power.tipo;
                P.power.viva = false;
                powerup_aplicar(tipo);
                GEV_Emit("powerup.tomado",
                         fx_reservar(P.power.x, P.power.y, P.ultimoGolpe, (int)tipo), 0);
            }
        }
    }

    /* física: paso fijo determinista */
    {
        RLT_SCOPE(zf, "tick.fisica");
        GP_Step(fisica, dt);
        RLT_ENDZ(zf);
    }
    P.bola.x = bolaBody->x; P.bola.y = bolaBody->y;
    P.bola.vx = bolaBody->vx; P.bola.vy = bolaBody->vy;
    normalizar_bola();     /* anti-rebote degenerado ~90°, también tras muros */

    P.reloj += dt;
    muros_tick();
    portales_tick(dt);

    if (P.curvaT > 0.0f) {
        P.curvaT -= dt;
        bolaBody->vy += 230.0f * dt;
    }
    if (P.rapidaT > 0.0f) P.rapidaT -= dt;

    detectar_eventos(dt);
    obstaculo_tick(dt);

    /* crecimiento de pala: expira, y mientras esté vigente se reintenta si
     * quedó diferido por tener la bola encima */
    if (P.izq.crecerT > 0.0f) {
        P.izq.crecerT -= dt;
        if (P.izq.h <= PALA_H * 1.5f) crecer_aplicar(&P.izq, palaIzqBody);
        if (P.izq.crecerT <= 0.0f) { P.izq.h = PALA_H; palaIzqBody->hy = PALA_H * 0.5f; }
    }
    if (P.der.crecerT > 0.0f) {
        P.der.crecerT -= dt;
        if (P.der.h <= PALA_H * 1.5f) crecer_aplicar(&P.der, palaDerBody);
        if (P.der.crecerT <= 0.0f) { P.der.h = PALA_H; palaDerBody->hy = PALA_H * 0.5f; }
    }

    /* gol: la bola salió por un lateral. Saca el perdedor del punto
     * (feedback 4): la bola nace junto a su pala y viaja hacia el rival. */
    if (bolaBody->x < 6.0f || bolaBody->x > CAMPO_W - 6.0f) {
        int lado = bolaBody->x < 300.0f ? 1 : 0;
        P.sacaLado = 1 - lado;
        sacaDir = P.sacaLado == 0 ? 1.0f : -1.0f;
        bolaBody->x = CAMPO_W * 0.5f; bolaBody->y = CAMPO_H * 0.5f;
        bolaBody->vx = bolaBody->vy = 0.0f;
        P.bola.velocidad = (float)GC_GetFloat(confVel, 420.0);
        P.estado = PONG_SACANDO;
        P.sacaT = 1.0f;
        obstaculo_quitar_todos();   /* el timer NO se reinicia: el obstaculo
                                     * vuelve cuando toque, aunque se anote */
        portalArmed = true;         /* tras un gol, el portal vuelve a armar */
        GEV_Emit("punto", fx_reservar(CAMPO_W * 0.5f, CAMPO_H * 0.5f, lado, 0), 0);
    }
}

static void logica_sacando(float dt)
{
    control_jugador(dt);
    if (agenteIA >= 0) {
        const float centro[3] = { CAMPO_W * 0.5f, CAMPO_H * 0.5f, 0.0f };
        RLIA_SetTarget(agenteIA, centro);
        RLIA_Tick(dt);
        const float* posIA = RLIA_GetPos(agenteIA);
        pala_mover(&P.der, palaDerBody, posIA[1] - P.der.y, dt);
    }
    P.bola.x = P.sacaLado == 0 ? CAMPO_W * 0.5f - 180.0f : CAMPO_W * 0.5f + 180.0f;
    P.bola.y = CAMPO_H * 0.5f;
    bolaBody->x = P.bola.x; bolaBody->y = P.bola.y;   /* el cuerpo sigue al saque */
    P.sacaT -= dt;
    if (P.sacaT <= 0.0f || GI_Pressed("lanzar")) {
        sacaDir = P.sacaLado == 0 ? 1.0f : -1.0f;   /* siempre desde P.sacaLado */
        float ang = ((float)RLPG_NextFloat(&rngSaque) - 0.5f) * 1.0f;
        bolaBody->vx = cosf(ang) * P.bola.velocidad * sacaDir;
        bolaBody->vy = sinf(ang) * P.bola.velocidad;
        prevVx = bolaBody->vx; prevVy = bolaBody->vy;
        P.estado = PONG_JUGANDO;
    }
}

static void gui_menu(float dt)
{
    bool enMenu = P.estado == PONG_PAUSA || P.estado == PONG_FIN || P.estado == PONG_MENU;
    GUI_SetVisible(GUI_Id("menu.panel"), enMenu);
    GUI_Resolve(P.viewportW, P.viewportH);
    GUI_Tick(dt);
    if (enMenu) {
        if (P.estado == PONG_MENU) {
            if (inputGrace <= 0.0f &&
                (GUI_Clicked("menu.reanudar") || GI_Pressed("lanzar")))
                PONG_NuevaPartida();
        } else if (GUI_Clicked("menu.reanudar")) {
            P.estado = P.sacaT > 0.0f ? PONG_SACANDO : PONG_JUGANDO;
        }
        if (GUI_Clicked("menu.modo")) {
            PONG_SetModo(P.modo == PONG_MODO_CAOS ? PONG_MODO_CLASICO : PONG_MODO_CAOS);
        }
        if (GUI_Clicked("menu.ianivel")) {
            int n = (int)GC_GetInt(confIaNivel, 1) + 1;
            if (n > 2) n = 0;
            GC_SetInt(confIaNivel, n);
            PONG_aplicarNivelIA();
            conf_guardar();
        }
        if (GUI_Clicked("menu.salir")) P.salir = true;
    }
}

void PONG_Update(float dt)
{
    if (dt <= 0.0f) dt = 1.0f / 60.0f;
    if (bindsPendientes) bind_teclado();
    RLT_FrameBegin();

    /* teclas globales */
    if (GI_Pressed("pausa")) {
        if (P.estado == PONG_PAUSA)
            P.estado = P.sacaT > 0.0f ? PONG_SACANDO : PONG_JUGANDO;
        else if (P.estado == PONG_SACANDO || P.estado == PONG_JUGANDO)
            P.estado = PONG_PAUSA;
    }
    if (inputGrace > 0.0f) inputGrace -= dt;
    if (GI_Pressed("fx"))
        GC_SetBool(confFxOn, !GC_GetBool(confFxOn, false));
    if (GI_Pressed("reiniciar") && P.estado != PONG_MENU) PONG_NuevaPartida();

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
        if (P.cineT <= 0.0f && shotCine >= 0 && shotJuego >= 0)
            RLC_Go(shotJuego, 0.7f);
    }

    /* feedback admin (3D): durante la cinemática del replay el partido está
     * CONGELADO (ni saque ni física): la animación de punto manda y al
     * terminar continúa el juego en su estado (saca el perdedor) */
    bool enCine = P.demo3d && P.cineT > 0.0f;
    if (!enCine) {
        if (P.estado == PONG_SACANDO) {
            RLT_SCOPE(zs, "tick.saque");
            logica_sacando(dt);
            RLT_ENDZ(zs);
        } else if (P.estado == PONG_JUGANDO) {
            logica_jugando(dt);
        }
    }

    /* ganchos -> estela anclada a la bola */
    {
        RLT_SCOPE(zg, "tick.ganchos");
        ganchos_feed();
        GA_Resolve(dt);
        RLT_ENDZ(zg);
    }
    if (vozEstela >= 0) {
        const GATransform* tw = GA_GetAttachWorld(vozEstela);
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
        RLTX_AnimTick(dt);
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
    conf_guardar();
    GSv_Commit();
    RLTX_Shutdown();
    RLR3_Shutdown();
    GA_Shutdown();
    RLIA_Shutdown();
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
    if (fisica) { GP_WorldFree(fisica); fisica = NULL; }
}
