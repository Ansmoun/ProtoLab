/* test_f0.c — oraculo F0 (gtest) de particles v0.4.0: cadena de afectores
 * por emisor, interpolacion de spawn del emisor, formas esfera/anillo y
 * planos de colision. Checks de numeros exactos + golden byte a byte del
 * estado + fuzz 20k con invariantes por iteracion y twin de determinismo
 * (Init + replay del diario de ops → hash identico) + presupuesto duro.
 * Sale 0 solo si TODO paso (gtest: los fallos contabilizan). */
#include "../../modules/particles/src/rlpt.h"
#include "gtest.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define DT1 (1.0f / 120.0f)
#define CAP (1 << 21)

static unsigned char VOL[CAP];

static void tick1(void) { RLPT_Tick(DT1); }

/* ---------------------------------------------------------------- helpers */
static RLPT_Emitter emi(float x, float y, float dx, float dy, float speed,
                        float rate, float life)
{
    RLPT_Emitter e;
    memset(&e, 0, sizeof e);
    e.pos[0] = x; e.pos[1] = y;
    e.dir[0] = dx; e.dir[1] = dy;
    e.speed = speed;
    e.rate = rate;
    e.life0 = life; e.life1 = life;
    e.maxLive = RLPT_MAX_PARTICLES;
    return e;
}

