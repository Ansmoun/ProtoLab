/* fuzz_gdraw.c — fuzz determinista (gtest) de gdraw: 12000 iteraciones
 * LCG con MODELO ESPEJO del pool (región persistente al frente con ids
 * estables, región instantánea detrás, Borra = compactación por
 * desplazamiento (orden de alta estable), BeginFrame limpia solo instantáneas) e invariantes POR
 * ITERACIÓN: Count, orden y contenido exacto de cada prim vía GetPrim,
 * stats de frame y acumulados. Golden byte a byte del estado final.
 * Sale 0 solo si TODO pasó. */
#include "../../modulos/gdraw/src/gdraw.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define ITERS 12000u

typedef struct {
    GDRPrim pers[GDR_MAX_PRIMS];
    int     nPers;
    GDRPrim inst[GDR_MAX_PRIMS];
    int     nInst;
    uint32_t nextId;
    uint64_t addedTotal, droppedTotal;
    uint32_t droppedFrame;
    uint8_t  snap[GDR_MAX_PRIMS * 140 + 8];
    int      snapLen;
} Ctx;

static void du32(uint8_t *b, int *n, uint32_t v)
{
    b[(*n)++] = (uint8_t)v; b[(*n)++] = (uint8_t)(v >> 8);
    b[(*n)++] = (uint8_t)(v >> 16); b[(*n)++] = (uint8_t)(v >> 24);
}

static void df32(uint8_t *b, int *n, float f)
{
    uint32_t v;
    memcpy(&v, &f, 4);
    du32(b, n, v);
}

static void dump_prim(uint8_t *b, int *n, const GDRPrim *p)
{
    du32(b, n, (uint32_t)p->type);
    du32(b, n, (uint32_t)(p->persistente | ((uint32_t)p->depthTest << 8) |
                          ((uint32_t)p->r << 16) | ((uint32_t)p->g << 24)));
    du32(b, n, (uint32_t)p->b);
    for (int k = 0; k < 3; k++) df32(b, n, p->a[k]);
    for (int k = 0; k < 3; k++) df32(b, n, p->b2[k]);
    for (int k = 0; k < 9; k++) df32(b, n, p->ejes[k]);
    df32(b, n, p->radio);
    du32(b, n, (uint32_t)p->segmentos);
    du32(b, n, p->id);
    for (int k = 0; k < GDR_MAX_TEXT; k++) b[(*n)++] = (uint8_t)p->texto[k];
}

/* alta en el modelo (devuelve 0 ok, -1 lleno) */
static int modelo_alta(Ctx *c, const GDRPrim *p, int persistente)
{
    if (c->nPers + c->nInst >= GDR_MAX_PRIMS) return -1;
    GDRPrim q = *p;
    q.persistente = (uint8_t)(persistente ? 1 : 0);
    if (persistente) {
        q.id = ++c->nextId;
        c->pers[c->nPers++] = q;
    } else {
        q.id = 0;
        c->inst[c->nInst++] = q;
    }
    c->addedTotal++;
    return 0;
}

static float rnd_f(uint32_t *r, float lo, float hi)
{
    *r = *r * 1664525u + 1013904223u;
    return lo + (float)(*r % 1000u) / 1000.0f * (hi - lo);
}

