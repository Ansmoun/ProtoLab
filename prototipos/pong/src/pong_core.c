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

static GPWorld* fisica;
static int emisorEstela = -1, emisorChispas = -1;
static int agenteIA = -1;
static int vozEstela = -1, anclaCola = -1, anclaMorroI = -1, anclaMorroD = -1;
static int hostBola = -1, hostIzq = -1, hostDer = -1;
static int shotJuego = -1, shotCine = -1;
static int texLogo = -1, decalLogo = -1;
static int confFxOn = -1, confFxInt = -1, confIaNivel = -1, confVol = -1;
static int confVel = -1, confCal = -1, confIdioma = -1;
static int accArriba = -1, accAbajo = -1, accPausa = -1, accLanzar = -1;
static int accFx = -1, accReset = -1;
static PongSonidoFn sonidoHook;
static PongNotaFn notaHook;
static RLPG_Rng rngSaque, rngPower, rngIA;
static GPBody* bolaBody;
static GPBody* palaIzqBody;
static GPBody* palaDerBody;
static GPBody* obsBody;
static float prevVx, prevVy, coolMuro, coolPala;
static float sacaDir = 1.0f;
static int golpesPalaDesdePower;

typedef struct { float x, y; int lado; int power; } PongFx;
static PongFx fxRing[4];
static int fxFecha;