/* --------------------------------------------------------------- exactos */
static void tests_exactos(GTTester* t)
{
    RLPT_Init(20261218u);

    /* argumentos invalidos = valores de retorno, nunca asserts */
    GT_CheckEqI64(t, RLPT_SetAffector(0, 0, 0), -1, "afector: emisor 0 inexistente");
    int id = RLPT_AddEmitter(&(RLPT_Emitter){ 0 });
    GT_Check(t, id >= 0, "emisor base creado");
    GT_CheckEqI64(t, RLPT_SetAffector(id, -1, 0), -1, "afector: slot negativo");
    GT_CheckEqI64(t, RLPT_SetAffector(id, 4, 0), -1, "afector: slot 4 fuera");
    RLPT_Affector ok;
    memset(&ok, 0, sizeof ok);
    ok.type = RLPT_AFF_DRAG; ok.strength = 1.0f;
    GT_CheckEqI64(t, RLPT_SetAffector(id, 0, &ok), 0, "afector valido");
    GT_CheckEqI64(t, RLPT_AffectorCount(id), 1, "1 afector en cadena");
    GT_CheckEqI64(t, RLPT_SetAffector(id, 0, 0), 0, "limpiar slot con NULL");
    GT_CheckEqI64(t, RLPT_AffectorCount(id), 0, "cadena vacia tras limpiar");
    GT_CheckEqI64(t, RLPT_SetPlane(-1, 0), -1, "plano: slot negativo");
    RLPT_Plane pn;
    memset(&pn, 0, sizeof pn);
    GT_CheckEqI64(t, RLPT_SetPlane(0, &pn), -1, "plano: normal cero rechazada");
    GT_CheckEqI64(t, RLPT_PlaneCount(), 0, "sin planos");

    /* ATTRACT exacto: acelera hacia el punto, strength unid/s^2 */
    RLPT_Init(7u);
    int ea = RLPT_AddEmitter(&(RLPT_Emitter){ 0 });
    RLPT_Burst(ea);                        /* 1 particula (burst 0? no: burst=0) */
    GT_CheckEqI64(t, RLPT_LiveCount(), 0, "burst 0 no emite");
    RLPT_Emitter e2 = emi(0, 0, 1, 0, 0.0f, 0.0f, 2.0f);
    e2.burst = 1;
    int eb = RLPT_AddEmitter(&e2);
    RLPT_Burst(eb);
    GT_CheckEqI64(t, RLPT_LiveCount(), 1, "burst 1 emite 1");
    RLPT_Affector at;
    memset(&at, 0, sizeof at);
    at.type = RLPT_AFF_ATTRACT;
    at.pos[0] = 100.0f;
    at.strength = 100.0f;
    RLPT_SetAffector(eb, 0, &at);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 100.0f * DT1, 1e-6,
                  "ATTRACT: vel.x = strength*dt hacia el punto");
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[1], 0.0, 1e-6, "ATTRACT: sin vel.y");

    /* caida lineal dentro del radio: a mitad de radio, fuerza mitad */
    RLPT_Init(7u);
    e2.burst = 1;
    int ec = RLPT_AddEmitter(&e2);
    RLPT_Burst(ec);
    at.pos[0] = 50.0f; at.radius = 100.0f;
    RLPT_SetAffector(ec, 0, &at);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 50.0f * DT1, 1e-6,
                  "ATTRACT radio: caida lineal a mitad de radio");
    /* fuera del radio: fuerza cero */
    RLPT_Init(7u);
    e2.burst = 1;
    int ed = RLPT_AddEmitter(&e2);
    RLPT_Burst(ed);
    at.pos[0] = 200.0f; at.radius = 100.0f;
    RLPT_SetAffector(ed, 0, &at);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 0.0, 1e-6,
                  "ATTRACT: fuera del radio no actua");

    /* VORTEX exacto: tangencial (-dy, dx)/r en el plano XY, strength rad/s */
    RLPT_Init(7u);
    RLPT_Emitter ev = emi(10, 0, 0, 0, 0.0f, 0.0f, 2.0f);
    ev.burst = 1;
    int eev = RLPT_AddEmitter(&ev);
    RLPT_Burst(eev);
    RLPT_Affector vx;
    memset(&vx, 0, sizeof vx);
    vx.type = RLPT_AFF_VORTEX;
    vx.strength = 60.0f;
    RLPT_SetAffector(eev, 0, &vx);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 0.0, 1e-6,
                  "VORTEX: tangencial sin componente radial x");
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[1], 60.0f * DT1, 1e-6,
                  "VORTEX: tangencial y = +strength*dt en (10,0)");

    /* DRAG exacto: k extra = 1/(1+strength*dt) */
    RLPT_Init(7u);
    RLPT_Emitter eg = emi(0, 0, 1, 0, 120.0f, 0.0f, 2.0f);
    eg.burst = 1;
    int eeg = RLPT_AddEmitter(&eg);
    RLPT_Burst(eeg);
    RLPT_Affector dg;
    memset(&dg, 0, sizeof dg);
    dg.type = RLPT_AFF_DRAG; dg.strength = 1.0f;
    RLPT_SetAffector(eeg, 0, &dg);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 120.0f / (1.0f + DT1), 1e-5,
                  "DRAG: vel *= 1/(1+strength*dt)");

    /* cadena en orden de slot: ATTRACT(slot 0) luego DRAG(slot 1) */
    RLPT_Init(7u);
    e2.burst = 1;
    int ef = RLPT_AddEmitter(&e2);
    RLPT_Burst(ef);
    at.pos[0] = 100.0f; at.radius = 0.0f;
    RLPT_SetAffector(ef, 0, &at);
    RLPT_SetAffector(ef, 1, &dg);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0],
                  (100.0f * DT1) / (1.0f + DT1), 1e-6,
                  "cadena: attract luego drag en orden de slot");
    GT_CheckEqI64(t, RLPT_AffectorCount(ef), 2, "cadena de 2");

    /* interpolacion de spawn: primer spawn tras mover sale a mitad */
    RLPT_Init(7u);
    RLPT_Emitter ei = emi(0, 0, 1, 0, 0.0f, 180.0f, 2.0f);
    int eg2 = RLPT_AddEmitter(&ei);
    float a[3] = { 0, 0, 0 }, b[3] = { 12, 0, 0 };
    RLPT_SetEmitterPos(eg2, a);
    RLPT_SetEmitterPos(eg2, b);            /* prev=(0,0,0) curr=(12,0,0) */
    tick1();                               /* E_acc = 1.5 → t = 0.5 */
    GT_Check(t, RLPT_LiveCount() >= 1, "spawn con rate 180 emite");
    GT_CheckEqF64(t, RLPT_GetParticle(0)->pos[0], 6.0, 1e-4,
                  "interp: primer spawn a mitad del movimiento");

    /* SPHERE: todas a distancia area[0] del centro */
    RLPT_Init(7u);
    RLPT_Emitter es = emi(0, 0, 0, 0, 0.0f, 600.0f, 2.0f);
    es.shape = RLPT_SHAPE_SPHERE;
    es.area[0] = 20.0f;
    RLPT_AddEmitter(&es);
    tick1();                               /* 5 spawns */
    GT_CheckEqI64(t, RLPT_LiveCount(), 5, "sphere: rate 600 → 5 spawns");
    for (int i = 0; i < RLPT_LiveCount(); i++) {
        const RLPT_Particle* p = RLPT_GetParticle(i);
        float d = sqrtf(p->pos[0] * p->pos[0] + p->pos[1] * p->pos[1]
                      + p->pos[2] * p->pos[2]);
        GT_CheckEqF64(t, d, 20.0, 1e-4, "sphere: radio exacto");
    }

    /* RING: distancia exacta Y perpendicular a dir */
    RLPT_Init(7u);
    RLPT_Emitter er = emi(0, 0, 0, 1, 0.0f, 600.0f, 2.0f);
    er.shape = RLPT_SHAPE_RING;
    er.area[0] = 20.0f;
    RLPT_AddEmitter(&er);
    tick1();
    for (int i = 0; i < RLPT_LiveCount(); i++) {
        const RLPT_Particle* p = RLPT_GetParticle(i);
        float d = sqrtf(p->pos[0] * p->pos[0] + p->pos[1] * p->pos[1]
                      + p->pos[2] * p->pos[2]);
        float proj = p->pos[0] * 0.0f + p->pos[1] * 1.0f + p->pos[2] * 0.0f;
        GT_CheckEqF64(t, d, 20.0, 1e-4, "ring: radio exacto");
        GT_CheckEqF64(t, proj, 0.0, 1e-4, "ring: plano perpendicular a dir");
    }

    /* PLANO rebote exacto: cae con v=-120, rest 0.5 → sale con +60 */
    RLPT_Init(7u);
    RLPT_Emitter ep = emi(0, 10, 0, -1, 120.0f, 0.0f, 2.0f);
    ep.burst = 1;
    int eep = RLPT_AddEmitter(&ep);
    RLPT_Burst(eep);
    RLPT_Plane fl;
    memset(&fl, 0, sizeof fl);
    fl.n[1] = 1.0f; fl.d = 0.0f; fl.restitution = 0.5f;
    GT_CheckEqI64(t, RLPT_SetPlane(0, &fl), 0, "plano suelo aceptado");
    GT_CheckEqI64(t, RLPT_PlaneCount(), 1, "1 plano");
    for (int i = 0; i < 10; i++) tick1();
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->pos[1], 0.0, 1e-5,
                  "rebote: proyectada exactamente al plano");
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->vel[1], 60.0, 1e-5,
                  "rebote: v_n invertida * restitucion");
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->vel[0], 0.0, 1e-6,
                  "rebote: sin tangencial que perder");

    /* deslizamiento: rest 0 → v_n = 0, tangencial conservada */
    RLPT_Init(7u);
    RLPT_Emitter es2 = emi(0, 10, 1, -1, 120.0f, 0.0f, 2.0f);
    es2.burst = 1;
    int ees2 = RLPT_AddEmitter(&es2);
    RLPT_Burst(ees2);
    fl.restitution = 0.0f; fl.friction = 0.0f;
    RLPT_SetPlane(0, &fl);
    for (int i = 0; i < 16; i++) tick1();
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->vel[1], 0.0, 1e-6,
                  "slide: v_n = 0");
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->vel[0],
                  120.0f / (float)sqrt(2.0), 1e-4,
                  "slide: tangencial conservada");

    /* friccion: tangencial *= (1-friction) al contacto */
    RLPT_Init(7u);
    RLPT_Emitter ef2 = emi(0, 10, 1, -1, 120.0f, 0.0f, 2.0f);
    ef2.burst = 1;
    int eef2 = RLPT_AddEmitter(&ef2);
    RLPT_Burst(eef2);
    fl.restitution = 0.0f; fl.friction = 0.5f;
    RLPT_SetPlane(0, &fl);
    for (int i = 0; i < 15; i++) tick1();
    GT_CheckEqF64(t, (double)RLPT_GetParticle(0)->vel[0],
                  (120.0f / (float)sqrt(2.0)) * 0.5, 1e-4,
                  "friccion: tangencial a la mitad en el contacto");

    /* plano kill: la particula muere al tocar */
    RLPT_Init(7u);
    RLPT_Emitter ek = emi(0, 3, 0, -1, 120.0f, 0.0f, 2.0f);
    ek.burst = 1;
    int eek = RLPT_AddEmitter(&ek);
    RLPT_Burst(eek);
    RLPT_Plane kl;
    memset(&kl, 0, sizeof kl);
    kl.n[1] = 1.0f; kl.kill = 1;
    RLPT_SetPlane(0, &kl);
    for (int i = 0; i < 5; i++) tick1();
    GT_CheckEqI64(t, RLPT_LiveCount(), 0, "kill: muere al tocar el plano");

    /* compat v0.3: atractor global intacto */
    RLPT_Init(7u);
    RLPT_Emitter eg3 = emi(0, 0, 1, 0, 0.0f, 0.0f, 2.0f);
    eg3.burst = 1;
    int eeg3 = RLPT_AddEmitter(&eg3);
    RLPT_Burst(eeg3);
    RLPT_Attractor ga;
    memset(&ga, 0, sizeof ga);
    ga.pos[0] = 100.0f; ga.strength = 100.0f;
    RLPT_SetAttractor(0, &ga);
    tick1();
    GT_CheckEqF64(t, RLPT_GetParticle(0)->vel[0], 100.0f * DT1, 1e-6,
                  "atractor global v0.3 intacto");
}

