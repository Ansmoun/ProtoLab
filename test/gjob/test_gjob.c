/* test_gjob.c — ORÁCULO del módulo 26 sobre gtest (framework de la casa).
 *
 * Migración F0: mismos escenarios y checks que el oráculo clásico (37),
 * ahora contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode
 * decide). Nuevo: fuzz determinista 20k con invariantes de modelo por
 * frame, golden byte a byte del estado final
 * (../../test/gjob/golden/fuzz_estado_v1.bin) y presupuesto de RunAll como límite
 * duro (GT_Budget).
 *
 * BUG de la unidad F0 cazado por el fuzz (regresión incluida, invariantes
 * 59/60): GJStats.deferredTotal estaba documentado pero NUNCA se
 * actualizaba (campo muerto que telemetry consumiría) y Init no limpiaba
 * g_stats (estado rancio entre re-Init). Fix en gjob_core.c: el núcleo
 * acumula el aplazamiento global y Init parte de cero.
 */
#include "gjob.h"
#include "gtest.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* contexto compartido del oráculo */
typedef struct {
    int   log[64];      /* orden de ejecución: ids */
    int   logN;
    int   sum;          /* acumulador de reducción */
    int   reduceLog[64];/* orden de reducción */
    int   reduceN;
} Ctx;

static int w_sum(void *user, void *ctx, void **out)
{
    Ctx *c = (Ctx *)ctx;
    int v = (int)(intptr_t)user;
    c->log[c->logN++] = v;
    static int partials[16];       /* un parcial POR trabajo */
    partials[v & 15] = v * 10;
    *out = &partials[v & 15];
    c->sum += v;
    return 0;
}

static void r_sum(void *partial, void *user)
{
    Ctx *c = (Ctx *)user;
    c->reduceLog[c->reduceN++] = *(int *)partial;
}

static int w_nocx(void *user, void *ctx, void **out)
{
    (void)ctx; (void)out;
    return (int)(intptr_t)user;
}

static void reset_ctx(Ctx *c) { memset(c, 0, sizeof *c); }

/* ---------------------------------------------------------- oráculo 1:1 */

static void test_orden_y_reduce(GTTester* t)
{
    GJConfig cfg = { 0, 0 };   /* sin presupuesto: corren todos */
    GT_CheckEqI64(t, GJ_Init(&cfg), 0, "init");
    int ids[4];
    for (int i = 0; i < 4; i++) {
        GJJob j; memset(&j, 0, sizeof j);
        j.name = "s"; j.work = w_sum; j.user = (void *)(intptr_t)(i + 1);
        ids[i] = GJ_Define(&j);
        GT_CheckEqI64(t, ids[i], i, "id secuencial");
    }
    GT_CheckEqI64(t, GJ_Count(), 4, "count");
    Ctx c; reset_ctx(&c);
    GJ_FrameBegin();
    GT_CheckEqI64(t, GJ_RunAll(&c), 0, "runAll");
    GT_Check(t, c.logN == 4 && c.log[0] == 1 && c.log[1] == 2 && c.log[2] == 3
                  && c.log[3] == 4, "orden de ejecución = declaración");
    GT_CheckEqI64(t, c.sum, 10, "suma");
    GT_CheckEqI64(t, GJ_Reduce(r_sum, &c, &c), 0, "reduce");
    GT_Check(t, c.reduceN == 4 && c.reduceLog[0] == 10 && c.reduceLog[3] == 40,
             "reduce en orden de declaración (10..40)");
    void *out = NULL;
    GT_Check(t, GJ_Output(ids[2], &out) == 0 && *(int *)out == 30,
             "output O(1)");
    const GJStats *st = GJ_Stats();
    GT_Check(t, st->ran == 4 && st->deferred == 0, "stats ran=4");
    GJ_Shutdown();
}