static void PONG_aplicarNivelIA(void);
static void banner(const char* texto, float seg);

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
    GSv_SetInt("victorias.izq", P.victoriasI);
    GSv_SetInt("victorias.der", P.victoriasD);
    GSv_SetInt("record.rally", P.maxRally);
    if (sonidoHook) {
        int voz = RLA_PlayAt(RLA_BUS_SFX, 4, 0, 1.0f, 640.0f, 400.0f, 0.0f);
        sonidoHook(voz, 4, 640.0f, 400.0f);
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
        { "menu.reanudar", 4, 0.10f, 0.14f, 0.90f, 0.40f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.ianivel",  4, 0.10f, 0.44f, 0.90f, 0.64f, 0, 0, 0, 0, 0.5f, 0.5f },
        { "menu.salir",    4, 0.10f, 0.72f, 0.90f, 0.94f, 0, 0, 0, 0, 0.5f, 0.5f }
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
        /* toma RECTA y quieta en juego: handheld/trauma solo en hitos
         * (la cenital de punto/victoria lleva el movimiento) */
        const float p0[3] = { 0.0f, 11.5f, 12.0f }, t0[3] = { 0.0f, 0.4f, 0.0f };
        const float p1[3] = { 0.0f, 15.0f, 0.02f }, t1[3] = { 0.0f, 0.0f, 0.0f };
        shotJuego = RLC_AddShot3D("toma", p0, t0, 50.0f);
        shotCine = RLC_AddShot3D("cenital", p1, t1, 50.0f);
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
    RLA_SetListener(CAMPO_W * 0.5f, 0.0f, 0.0f, RLA_DIM_2D);
    RLA_SetSpatial(900.0f, RLA_ROLL_LINEAR_CLAMPED, 0.15f);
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

static void PONG_aplicarNivelIA(void)
{
    if (agenteIA < 0) return;
    int nivel = (int)GC_GetInt(confIaNivel, 1);
    RLIA_AgentCfg ia = { 0 };
    ia.pos[0] = CAMPO_W - PALA_X; ia.pos[1] = CAMPO_H * 0.5f;
    static const float vel[3] = { 300.0f, 400.0f, 520.0f };
    static const float giro[3] = { 2.2f, 3.4f, 5.0f };
    static const float zigzag[3] = { 0.45f, 0.28f, 0.12f };
    ia.maxSpeed = vel[nivel]; ia.turnRate = giro[nivel];
    ia.arriveRadius = 6.0f;
    ia.seeRange = 3000.0f; ia.seeFovDeg = 180.0f; ia.panicRange = 0.0f;
    ia.wanderAmp = zigzag[nivel]; ia.wanderFreq = 0.55f;
    ia.seekEnabled = true; ia.plane = RLIA_PLANE_2D;
    RLIA_SetParams(agenteIA, &ia);
}

int PONG_ConfFxActivado(void) { return GC_GetBool(confFxOn, false); }
int PONG_ConfFxIntensidad(void) { return (int)(GC_GetFloat(confFxInt, 0.6) * 100.0); }
int PONG_ConfIaNivel(void) { return (int)GC_GetInt(confIaNivel, 1); }

/* --- obstaculo dinamico: cada X segundos un pilar invade el campo ------- */
static void obstaculo_quitar(void)
{
    if (obsBody) { GP_RemoveBody(fisica, obsBody); obsBody = NULL; }
    P.obsEstado = PONG_OBS_NADA;
}

static void obstaculo_nacer(void)
{
    const float mx = 380.0f, Mx = CAMPO_W - 380.0f;
    const float my = 150.0f, My = CAMPO_H - 150.0f;
    P.obsW = 40.0f;
    P.obsH = 110.0f + (float)RLPG_NextRange(&rngPower, 0, 80);
    P.obsX = mx + (float)RLPG_NextRange(&rngPower, 0, (int)(Mx - mx));
    P.obsY = my + (float)RLPG_NextRange(&rngPower, 0, (int)(My - my));
    P.obsT = 9.0f;
    P.obsAviso = 1.2f;
    P.obsFase = 0.0f;
    P.obsEstado = PONG_OBS_AVISO;
}

static void obstaculo_tick(float dt)
{
    if (P.estado != PONG_JUGANDO) return;
    P.obsProximo -= dt;
    if (P.obsEstado == PONG_OBS_NADA) {
        if (P.obsProximo <= 0.0f) obstaculo_nacer();
        return;
    }
    if (P.obsEstado == PONG_OBS_AVISO) {
        P.obsAviso -= dt;
        P.obsFase = 1.0f - P.obsAviso / 1.2f;
        if (P.obsAviso <= 0.0f) {
            GPBodyDesc bd = { 0 };
            bd.shape = GP_SHAPE_BOX; bd.type = GP_STATIC;
            bd.x = P.obsX; bd.y = P.obsY;
            bd.hx = P.obsW * 0.5f; bd.hy = P.obsH * 0.5f;
            bd.restitution = 1.0f; bd.layer = 1; bd.mask = 1;
            obsBody = GP_AddBody(fisica, &bd);
            P.obsEstado = PONG_OBS_VIVA;
            P.obsFase = 0.0f;
            GEV_Emit("obstaculo.nace", fx_reservar(P.obsX, P.obsY, -1, 0), 0);
        }
        return;
    }
    P.obsT -= dt;
    P.obsFase += dt * 3.0f;
    if (P.obsEstado == PONG_OBS_VIVA && P.obsT <= 1.0f) P.obsEstado = PONG_OBS_MURIENDO;
    if (P.obsT <= 0.0f) {
        obstaculo_quitar();
        P.obsProximo = 10.0f + (float)RLPG_NextRange(&rngPower, 0, 6);
    }
}

void PONG_Obstaculo(float* x, float* y, float* w, float* h)
{
    if (x) *x = P.obsX;
    if (y) *y = P.obsY;
    if (w) *w = P.obsW;
    if (h) *h = P.obsH;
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
    P.izq.crecerT = P.der.crecerT = 0.0f;
    P.izq.x = PALA_X;
    P.der.x = CAMPO_W - PALA_X;
    P.izq.h = PALA_H; P.der.h = PALA_H;
    P.izq.w = PALA_W; P.der.w = PALA_W;
    P.bola.r = BOLA_R;
    P.izq.y = P.der.y = CAMPO_H * 0.5f;
    P.curvaT = P.rapidaT = 0.0f;
    P.power.viva = false;
    obstaculo_quitar();
    P.obsProximo = 9.0f;
    P.estado = PONG_SACANDO;
    P.sacaT = 1.0f;
    P.bola.velocidad = (float)GC_GetFloat(confVel, 420.0);
    P.bola.x = CAMPO_W * 0.5f; P.bola.y = CAMPO_H * 0.5f;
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
    confFxOn = GC_Id("postfx.activado");
    confFxInt = GC_Id("postfx.intensidad");
    confIaNivel = GC_Id("ia.nivel");
    confVol = GC_Id("audio.volumen");
    confVel = GC_Id("velocidad.base");
    confCal = GC_Id("particulas.calidad");
    confIdioma = GC_Id("idioma");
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
    ia.maxSpeed = 300.0f; ia.turnRate = 2.5f; ia.arriveRadius = 6.0f;
    ia.seeRange = 3000.0f; ia.seeFovDeg = 180.0f; ia.panicRange = 0.0f;
    ia.wanderAmp = 0.22f; ia.wanderFreq = 0.55f;
    ia.seekEnabled = true; ia.plane = RLIA_PLANE_2D;
    agenteIA = RLIA_AddAgent(&ia);
    PONG_aplicarNivelIA();

    RLPG_Seed(&rngSaque, semilla * 2654435761ull + 11);
    RLPG_Stream(&rngPower, semilla, 9);
    RLPG_Stream(&rngIA, semilla, 12);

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
}

/* ------------------------------------------------------------------ */
/* frame                                                               */
/* ------------------------------------------------------------------ */

static void normalizar_bola(void)
{
    float m = sqrtf(bolaBody->vx * bolaBody->vx + bolaBody->vy * bolaBody->vy);
    if (m < 1e-4f) return;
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
     * invierte la normal de contacto y la expulsa por el otro lado */
    if (fabsf(bolaBody->x - p->x) < p->w * 0.5f + bolaBody->hx + 4.0f) {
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
    p->h = PALA_H * 1.6f;
    b->hy = p->h * 0.5f;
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
        if (P.ultimoGolpe == 0) crecer_aplicar(&P.izq, palaIzqBody);
        else crecer_aplicar(&P.der, palaDerBody);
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
        /* ¿rebote contra el obstaculo? no cuenta como golpe de pala */
        if (P.obsEstado == PONG_OBS_VIVA &&
            fabsf(bolaBody->x - P.obsX) < P.obsW * 0.5f + BOLA_R + 14.0f &&
            fabsf(bolaBody->y - P.obsY) < P.obsH * 0.5f + BOLA_R + 14.0f) {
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
        /* anticipacion: proyecta la bola al carril de la IA (con rebotes en
         * muros) + sesgo de fallo y retardo de reaccion por nivel */
        static float iaRetarget = 0.0f, iaSesgo = 0.0f;
        int nivel = (int)GC_GetInt(confIaNivel, 1);
        static const float error[3] = { 160.0f, 60.0f, 14.0f };
        static const float reacc[3] = { 0.38f, 0.20f, 0.07f };
        iaRetarget -= dt;
        if (iaRetarget <= 0.0f) {
            iaSesgo = (RLPG_NextFloat(&rngIA) * 2.0f - 1.0f) * error[nivel];
            iaRetarget = reacc[nivel];
        }
        float ty = CAMPO_H * 0.5f;
        if (bolaBody->vx > 60.0f) {
            float t = (P.der.x - bolaBody->x) / bolaBody->vx;
            ty = bolaBody->y + bolaBody->vy * t;
            float per = CAMPO_H - 2.0f * BOLA_R;
            ty -= BOLA_R;
            ty = fmodf(ty, 2.0f * per);
            if (ty < 0.0f) ty += 2.0f * per;
            if (ty > per) ty = 2.0f * per - ty;
            ty += BOLA_R + iaSesgo;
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

    if (P.curvaT > 0.0f) {
        P.curvaT -= dt;
        bolaBody->vy += 230.0f * dt;
    }
    if (P.rapidaT > 0.0f) P.rapidaT -= dt;

    detectar_eventos(dt);
    obstaculo_tick(dt);

    /* crecimiento de pala expira */
    if (P.izq.crecerT > 0.0f) {
        P.izq.crecerT -= dt;
        if (P.izq.crecerT <= 0.0f) { P.izq.h = PALA_H; palaIzqBody->hy = PALA_H * 0.5f; }
    }
    if (P.der.crecerT > 0.0f) {
        P.der.crecerT -= dt;
        if (P.der.crecerT <= 0.0f) { P.der.h = PALA_H; palaDerBody->hy = PALA_H * 0.5f; }
    }

    /* gol: la bola salió por un lateral */
    if (bolaBody->x < 6.0f || bolaBody->x > CAMPO_W - 6.0f) {
        int lado = bolaBody->x < 300.0f ? 1 : 0;
        sacaDir = lado == 0 ? 1.0f : -1.0f;
        bolaBody->x = CAMPO_W * 0.5f; bolaBody->y = CAMPO_H * 0.5f;
        bolaBody->vx = bolaBody->vy = 0.0f;
        P.bola.velocidad = (float)GC_GetFloat(confVel, 420.0);
        P.estado = PONG_SACANDO;
        P.sacaT = 1.0f;
        obstaculo_quitar();    /* el timer NO se reinicia: el obstaculo vuelve
                                * cuando toque, aunque se anote antes */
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
    P.bola.x = CAMPO_W * 0.5f; P.bola.y = CAMPO_H * 0.5f;
    P.sacaT -= dt;
    if (P.sacaT <= 0.0f || GI_Pressed("lanzar")) {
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
            if (GUI_Clicked("menu.reanudar") || GI_Pressed("lanzar")) PONG_NuevaPartida();
        } else if (GUI_Clicked("menu.reanudar")) {
            P.estado = P.sacaT > 0.0f ? PONG_SACANDO : PONG_JUGANDO;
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
    if (GI_Pressed("fx"))
        GC_SetBool(confFxOn, !GC_GetBool(confFxOn, false));
    if (GI_Pressed("reiniciar") && P.estado != PONG_MENU) PONG_NuevaPartida();

    gui_menu(dt);

    if (P.bannerT > 0.0f) P.bannerT -= dt;
    if (P.cineT > 0.0f) {
        P.cineT -= dt;
        if (P.cineT <= 0.0f && shotCine >= 0 && shotJuego >= 0)
            RLC_Go(shotJuego, 0.7f);
    }

    if (P.estado == PONG_SACANDO) {
        RLT_SCOPE(zs, "tick.saque");
        logica_sacando(dt);
        RLT_ENDZ(zs);
    } else if (P.estado == PONG_JUGANDO) {
        logica_jugando(dt);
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