/* ----------------------------------------------------------------- golden */
#if RLPT_MAX_PARTICLES == 1024

static void golden_run(GTTester* t)
{
    RLPT_Init(20261218u);
    RLPT_SetDropped(1);

    /* lluvia en anillo que rebota en el suelo */
    RLPT_Emitter rain = emi(0, 60, 0, -1, 200.0f, 180.0f, 2.0f);
    rain.shape = RLPT_SHAPE_RING;
    rain.area[0] = 40.0f;
    rain.gravity[1] = 120.0f;
    rain.maxLive = 400;
    RLPT_AddEmitter(&rain);

    /* chispas con cadena vortice + drag, burst periodico */
    RLPT_Emitter sparks = emi(0, 10, 0, -1, 150.0f, 0.0f, 1.0f);
    sparks.spread = 1.0f;
    sparks.burst = 24;
    sparks.drag = 0.5f;
    sparks.maxLive = 300;
    int es = RLPT_AddEmitter(&sparks);
    RLPT_Affector vx;
    memset(&vx, 0, sizeof vx);
    vx.type = RLPT_AFF_VORTEX; vx.strength = 240.0f;
    RLPT_SetAffector(es, 0, &vx);
    RLPT_Affector dg;
    memset(&dg, 0, sizeof dg);
    dg.type = RLPT_AFF_DRAG; dg.strength = 1.5f;
    RLPT_SetAffector(es, 1, &dg);

    /* humo con emisor EN MOVIMIENTO (interpolacion de spawn) */
    RLPT_Emitter smoke = emi(0, 30, 0, 1, 30.0f, 90.0f, 2.5f);
    smoke.area[0] = 4.0f;
    smoke.maxLive = 300;
    int em = RLPT_AddEmitter(&smoke);

    RLPT_Plane floor;
    memset(&floor, 0, sizeof floor);
    floor.n[1] = 1.0f; floor.restitution = 0.4f; floor.friction = 0.1f;
    RLPT_SetPlane(0, &floor);

    float a[3] = { -30, 30, 0 }, b[3] = { 30, 30, 0 };
    for (int k = 0; k < 300; k++) {
        if (k % 40 == 20) RLPT_Burst(es);
        RLPT_SetEmitterPos(em, (k / 60) % 2 == 0 ? a : b);
        RLPT_Tick(DT1);
    }
    int n = RLPT_DebugState(VOL, CAP);
    GT_Check(t, n > 0, "DebugState escribe el volcado");
    GT_Golden(t, "../../test/particles/golden/estado_v4.bin", VOL, (size_t)n);
}
#endif /* RLPT_MAX_PARTICLES == 1024 */