static void test_prereq(GTTester* t)
{
    GJConfig cfg = { 0, 0 };
    GJ_Init(&cfg);
    GJJob j; memset(&j, 0, sizeof j);
    j.name = "hijo"; j.work = w_sum; j.user = (void *)(intptr_t)1;
    j.prereq = 8;   /* base 1: nadie con id 7 aún */
    GT_CheckEqI64(t, GJ_Define(&j), GJ_ERR_ARG,
                  "prereq no declarado antes = ARG");
    j.prereq = 0;
    int padre = GJ_Define(&j);
    GJJob h; memset(&h, 0, sizeof h);
    h.name = "hijo2"; h.work = w_sum; h.user = (void *)(intptr_t)2;
    h.prereq = (uint32_t)padre + 1;   /* base 1 */
    int hijo = GJ_Define(&h);
    GT_CheckEqI64(t, hijo, padre + 1, "hijo tras padre");
    Ctx c; reset_ctx(&c);
    GJ_FrameBegin(); GJ_RunAll(&c);
    GT_Check(t, c.log[0] == 1 && c.log[1] == 2, "padre ejecuta antes que hijo");
    GJ_Shutdown();
}

static void test_presupuesto(GTTester* t)
{
    GJConfig cfg = { 0, 5 };   /* presupuesto 5 unidades por frame */
    GJ_Init(&cfg);
    for (int i = 0; i < 5; i++) {
        GJJob j; memset(&j, 0, sizeof j);
        j.work = w_sum; j.user = (void *)(intptr_t)(i + 1);
        j.cost = 2;                       /* 5 solo alcanza para 2 */
        GJ_Define(&j);
    }
    /* hijo dependiente del job 1 (ya ejecutado) y del job 3 (aplazado) */
    GJJob h; memset(&h, 0, sizeof h);
    h.work = w_sum; h.user = (void *)(intptr_t)9; h.cost = 1; h.prereq = 4;
    GJ_Define(&h);
    Ctx c; reset_ctx(&c);
    GJ_FrameBegin();
    GT_CheckEqI64(t, GJ_RunAll(&c), 0, "runAll con presupuesto");
    const GJStats *st = GJ_Stats();
    GT_CheckEqU64(t, st->ran, 2, "solo caben 2 (cost 2+2 <= 5)");
    GT_CheckEqU64(t, st->deferred, 4,
                  "3 aplazados por coste + 1 hijo de aplazado");
    GT_CheckEqU64(t, st->costUsed, 4, "costUsed = 4 de 5");
    GT_Check(t, c.log[0] == 1 && c.log[1] == 2 && c.logN == 2,
             "aplazados conservan orden");
    GT_Check(t, GJ_DeferredCount(0) == 0 && GJ_DeferredCount(2) == 1
                  && GJ_DeferredCount(5) == 1,
             "aplazamientos por trabajo contables");
    GJ_Shutdown();
}

static void test_gemelos(GTTester* t)
{
    Ctx a, b; reset_ctx(&a); reset_ctx(&b);
    for (int w = 0; w < 2; w++) {
        GJConfig cfg = { 0, 7 };
        GJ_Init(&cfg);
        for (int i = 0; i < 6; i++) {
            GJJob j; memset(&j, 0, sizeof j);
            j.work = w_sum; j.user = (void *)(intptr_t)(i + 1); j.cost = 2;
            GJ_Define(&j);
        }
        Ctx *c = w ? &b : &a;
        GJ_FrameBegin(); GJ_RunAll(c); GJ_Reduce(r_sum, c, c);
        GJ_Shutdown();
    }
    GT_Check(t, memcmp(&a, &b, sizeof a) == 0,
             "mundos gemelos idénticos (memcmp)");
}

