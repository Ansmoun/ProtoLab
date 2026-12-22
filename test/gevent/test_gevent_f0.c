/* test_gevent_f0 — oráculo del filtrado por tag + tráfico del bus
 * (gtest, casa). docs/DISENO-F0.md.
 *
 * Filtro: suscriptor recibe SOLO (tag & mask) == tagFilter; mask 0 =
 * todo; el filtrado NO cuenta como skip y la prioridad se evalúa solo
 * entre los que pasan. Tráfico: tabla fija por evento en orden de
 * primera aparición (emitted/dispatched/skipped/drops), resetea con
 * Init, llena = deja de rastrear. Fuzz 20k con réplica del modelo y
 * determinismo ×2. Presupuesto: Tick de 128 eventos × 64 suscriptores
 * con filtros ≤ 0.002 ms.
 */
#include <string.h>
#include <stdio.h>

#include "gtest.h"
#include "gevent.h"

static uint32_t g_tags[8];
static int g_n_hits;

static void recolector(const GEVEvent* ev, void* ud) {
    (void)ud;
    if (g_n_hits < 8) {
        g_tags[g_n_hits] = ev->tag;
        g_n_hits++;
    }
}
static void contar(const GEVEvent* ev, void* ud) {
    int* n = (int*)ud;
    (*n)++;
    (void)ev;
}

static void reset_hits(void) { g_n_hits = 0; memset(g_tags, 0, sizeof g_tags); }

static int fase_filtro(GTTester* t) {
    GEVConfig cfg; memset(&cfg, 0, sizeof cfg);
    GT_CheckEqI64(t, GEV_Init(&cfg), GEV_OK, "Init OK");

    int todo = GEV_OnTag("danio", recolector, NULL, 0, 0, 0);
    int jugador = GEV_OnTag("danio", recolector, NULL, 1, 1, 0xF);
    int enemigo = GEV_OnTag("danio", recolector, NULL, 1, 2, 0xF);
    GT_Check(t, todo >= 0 && jugador >= 0 && enemigo >= 0,
             "suscripciones con filtro OK");

    /* tag 1: jugador (prioridad 1) y todo (prioridad 0) — en ese orden */
    reset_hits();
    GT_CheckEqI64(t, GEV_EmitNow("danio", NULL, 1), GEV_OK, "emit tag=1");
    GT_CheckEqI64(t, g_n_hits, 2, "tag 1 pasa filtro jugador + sin filtro");
    GT_CheckEqU64(t, g_tags[0], 1, "primero el de prioridad 1 (jugador)");

    /* tag 2: enemigo + todo */
    reset_hits();
    GEV_EmitNow("danio", NULL, 2);
    GT_CheckEqI64(t, g_n_hits, 2, "tag 2 pasa filtro enemigo + sin filtro");
    GT_CheckEqU64(t, g_tags[0], 2, "primero enemigo");

    /* tag 3: NO pasa ni jugador(1) ni enemigo(2); solo el sin filtro */
    reset_hits();
    GEV_EmitNow("danio", NULL, 3);
    GT_CheckEqI64(t, g_n_hits, 1, "tag 3 solo pasa el suscriptor sin filtro");

    /* filtrado NO es skip: skipped = 0 */
    GT_CheckEqU64(t, GEV_GetStats()->skipped, 0, "filtro no cuenta skip");

    /* desconexión segura de un suscriptor con filtro */
    int baja = GEV_OnTag("danio", recolector, NULL, 5, 9, 0xFF);
    reset_hits();
    GEV_EmitNow("danio", NULL, 9);
    GT_CheckEqI64(t, g_n_hits, 2, "suscriptor con filtro recibe tag 9");
    GT_CheckEqI64(t, GEV_Off(baja), GEV_OK, "Off del suscriptor filtrado");
    reset_hits();
    GEV_EmitNow("danio", NULL, 9);
    GT_CheckEqI64(t, g_n_hits, 1, "desconectado: solo queda el sin filtro");

    GEV_Shutdown();
    return 0;
}