/* ------------------------------------------------------------------- fuzz */
typedef struct {
    uint32_t op;
    int32_t i0;
    float f0, f1, f2, f3, f4, f5, f6;
    int32_t i1, i2;
} Opj;

#define JMAX (1 << 16)
static Opj JRN[JMAX];
static uint32_t JRN_n;

typedef struct {
    unsigned seed;
    int budget;
    int quality;
} Fctx;

static float fr(uint32_t v, float lo, float hi)
{
    return lo + (float)(v & 0xFFFF) / 65535.0f * (hi - lo);
}

static int invariants(Fctx* c)
{
    (void)c;
    int live = RLPT_LiveCount();
    if (live > RLPT_MAX_PARTICLES) return 30;
    for (int i = 0; i < live; i++) {
        const RLPT_Particle* p = RLPT_GetParticle(i);
        if (!p) return 31;
        if (!(p->age >= 0.0f && p->age < p->life)) return 32;
        for (int k = 0; k < 3; k++) {
            if (!isfinite(p->pos[k]) || !isfinite(p->vel[k])) return 33;
        }
    }
    return 0;
}

static void journal(uint32_t op, int32_t i0, int32_t i1, int32_t i2,
                    float f0, float f1, float f2, float f3,
                    float f4, float f5, float f6)
{
    if (JRN_n >= JMAX) return;
    Opj* o = &JRN[JRN_n++];
    o->op = op; o->i0 = i0; o->i1 = i1; o->i2 = i2;
    o->f0 = f0; o->f1 = f1; o->f2 = f2; o->f3 = f3;
    o->f4 = f4; o->f5 = f5; o->f6 = f6;
}