static int fuzz_iter(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    Ctx *c = (Ctx *)ud;
    uint32_t r = a ^ (b * 2654435761u) ^ 0x11DA40u;

    int ops = (int)(r % 12u) + 1;
    for (int op = 0; op < ops; op++) {
        r = r * 1664525u + 1013904223u;
        GDRPrim d;
        memset(&d, 0, sizeof d);
        int rr = (int)(r % 256u), gg = (int)((r >> 8) % 256u),
            bb = (int)((r >> 16) % 256u);
        d.r = (uint8_t)rr; d.g = (uint8_t)gg; d.b = (uint8_t)bb;
        int tipo = (int)((r >> 5) % 5u);
        d.type = tipo;
        switch (tipo) {
        case 0:
            d.a[0] = rnd_f(&r, -10, 10); d.a[1] = rnd_f(&r, -10, 10);
            d.a[2] = rnd_f(&r, -10, 10);
            d.b2[0] = rnd_f(&r, -10, 10); d.b2[1] = rnd_f(&r, -10, 10);
            d.b2[2] = rnd_f(&r, -10, 10);
            break;
        case 1:
            d.a[0] = -1; d.a[1] = -2; d.a[2] = -3;
            d.b2[0] = 1; d.b2[1] = 2; d.b2[2] = 3;
            break;
        case 2:
            d.a[0] = rnd_f(&r, -5, 5); d.a[1] = 0; d.a[2] = 0;
            d.b2[0] = 1; d.b2[1] = 1; d.b2[2] = 1;
            d.ejes[0] = 1; d.ejes[4] = 1; d.ejes[8] = 1;
            break;
        case 3:
            d.a[0] = rnd_f(&r, -5, 5); d.a[1] = rnd_f(&r, -5, 5);
            d.a[2] = rnd_f(&r, -5, 5);
            d.radio = 1.0f;
            d.segmentos = (int)((r >> 3) % 16u) + 3;
            d.b2[0] = 1.0f;
            break;
        default:
            d.a[0] = 0; d.a[1] = 0; d.a[2] = 5;
            memcpy(d.texto, "fuzz", 5);
            break;
        }
        int persistente = (int)((r >> 7) & 1u);
        int rc;
        if (tipo == 0)
            rc = persistente
                     ? GDR_LineaP(d.a[0], d.a[1], d.a[2], d.b2[0], d.b2[1],
                                  d.b2[2], rr, gg, bb)
                     : GDR_Linea(d.a[0], d.a[1], d.a[2], d.b2[0], d.b2[1],
                                 d.b2[2], rr, gg, bb);
        else if (tipo == 1)
            rc = persistente ? GDR_AABBP(-1, -2, -3, 1, 2, 3, rr, gg, bb)
                             : GDR_AABB(-1, -2, -3, 1, 2, 3, rr, gg, bb);
        else if (tipo == 2) {
            float ej[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
            rc = persistente
                     ? GDR_OBBP(d.a[0], 0, 0, 1, 1, 1, ej, rr, gg, bb)
                     : GDR_OBB(d.a[0], 0, 0, 1, 1, 1, ej, rr, gg, bb);
        } else if (tipo == 3)
            rc = persistente
                     ? GDR_EsferaP(d.a[0], d.a[1], d.a[2], 1, d.segmentos, rr,
                                   gg, bb)
                     : GDR_Esfera(d.a[0], d.a[1], d.a[2], 1, d.segmentos, rr,
                                  gg, bb);
        else
            rc = persistente ? GDR_TextoP(0, 0, 5, "fuzz", rr, gg, bb)
                             : GDR_Texto(0, 0, 5, "fuzz", rr, gg, bb);

        int mrc = modelo_alta(c, &d, persistente);
        if (mrc != 0) {
            if (rc != GDR_ERR_FULL) {
                printf("fuzz caso %u: motor aceptó con pool lleno\n", caso);
                return 1;
            }
            c->droppedFrame++;
            c->droppedTotal++;
        } else if (rc < 0) {
            printf("fuzz caso %u: motor rechazó con sitio (rc=%d)\n", caso, rc);
            return 2;
        }

        /* borra ocasional de un id persistente del modelo */
        if (persistente && c->nPers > 2 && (r & 3u) == 0u) {
            uint32_t idV = c->pers[(r >> 2) % (uint32_t)c->nPers].id;
            int pos = -1;
            for (int i = 0; i < c->nPers; i++)
                if (c->pers[i].id == idV) { pos = i; break; }
            if (GDR_Borra(idV) != GDR_OK) {
                printf("fuzz caso %u: Borra(%u) falló\n", caso, idV);
                return 3;
            }
            memmove(c->pers + pos, c->pers + pos + 1,
                    sizeof(GDRPrim) * (size_t)(c->nPers - 1 - pos));
            c->nPers--;
        }
    }

    /* BeginFrame periódico: limpia solo instantáneas */
    if (caso % 7u == 0u) {
        GDR_BeginFrame();
        c->nInst = 0;
        c->droppedFrame = 0;
    }

    /* invariantes por iteración */
    if (GDR_Count() != c->nPers + c->nInst) {
        printf("fuzz caso %u: Count %d != modelo %d | motor(pers=%u inst=%u) "
               "modelo(nPers=%d nInst=%d)\n",
               caso, GDR_Count(), c->nPers + c->nInst,
               GDR_Stats()->persistentes, GDR_Stats()->instantaneas, c->nPers,
               c->nInst);
        int nm = GDR_Count();
        for (int j = 0; j < nm || j < c->nPers + c->nInst; j++) {
            GDRPrim q;
            if (j < nm) {
                GDR_GetPrim(j, &q);
            } else {
                memset(&q, 0xff, sizeof q);
            }
            const GDRPrim *mm = j < c->nPers
                                    ? &c->pers[j]
                                    : (j < c->nPers + c->nInst
                                           ? &c->inst[j - c->nPers]
                                           : NULL);
            if (mm)
                printf("  [%2d] motor(t=%d p=%d id=%3u r=%3u) modelo(t=%d "
                       "p=%d id=%3u r=%3u)\n",
                       j, q.type, q.persistente, q.id, q.r, mm->type,
                       mm->persistente, mm->id, mm->r);
            else
                printf("  [%2d] motor(t=%d p=%d id=%3u r=%3u) modelo(--)\n", j,
                       q.type, q.persistente, q.id, q.r);
        }
        return 4;
    }
    for (int i = 0; i < c->nPers + c->nInst; i++) {
        GDRPrim p;
        if (GDR_GetPrim(i, &p) != GDR_OK) {
            printf("fuzz caso %u: GetPrim(%d) falló\n", caso, i);
            return 5;
        }
        const GDRPrim *m = i < c->nPers ? &c->pers[i] : &c->inst[i - c->nPers];
        if (p.type != m->type || p.persistente != m->persistente ||
            p.r != m->r || p.g != m->g || p.b != m->b || p.id != m->id ||
            memcmp(p.a, m->a, sizeof p.a) != 0 ||
            memcmp(p.b2, m->b2, sizeof p.b2) != 0 ||
            memcmp(p.texto, m->texto, sizeof p.texto) != 0) {
            printf("fuzz caso %u: prim %d no cuadra: motor(t=%d pers=%d id=%u "
                   "r=%d) modelo(t=%d pers=%d id=%u r=%d) | motor(pers=%u "
                   "inst=%u) modelo(nPers=%d nInst=%d)\n",
                   caso, i, p.type, p.persistente, p.id, p.r, m->type,
                   m->persistente, m->id, m->r, GDR_Stats()->persistentes,
                   GDR_Stats()->instantaneas, c->nPers, c->nInst);
            for (int j = 0; j < i + 4 && j < c->nPers + c->nInst; j++) {
                GDRPrim q;
                GDR_GetPrim(j, &q);
                const GDRPrim *mm =
                    j < c->nPers ? &c->pers[j] : &c->inst[j - c->nPers];
                printf("  [%2d] motor(t=%d p=%d id=%3u r=%3u) modelo(t=%d p=%d "
                       "id=%3u r=%3u)%s\n",
                       j, q.type, q.persistente, q.id, q.r, mm->type,
                       mm->persistente, mm->id, mm->r,
                       (q.type != mm->type || q.persistente != mm->persistente ||
                        q.id != mm->id || q.r != mm->r)
                           ? "  <-- DIVERGE"
                           : "");
            }
            return 6;
        }
    }
    const GDRStats *st = GDR_Stats();
    if (st->instantaneas != (uint32_t)c->nInst ||
        st->persistentes != (uint32_t)c->nPers ||
        st->addedTotal != c->addedTotal ||
        st->droppedTotal != c->droppedTotal ||
        st->dropped != c->droppedFrame) {
        printf("fuzz caso %u: stats no cuadran\n", caso);
        return 7;
    }

    /* snapshot del estado final */
    c->snapLen = 0;
    du32(c->snap, &c->snapLen, (uint32_t)GDR_Count());
    for (int i = 0; i < GDR_Count(); i++) {
        GDRPrim p;
        GDR_GetPrim(i, &p);
        dump_prim(c->snap, &c->snapLen, &p);
    }
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gdraw-fuzz");
    static Ctx ctx;
    memset(&ctx, 0, sizeof ctx);

    GT_CheckEqI64(t, GDR_Init(), GDR_OK, "Init para fuzz");
    GT_Fuzz(t, "gdraw pool", 0x6D4A71u, ITERS, fuzz_iter, &ctx);
    GT_CheckEqU64(t, (uint64_t)ctx.snapLen > 4 ? 1 : 0, 1,
                  "snapshot final capturado");
    GT_Golden(t, "../../test/gdraw/golden/fuzz_pool_v1.bin", ctx.snap,
              (size_t)ctx.snapLen);
    GDR_Shutdown();

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