static void test_errores(GTTester* t)
{
    GJConfig cfg = { 3, 0 };
    GT_CheckEqI64(t, GJ_Init(&cfg), 0, "init maxJobs=3");
    GJJob j; memset(&j, 0, sizeof j); j.work = w_nocx;
    GT_Check(t, GJ_Define(&j) == 0 && GJ_Define(&j) == 1 && GJ_Define(&j) == 2,
             "3 definen");
    GT_CheckEqI64(t, GJ_Define(&j), GJ_ERR_FULL, "4º = FULL");
    GT_CheckEqI64(t, GJ_Define(NULL), GJ_ERR_ARG, "NULL = ARG");
    GJJob nw; memset(&nw, 0, sizeof nw); nw.name = "sin work";
    GT_CheckEqI64(t, GJ_Define(&nw), GJ_ERR_ARG, "sin work = ARG");
    GT_CheckEqI64(t, GJ_Find("inexistente"), -1, "find inexistente");
    void *o;
    GT_CheckEqI64(t, GJ_Output(99, &o), GJ_ERR_NOT_FOUND, "output id malo");
    GT_CheckEqI64(t, GJ_RunAll(NULL), GJ_ERR_ARG, "run fuera de frame");
    GJJob sinNombre; memset(&sinNombre, 0, sizeof sinNombre);
    sinNombre.work = w_nocx; sinNombre.user = (void *)(intptr_t)5;
    int sn = GJ_Define(&sinNombre);
    (void)sn;
    GJ_FrameBegin();
    GT_CheckEqI64(t, GJ_RunAll(NULL), 0, "ctx NULL permitido (work sin contexto)");
    GT_CheckEqU64(t, GJ_Stats()->ran, 3, "todos corren sin presupuesto");
    GJ_Shutdown();
    GT_CheckEqI64(t, GJ_Count(), -1, "count tras shutdown");
}

static void test_defecto_256(GTTester* t)
{
    GJConfig cfg = { 0, 0 };
    GJ_Init(&cfg);
    GJJob j; memset(&j, 0, sizeof j); j.work = w_sum; j.name = "alfa";
    int id = GJ_Define(&j);
    GT_CheckEqI64(t, GJ_Find("alfa"), id, "find por nombre");
    GJ_Shutdown();
    GJ_Init(&cfg);
    int last = -1;
    for (int i = 0; i < 256; i++) { GJJob k; memset(&k, 0, sizeof k);
                                    k.work = w_sum; last = GJ_Define(&k); }
    GT_CheckEqI64(t, last, 255, "defecto 256 trabajos");
    GT_CheckEqI64(t, GJ_Define(&j), GJ_ERR_FULL, "257º = FULL");
    GJ_Shutdown();
}

/* ------------------------------------------- fuzz con modelo + golden --- */

/* Modelo EXACTO del scheduler (docs/DISENO.md): ejecución en orden de
 * declaración con prereq-pendiente y presupuesto; invariantes verificadas
 * por frame contra lo que reporta el núcleo. Costes y prereq BINARIOS
 * (tablas, sin deriva). */
#define F_MAXJOBS 256

typedef struct {
    /* lo que ve el work/reduce */
    int  log[F_MAXJOBS];
    int  logN;
    int  reduceLog[F_MAXJOBS];
    int  reduceN;
    int  partials[F_MAXJOBS];
    /* modelo */
    uint32_t cost[F_MAXJOBS];
    uint32_t prereq[F_MAXJOBS];   /* 0 = sin prereq; si no, id+1 */
    uint64_t deferredTotal[F_MAXJOBS];
    uint64_t dtPrev[F_MAXJOBS];
    bool     ranModel[F_MAXJOBS]; /* ran esta frame (modelo) */
    bool     ranLast[F_MAXJOBS];  /* ran la última frame (para queries) */
    uint32_t nJobs;
    uint32_t budget;
    bool     frameViva;
    bool     inFrame;   /* contrato del nucleo: define prohibido dentro */
} FCtx;

static int f_work(void *user, void *ctx, void **out)
{
    FCtx *f = (FCtx *)ctx;
    int v = (int)(intptr_t)user;      /* id + 1 */
    if (f->logN < F_MAXJOBS) f->log[f->logN++] = v;
    f->partials[v - 1] = v * 10;
    *out = &f->partials[v - 1];
    return 0;
}

static void f_reduce(void *partial, void *user)
{
    FCtx *f = (FCtx *)user;
    if (f->reduceN < F_MAXJOBS) f->reduceLog[f->reduceN++] = *(int *)partial;
}