static void apply_op(Fctx* c, const Opj* o)
{
    switch (o->op) {
    case 0: { /* nuevo emisor */
        RLPT_Emitter e;
        memset(&e, 0, sizeof e);
        e.pos[0] = o->f0; e.pos[1] = o->f1; e.pos[2] = o->f2;
        e.area[0] = o->f3;
        e.dir[0] = o->f4; e.dir[1] = o->f5;
        e.speed = o->f6;
        e.rate = o->f3;
        e.life0 = o->f4 < 0.05f ? 0.05f : o->f4;
        e.life1 = o->f4 < 0.05f ? 0.05f : o->f4;
        e.drag = o->f5 < 0.0f ? 0.0f : o->f5;
        e.maxLive = o->i1;
        e.shape = o->i2 % 3;
        RLPT_AddEmitter(&e);
        break;
    }
    case 1: RLPT_RemoveEmitter(o->i0); break;
    case 2: { /* mover emisor (interp de spawn) */
        float p[3] = { o->f0, o->f1, o->f2 };
        RLPT_SetEmitterPos(o->i0, p);
        break;
    }
    case 3: { /* set/clear afector */
        RLPT_Affector a;
        memset(&a, 0, sizeof a);
        if (o->i1 >= 0) {
            a.type = o->i1 % 3 + 1;   /* 1..3, nunca NONE */
            a.pos[0] = o->f0; a.pos[1] = o->f1;
            a.strength = o->f2;
            a.radius = o->f3;
        }
        RLPT_SetAffector(o->i0, o->i2 % RLPT_MAX_AFFECTORS,
                         o->i1 >= 0 ? &a : 0);
        break;
    }
    case 4: { /* set/clear plano */
        RLPT_Plane pl;
        memset(&pl, 0, sizeof pl);
        if (o->i1 >= 0) {
            float nx = o->f0, ny = o->f1;
            float m = sqrtf(nx * nx + ny * ny);
            if (m < 1e-3f) { nx = 0.0f; ny = 1.0f; m = 1.0f; }
            pl.n[0] = nx / m; pl.n[1] = ny / m;
            pl.d = o->f2;
            pl.restitution = o->f3 < 0.0f ? 0.0f : o->f3;
            pl.friction = o->f4 < 0.0f ? 0.0f : (o->f4 > 1.0f ? 1.0f : o->f4);
            pl.kill = o->i2;
        }
        RLPT_SetPlane(o->i0 % RLPT_MAX_PLANES, o->i1 >= 0 ? &pl : 0);
        break;
    }
    case 5: RLPT_Burst(o->i0); break;
    case 6: { /* tick con dt binario/fijo */
        float dts[4] = { 0.0f, DT1, 1.0f / 64.0f, 1.0f / 60.0f };
        RLPT_Tick(dts[o->i0 % 4]);
        break;
    }
    case 7: { /* calidad/presupuesto */
        c->quality = o->i0 % 4;
        c->budget = o->i1 % (RLPT_MAX_PARTICLES + 1);
        RLPT_SetQuality(c->quality);
        RLPT_SetGlobalBudget(c->budget);
        break;
    }
    default: break;
    }
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Fctx* c = (Fctx*)ud;
    (void)caso;
    Opj o;
    memset(&o, 0, sizeof o);
    o.op = a % 8;
    o.i0 = (int32_t)(b % 24);
    o.i1 = (int32_t)((b >> 5) % 9) - 1;
    o.i2 = (int32_t)((a >> 8) % 5) - 1;
    o.f0 = fr(a >> 4, -60.0f, 60.0f);
    o.f1 = fr(b >> 4, -60.0f, 60.0f);
    o.f2 = fr(a >> 12, -20.0f, 20.0f);
    o.f3 = fr(b >> 12, 0.0f, 40.0f);
    o.f4 = fr(a, -1.2f, 1.2f);
    o.f5 = fr(b, -1.2f, 1.2f);
    o.f6 = fr(a >> 6, 0.0f, 300.0f);
    journal(o.op, o.i0, o.i1, o.i2, o.f0, o.f1, o.f2, o.f3, o.f4, o.f5, o.f6);
    apply_op(c, &o);
    int inv = invariants(c);
    if (inv) return inv;

    /* twin de determinismo cada 2048: Init(seed) + replay → mismo hash */
    if ((a & 2047u) == 0 && JRN_n > 0) {
        static unsigned char vol2[CAP];
        int n1 = RLPT_DebugState(VOL, CAP);
        RLPT_Init(c->seed);
        for (uint32_t k = 0; k < JRN_n; k++) apply_op(c, &JRN[k]);
        int n2 = RLPT_DebugState(vol2, CAP);
        if (n1 != n2 || memcmp(VOL, vol2, (size_t)n1) != 0) return 40;
    }
    return 0;
}