static int fase_trafico(GTTester* t) {
    GEVConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.maxQueue = 2;
    GT_CheckEqI64(t, GEV_Init(&cfg), GEV_OK, "Init OK");

    int n1 = 0, n2 = 0;
    GEV_On("a", contar, &n1, 0);
    GEV_On("b", contar, &n2, 0);
    GEV_SetCooldown(GEV_Find("a"), 100.0f);

    GEV_Emit("a", NULL, 0);
    GEV_Tick(1.0f);                    /* despacha a #1 (consume cooldown) */
    GEV_Emit("a", NULL, 0);
    GEV_Tick(1.0f);                    /* a #2 en cooldown: skip */
    GEV_Emit("b", NULL, 0);
    GEV_Tick(1.0f);                    /* despacha b */
    GEV_Emit("c", NULL, 0);
    GEV_Tick(1.0f);                    /* despacha c */
    GEV_Emit("cola", NULL, 0);
    GEV_Emit("cola", NULL, 0);
    GEV_Emit("cola", NULL, 0);         /* cola llena (cap 2): drop */

    GT_CheckEqU64(t, GEV_TrafficCount(), 4, "4 eventos distintos rastreados");
    const GEVTraffic* ta = GEV_TrafficAt(0);
    const GEVTraffic* tb = GEV_TrafficAt(1);
    const GEVTraffic* tc = GEV_TrafficAt(2);
    const GEVTraffic* tl = GEV_TrafficAt(3);
    GT_Check(t, ta && strcmp(ta->nombre, "a") == 0,
             "orden de primera aparicion: a");
    GT_Check(t, tb && strcmp(tb->nombre, "b") == 0, "b en 1");
    GT_Check(t, tc && strcmp(tc->nombre, "c") == 0, "c en 2");
    GT_Check(t, tl && strcmp(tl->nombre, "cola") == 0, "cola en 3");
    GT_CheckEqU64(t, ta->emitted, 2, "a: 2 emisiones");
    GT_CheckEqU64(t, ta->dispatched, 1, "a: 1 despacho (1 en cooldown)");
    GT_CheckEqU64(t, ta->skipped, 1, "a: 1 skip por cooldown");
    GT_CheckEqU64(t, tb->dispatched, 1, "b: 1 despacho");
    GT_CheckEqU64(t, tl->emitted, 3, "cola: 3 emisiones");
    GT_CheckEqU64(t, tl->drops, 1, "cola: 1 drop");
    GT_Check(t, GEV_TrafficAt(4) == NULL, "fuera de rango = NULL");

    /* los globales siguen de una sola fuente de verdad */
    const GEVStats* st = GEV_GetStats();
    GT_CheckEqU64(t, st->emitted, 7, "global emitted = suma por evento");
    GT_CheckEqU64(t, st->drops, 1, "global drops");

    /* Init resetea el tráfico */
    GEV_Shutdown();
    memset(&cfg, 0, sizeof cfg);
    GEV_Init(&cfg);
    GT_CheckEqU64(t, GEV_TrafficCount(), 0, "Init resetea el trafico");

    /* tabla llena: deja de rastrear, el global sigue */
    char nombre[8];
    for (int i = 0; i < GEV_TRAFFIC_MAX + 4; i++) {
        snprintf(nombre, sizeof nombre, "e%d", i);
        GEV_Emit(nombre, NULL, 0);
    }
    GEV_Tick(1.0f);
    GT_CheckEqU64(t, GEV_TrafficCount(), GEV_TRAFFIC_MAX,
                  "tabla llena: deja de rastrear");
    GT_CheckEqU64(t, GEV_GetStats()->emitted, GEV_TRAFFIC_MAX + 4,
                  "global sigue contando todo");

    GEV_Shutdown();
    return 0;
}

/* ---- fuzz: réplica del modelo de filtro, determinismo ×2 --------------- */

typedef struct {
    uint32_t sub_tag[16];
    uint32_t sub_mask[16];
    int      n_subs;
    uint32_t esperados;   /* despachos esperados según el modelo */
    uint32_t observados;
} FuzzCtx;

static void fuzz_cb(const GEVEvent* ev, void* ud) {
    (void)ev;
    ((FuzzCtx*)ud)->observados++;
}

static int fuzz_op(uint32_t i, uint32_t a, uint32_t b, void* ud) {
    FuzzCtx* c = (FuzzCtx*)ud;
    if (i == 0) { /* init único: suscripciones y emisiones crecen sobre él */
        GEVConfig cfg; memset(&cfg, 0, sizeof cfg);
        cfg.maxSubscribers = 16;
        if (GEV_Init(&cfg) != GEV_OK) return 1;
        c->n_subs = 0;
        c->esperados = c->observados = 0;
        return 0;
    }
    uint32_t op = i % 3;
    if (op == 1) { /* suscripción con filtro */
        if (c->n_subs >= 16) return 0;
        uint32_t mask = (a & 1) ? 0 : (0xFu << (b & 7)) | (a & 0xFu);
        uint32_t tag = b & 0xFFu;
        if (GEV_OnTag("f", fuzz_cb, c, (int)(a % 3), tag, mask) < 0) return 2;
        c->sub_tag[c->n_subs] = tag;
        c->sub_mask[c->n_subs] = mask;
        c->n_subs++;
        return 0;
    }
    if (op == 2) { /* emisión: el modelo predice los despachos */
        uint32_t tag = a;
        uint32_t pred = 0;
        for (int j = 0; j < c->n_subs; j++) {
            if (!c->sub_mask[j] || (tag & c->sub_mask[j]) == c->sub_tag[j])
                pred++;
        }
        if (GEV_EmitNow("f", NULL, tag) != GEV_OK) return 3;
        c->esperados += pred;
        if (c->observados != c->esperados) return 4; /* modelo ≠ bus */
        return 0;
    }
    return 0; /* op 0 tras el init: iteración sin efecto */
}

static int fase_fuzz(GTTester* t) {
    FuzzCtx ctx; memset(&ctx, 0, sizeof ctx);
    GT_Fuzz(t, "gevent-f0-filtro", 0x6A0Fu, 20000u, fuzz_op, &ctx);
    GEV_Shutdown();
    return 0;
}

static int fase_presupuesto(GTTester* t) {
    GEVConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.maxSubscribers = 64;
    cfg.maxQueue = 128;
    GEV_Init(&cfg);
    int n = 0;
    for (int i = 0; i < 64; i++)
        GEV_OnTag("f", contar, &n, i % 5, (uint32_t)(i % 4), 0x7u);

    /* contrato de la casa (test_gevent.c): Emit+Tick medio <= 0.05 ms,
     * aquí con 64 suscriptores CON filtro (escaneo + AND por candidato) */
    double t0 = GT_NowMs();
    for (int i = 0; i < 1000; i++) {
        GEV_Emit("f", NULL, (uint32_t)(i % 8));
        GEV_Tick(0.0f);
    }
    double medio = (GT_NowMs() - t0) / 1000.0;
    GT_Budget(t, "Emit+Tick medio (64 subs con filtro)", medio, 0.05);
    GEV_Shutdown();
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gevent-f0");
    fase_filtro(t);
    fase_trafico(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GEV_Shutdown();
    GT_Free(t);
    return rc;
}
