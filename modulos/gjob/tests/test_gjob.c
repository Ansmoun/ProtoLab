/* gjob — oráculo: determinismo, presupuesto, reducción en orden fijo */
#include "gjob.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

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

int main(void)
{
    printf("== gjob oráculo ==\n");

    /* 1. orden de ejecución = orden de declaración; reduce en el mismo orden */
    {
        GJConfig cfg = { 0, 0 };   /* sin presupuesto: corren todos */
        CHECK(GJ_Init(&cfg) == 0, "init");
        int ids[4];
        for (int i = 0; i < 4; i++) {
            GJJob j; memset(&j, 0, sizeof j);
            j.name = "s"; j.work = w_sum; j.user = (void *)(intptr_t)(i + 1);
            ids[i] = GJ_Define(&j);
            CHECK(ids[i] == i, "id secuencial");
        }
        CHECK(GJ_Count() == 4, "count");
        Ctx c; reset_ctx(&c);
        GJ_FrameBegin();
        CHECK(GJ_RunAll(&c) == 0, "runAll");
        CHECK(c.logN == 4 && c.log[0] == 1 && c.log[1] == 2 && c.log[2] == 3 && c.log[3] == 4,
              "orden de ejecución = declaración");
        CHECK(c.sum == 10, "suma");
        CHECK(GJ_Reduce(r_sum, &c, &c) == 0, "reduce");
        CHECK(c.reduceN == 4 && c.reduceLog[0] == 10 && c.reduceLog[3] == 40,
              "reduce en orden de declaración (10..40)");
        void *out = NULL;
        CHECK(GJ_Output(ids[2], &out) == 0 && *(int *)out == 30, "output O(1)");
        const GJStats *st = GJ_Stats();
        CHECK(st->ran == 4 && st->deferred == 0, "stats ran=4");
        GJ_Shutdown();
    }

    /* 2. prereq: padre antes que hijo; prereq no declarado antes = error */
    {
        GJConfig cfg = { 0, 0 };
        GJ_Init(&cfg);
        GJJob j; memset(&j, 0, sizeof j);
        j.name = "hijo"; j.work = w_sum; j.user = (void *)(intptr_t)1;
        j.prereq = 8;   /* base 1: nadie con id 7 aún */
        CHECK(GJ_Define(&j) == GJ_ERR_ARG, "prereq no declarado antes = ARG");
        j.prereq = 0;
        int padre = GJ_Define(&j);
        GJJob h; memset(&h, 0, sizeof h);
        h.name = "hijo2"; h.work = w_sum; h.user = (void *)(intptr_t)2;
        h.prereq = (uint32_t)padre + 1;   /* base 1 */
        int hijo = GJ_Define(&h);
        CHECK(hijo == padre + 1, "hijo tras padre");
        Ctx c; reset_ctx(&c);
        GJ_FrameBegin(); GJ_RunAll(&c);
        CHECK(c.log[0] == 1 && c.log[1] == 2, "padre ejecuta antes que hijo");
        GJ_Shutdown();
    }

    /* 3. presupuesto: aplaza en orden, contable, y NO ejecuta a los hijos de aplazados */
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
        h.work = w_sum; h.user = (void *)(intptr_t)9; h.cost = 1; h.prereq = 4;   /* base 1: depende del job id 3 (aplazado) */
        GJ_Define(&h);
        Ctx c; reset_ctx(&c);
        GJ_FrameBegin();
        CHECK(GJ_RunAll(&c) == 0, "runAll con presupuesto");
        const GJStats *st = GJ_Stats();
        CHECK(st->ran == 2, "solo caben 2 (cost 2+2 <= 5)");
        CHECK(st->deferred == 4, "3 aplazados por coste + 1 hijo de aplazado");
        CHECK(st->costUsed == 4, "costUsed = 4 de 5");
        CHECK(c.log[0] == 1 && c.log[1] == 2 && c.logN == 2, "aplazados conservan orden");
        CHECK(GJ_DeferredCount(0) == 0 && GJ_DeferredCount(2) == 1
              && GJ_DeferredCount(5) == 1, "aplazamientos por trabajo contables");
        GJ_Shutdown();
    }

    /* 4. determinismo memcmp: dos mundos gemelos, misma secuencia = mismo log */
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
        CHECK(memcmp(&a, &b, sizeof a) == 0, "mundos gemelos idénticos (memcmp)");
    }

    /* 5. errores y límites */
    {
        GJConfig cfg = { 3, 0 };
        CHECK(GJ_Init(&cfg) == 0, "init maxJobs=3");
        GJJob j; memset(&j, 0, sizeof j); j.work = w_nocx;
        CHECK(GJ_Define(&j) == 0 && GJ_Define(&j) == 1 && GJ_Define(&j) == 2,
              "3 definen");
        CHECK(GJ_Define(&j) == GJ_ERR_FULL, "4º = FULL");
        CHECK(GJ_Define(NULL) == GJ_ERR_ARG, "NULL = ARG");
        GJJob nw; memset(&nw, 0, sizeof nw); nw.name = "sin work";
        CHECK(GJ_Define(&nw) == GJ_ERR_ARG, "sin work = ARG");
        CHECK(GJ_Find("inexistente") == -1, "find inexistente");
        void *o;
        CHECK(GJ_Output(99, &o) == GJ_ERR_NOT_FOUND, "output id malo");
        CHECK(GJ_RunAll(NULL) == GJ_ERR_ARG, "run fuera de frame");
        GJJob sinNombre; memset(&sinNombre, 0, sizeof sinNombre);
        sinNombre.work = w_nocx; sinNombre.user = (void *)(intptr_t)5;
        int sn = GJ_Define(&sinNombre);
        (void)sn;
        GJ_FrameBegin();
        CHECK(GJ_RunAll(NULL) == 0, "ctx NULL permitido (work sin contexto)");
        CHECK(GJ_Stats()->ran == 3, "todos corren sin presupuesto");
        GJ_Shutdown();
        CHECK(GJ_Count() == -1, "count tras shutdown");
    }

    /* 6. defecto 256 y nombres */
    {
        GJConfig cfg = { 0, 0 };
        GJ_Init(&cfg);
        GJJob j; memset(&j, 0, sizeof j); j.work = w_sum; j.name = "alfa";
        int id = GJ_Define(&j);
        CHECK(GJ_Find("alfa") == id, "find por nombre");
        GJ_Shutdown();
        GJ_Init(&cfg);
        int last = -1;
        for (int i = 0; i < 256; i++) { GJJob k; memset(&k, 0, sizeof k);
                                        k.work = w_sum; last = GJ_Define(&k); }
        CHECK(last == 255, "defecto 256 trabajos");
        CHECK(GJ_Define(&j) == GJ_ERR_FULL, "257º = FULL");
        GJ_Shutdown();
    }

    printf("== %d/%d checks %s ==\n", g_checks - g_fail, g_checks,
           g_fail ? "FALLOS" : "ok");
    return g_fail ? 1 : 0;
}