static void fuzz_run(GTTester* t)
{
    static Fctx c;
    c.seed = 0xC0FFEEu;
    c.budget = RLPT_MAX_PARTICLES;
    c.quality = 3;
    JRN_n = 0;
    RLPT_Init(c.seed);
    /* semilla del mundo: 3 emisores y un suelo para que el fuzz herede vida */
    RLPT_Emitter e0 = emi(0, 0, 0, -1, 80.0f, 240.0f, 1.5f);
    e0.maxLive = 256;
    RLPT_AddEmitter(&e0);
    RLPT_Plane fl;
    memset(&fl, 0, sizeof fl);
    fl.n[1] = 1.0f; fl.restitution = 0.3f;
    RLPT_SetPlane(0, &fl);
    GT_Fuzz(t, "particles F0", c.seed, 20000u, fuzz_op, &c);
    /* el twin devuelve 40 al fallar: el check del fuzz ya contabilizo,
       aqui re-verificamos el diario completo una vez mas, visible */
    RLPT_Init(c.seed);
    for (uint32_t k = 0; k < JRN_n; k++) apply_op(&c, &JRN[k]);
    int n = RLPT_DebugState(VOL, CAP);
    GT_Check(t, n > 0, "replay completo del diario");
    GT_CheckEqI64(t, invariants(&c), 0, "invariantes tras replay completo");
}