static void f_reset(FCtx *f, uint32_t budget)
{
    memset(f, 0, sizeof *f);
    f->budget = budget;
}

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso;
    FCtx *f = (FCtx *)ud;
    uint32_t op = a % 10;

    if (op <= 5) { /* definir trabajo (fase de setup) */
        GJJob j; memset(&j, 0, sizeof j);
        j.work = f_work;
        if (f->inFrame) {
            /* contrato: no se define dentro del frame vivo */
            if (GJ_Define(&j) != GJ_ERR_ARG) return 61;
            return 0;
        }
        if (f->nJobs >= F_MAXJOBS) {
            if (GJ_Define(&j) != GJ_ERR_FULL) return 40;
            return 0;
        }
        uint32_t cost = a % 5;
        uint32_t prereq = (f->nJobs > 0) ? (b % f->nJobs) + 1u : 0u;
        j.user = (void *)(intptr_t)(f->nJobs + 1);
        j.cost = cost;
        j.prereq = prereq;
        int id = GJ_Define(&j);
        if (id != (int)f->nJobs) return 41;
        f->cost[id] = cost;
        f->prereq[id] = prereq;
        f->nJobs++;
        return 0;
    }

    if (op == 6 || op == 7 || op == 8) { /* frame completa: begin+run+reduce */
        f->logN = 0; f->reduceN = 0;
        memset(f->ranModel, 0, sizeof f->ranModel);
        GJ_FrameBegin();
        if (GJ_RunAll(f) != 0) return 42;

        /* simulación del modelo, misma pasada */
        uint32_t left = f->budget;
        uint32_t ran = 0, deferred = 0;
        int idsRan[F_MAXJOBS], nRan = 0;
        for (uint32_t i = 0; i < f->nJobs; i++) {
            bool aplazado;
            if (f->prereq[i] != 0 && !f->ranModel[f->prereq[i] - 1]) {
                aplazado = true;
            } else if (f->budget && f->cost[i] > left) {
                aplazado = true;
            } else {
                aplazado = false;
            }
            if (aplazado) {
                deferred++;
                f->deferredTotal[i]++;
            } else {
                f->ranModel[i] = true;
                left -= f->budget ? f->cost[i] : 0;
                idsRan[nRan++] = (int)i + 1;
                ran++;
            }
        }
        const GJStats *st = GJ_Stats();
        if (st->ran != ran) return 43;
        if (st->deferred != deferred) return 44;
        if (st->costUsed != (f->budget ? f->budget - left : 0)) return 45;
        if (ran + deferred != f->nJobs) return 46;
        /* orden de ejecución = declaración (solo ejecutados, en orden) */
        if (f->logN != nRan) return 47;
        for (int k = 0; k < nRan; k++)
            if (f->log[k] != idsRan[k]) return 48;
        /* prereq: si i corrió, su prereq corrió antes */
        for (uint32_t i = 0; i < f->nJobs; i++)
            if (f->ranModel[i] && f->prereq[i] != 0
                && !f->ranModel[f->prereq[i] - 1]) return 49;

        if (GJ_Reduce(f_reduce, f, f) != 0) return 50;
        if (f->reduceN != nRan) return 51;
        for (int k = 0; k < nRan; k++)
            if (f->reduceLog[k] != idsRan[k] * 10) return 52;

        /* deferredTotal por trabajo = delta exacto del modelo; y el
         * acumulado GLOBAL de stats = suma de los por-trabajo (regresión
         * del campo muerto) */
        uint64_t sumaDt = 0;
        for (uint32_t i = 0; i < f->nJobs; i++) {
            uint64_t want = f->dtPrev[i]
                            + (f->ranModel[i] ? 0u : 1u);
            if (GJ_DeferredCount((int)i) != want) return 53;
            f->dtPrev[i] = GJ_DeferredCount((int)i);
            f->ranLast[i] = f->ranModel[i];
            sumaDt += f->dtPrev[i];
        }
        if (st->deferredTotal != sumaDt) return 59;
        f->frameViva = true;
        f->inFrame = true;
        return 0;
    }

    if (op == 9) { /* Shutdown + re-Init: presupuesto de nuevo, sin estado */
        uint32_t budget = f->budget;
        GJ_Shutdown();
        GJConfig cfg = { 0, budget };
        if (GJ_Init(&cfg) != 0) return 54;
        if (GJ_Count() != 0) return 55;
        if (GJ_Stats()->deferredTotal != 0) return 60; /* sin rancio */
        f_reset(f, budget);
        return 0;
    }

    /* op restante: consultas O(1) coherentes con el modelo */
    if (f->nJobs == 0) return 0;
    int id = (int)(b % f->nJobs);
    if (GJ_DeferredCount(id) != f->deferredTotal[id]) return 56;
    if (f->frameViva) {
        void *o = NULL;
        int rc = GJ_Output(id, &o);
        if (f->ranLast[id]) {
            if (rc != 0 || o != &f->partials[id]) return 57;
        } else if (rc != GJ_ERR_NOT_FOUND) {
            return 58;
        }
    }
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("gjob oráculo");

    test_orden_y_reduce(t);
    test_prereq(t);
    test_presupuesto(t);
    test_gemelos(t);
    test_errores(t);
    test_defecto_256(t);

    /* fuzz 20k con modelo + golden del estado final + presupuesto duro */
    {
        FCtx f;
        f_reset(&f, 37); /* presupuesto fijo: aplaza y arrastra prereqs */
        GJConfig cfg = { 0, 37 };
        GT_CheckEqI64(t, GJ_Init(&cfg), 0, "init del fuzz");
        GT_Fuzz(t, "gjob", 0x6A4A50u, 20000u, f_op, &f);

        /* golden byte a byte del estado final: stats + deferredTotal por
         * trabajo + último log de ejecución y de reducción */
        uint8_t buf[8192];
        size_t off = 0;
        const uint32_t magic = 0x474A4631u; /* "GJF1" */
        memcpy(buf + off, &magic, sizeof magic);
        off += sizeof magic;
        const GJStats *st = GJ_Stats();
        if (st) {
            memcpy(buf + off, st, sizeof *st);
            off += sizeof *st;
        } else {
            GJStats cero; memset(&cero, 0, sizeof cero);
            memcpy(buf + off, &cero, sizeof cero);
            off += sizeof cero;
        }
        uint32_t n = f.nJobs;
        memcpy(buf + off, &n, sizeof n);
        off += sizeof n;
        for (uint32_t i = 0; i < n; i++) {
            uint64_t dt = GJ_DeferredCount((int)i);
            memcpy(buf + off, &dt, sizeof dt);
            off += sizeof dt;
        }
        int32_t logN = f.logN, reduceN = f.reduceN;
        memcpy(buf + off, &logN, sizeof logN);
        off += sizeof logN;
        for (int k = 0; k < logN; k++) {
            memcpy(buf + off, &f.log[k], sizeof(int));
            off += sizeof(int);
        }
        memcpy(buf + off, &reduceN, sizeof reduceN);
        off += sizeof reduceN;
        for (int k = 0; k < reduceN; k++) {
            memcpy(buf + off, &f.reduceLog[k], sizeof(int));
            off += sizeof(int);
        }
        GT_Golden(t, "../../test/gjob/golden/fuzz_estado_v1.bin", buf, off);
        GJ_Shutdown();
    }

    /* presupuesto: RunAll de 256 trabajos <= 0.05 ms (límite duro) */
    {
        GJConfig cfg = { 0, 0 };
        GT_CheckEqI64(t, GJ_Init(&cfg), 0, "init del banco");
        for (int i = 0; i < 256; i++) {
            GJJob j; memset(&j, 0, sizeof j);
            j.work = w_nocx; j.user = (void *)(intptr_t)(i + 1); j.cost = 1;
            GT_CheckEqI64(t, GJ_Define(&j), i, "job del banco");
        }
        const int FRAMES = 2000;
        double t0 = GT_NowMs();
        for (int i = 0; i < FRAMES; i++) {
            GJ_FrameBegin();
            GJ_RunAll(NULL);
        }
        double porFrame = (GT_NowMs() - t0) / FRAMES;
        printf("presupuesto: RunAll 256 trabajos = %.4f ms/frame "
               "(contrato <= 0.05)\n", porFrame);
        GT_Budget(t, "RunAll 256 trabajos", porFrame, 0.05);
        GJ_Shutdown();
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