/* ------------------------------------------------------- presupuesto F0 */
#if RLPT_MAX_PARTICLES >= 10240
static void budget_run(GTTester* t)
{
    RLPT_Init(20261218u);
    RLPT_Emitter rain = emi(0, 60, 0, -1, 200.0f, 4000.0f, 30.0f);
    rain.area[0] = 60.0f;
    rain.maxLive = 8200;
    int er = RLPT_AddEmitter(&rain);
    RLPT_Affector vx;
    memset(&vx, 0, sizeof vx);
    vx.type = RLPT_AFF_VORTEX; vx.strength = 120.0f;
    RLPT_SetAffector(er, 0, &vx);
    RLPT_Affector dg;
    memset(&dg, 0, sizeof dg);
    dg.type = RLPT_AFF_DRAG; dg.strength = 0.4f;
    RLPT_SetAffector(er, 1, &dg);
    RLPT_Attractor ga;
    memset(&ga, 0, sizeof ga);
    ga.pos[0] = 20.0f; ga.strength = 30.0f;
    RLPT_SetAttractor(0, &ga);
    RLPT_Plane fl;
    memset(&fl, 0, sizeof fl);
    fl.n[1] = 1.0f; fl.restitution = 0.4f;
    RLPT_SetPlane(0, &fl);
    rain.burst = 8200;
    RLPT_Burst(er);
    int guard = 0;
    while (RLPT_LiveCount() < 8000 && guard++ < 1000) RLPT_Tick(1.0f / 60.0f);
    GT_Check(t, RLPT_LiveCount() >= 8000, "banco: >= 8000 vivas");
    double best = 1e9;
    for (int r = 0; r < 1000; r++) {
        double t0 = GT_NowMs();
        for (int k = 0; k < 10; k++) RLPT_Tick(1.0f / 60.0f);
        double per = (GT_NowMs() - t0) / 10.0;
        if (per < best) best = per;
    }
    printf("tick 8000+ vivas (min de 1000 tandas de 10): %.6f ms\n", best);
    GT_Budget(t, "RLPT_Tick 8000 vivas", best, 0.80);
}
#endif

int main(void)
{
    int rc = 0;
    {
        GTTester* t = GT_New("particles F0 exactos");
        tests_exactos(t);
        GT_Summary(t);
        rc |= GT_ExitCode(t);
        GT_Free(t);
    }
#if RLPT_MAX_PARTICLES == 1024
    {
        GTTester* t = GT_New("particles F0 golden");
        golden_run(t);
        GT_Summary(t);
        rc |= GT_ExitCode(t);
        GT_Free(t);
    }
#endif
    {
        GTTester* t = GT_New("particles F0 fuzz");
        fuzz_run(t);
        GT_Summary(t);
        rc |= GT_ExitCode(t);
        GT_Free(t);
    }
#if RLPT_MAX_PARTICLES >= 10240
    {
        GTTester* t = GT_New("particles F0 presupuesto");
        budget_run(t);
        GT_Summary(t);
        rc |= GT_ExitCode(t);
        GT_Free(t);
    }
#endif
    return rc;
}
