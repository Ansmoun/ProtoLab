/* gjob — demo headless multi-fase: una jornada de trabajo por frames.
 * Determinista: misma secuencia de dt/costes = misma salida. Sin raylib. */
#include "gjob.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int  frames;
    int  enemies_pensados;
    int  total_pensados;
    char last_event[64];
} World;

static int w_ai(void *user, void *ctx, void **out)
{
    World *m = (World *)ctx;
    int lote = (int)(intptr_t)user;
    m->enemies_pensados = lote;
    m->total_pensados += lote;
    snprintf(m->last_event, sizeof m->last_event, "IA lote %d", lote);
    *out = &m->enemies_pensados;
    return 0;
}

static int w_stream(void *user, void *ctx, void **out)
{
    World *m = (World *)ctx;
    (void)user;
    snprintf(m->last_event, sizeof m->last_event, "stream celdas");
    *out = NULL;
    return 0;
}

static void r_suma(void *partial, void *user)
{
    World *m = (World *)user;
    if (partial) m->frames++;
}

int main(void)
{
    World m; memset(&m, 0, sizeof m);
    GJConfig cfg = { 0, 8 };          /* presupuesto: 8 unidades/frame */
    if (GJ_Init(&cfg) != 0) return 1;

    int ai_corta = GJ_Define(&(GJJob){ .name = "ai_corta", .work = w_ai,
                                       .user = (void *)(intptr_t)12, .cost = 3 });
    int ai_larga = GJ_Define(&(GJJob){ .name = "ai_larga", .work = w_ai,
                                       .user = (void *)(intptr_t)48, .cost = 6 });
    int stream   = GJ_Define(&(GJJob){ .name = "stream",   .work = w_stream,
                                       .cost = 4 });
    (void)ai_corta; (void)ai_larga; (void)stream;

    printf("FASE 1: 10 frames con presupuesto 8 (ai_corta 3 + ai_larga 6 + stream 4)\n");
    for (int f = 1; f <= 10; f++) {
        GJ_FrameBegin();
        GJ_RunAll(&m);
        GJ_Reduce(r_suma, &m, &m);
        const GJStats *st = GJ_Stats();
        printf("frame %2d: ran=%u deferred=%u cost=%u  ultimo=%s\n",
               f, st->ran, st->deferred, st->costUsed, m.last_event);
    }

    printf("FASE 2: presupuestos ampliados a 16 — ahora caben los tres\n");
    printf("(el contrato expone el presupuesto en Init; aqui reiniciamos con otro)\n");
    GJ_Shutdown();
    memset(&m, 0, sizeof m);
    GJConfig cfg2 = { 0, 13 };        /* 3+6+4 = 13: justo */
    GJ_Init(&cfg2);
    GJ_Define(&(GJJob){ .name = "ai_corta", .work = w_ai,
                        .user = (void *)(intptr_t)12, .cost = 3 });
    GJ_Define(&(GJJob){ .name = "ai_larga", .work = w_ai,
                        .user = (void *)(intptr_t)48, .cost = 6 });
    GJ_Define(&(GJJob){ .name = "stream",   .work = w_stream, .cost = 4 });
    for (int f = 1; f <= 3; f++) {
        GJ_FrameBegin();
        GJ_RunAll(&m);
        GJ_Reduce(r_suma, &m, &m);
        const GJStats *st = GJ_Stats();
        printf("frame %2d: ran=%u deferred=%u cost=%u  ultimo=%s\n",
               f, st->ran, st->deferred, st->costUsed, m.last_event);
    }

    printf("FASE 3: prereq — stream depende de ai_larga (base 1: id+1)\n");
    GJ_Shutdown();
    memset(&m, 0, sizeof m);
    GJConfig cfg3 = { 0, 5 };         /* solo cabe ai_corta (3) */
    GJ_Init(&cfg3);
    GJ_Define(&(GJJob){ .name = "ai_corta", .work = w_ai,
                        .user = (void *)(intptr_t)12, .cost = 3 });
    GJ_Define(&(GJJob){ .name = "ai_larga", .work = w_ai,
                        .user = (void *)(intptr_t)48, .cost = 6 });
    GJ_Define(&(GJJob){ .name = "stream",   .work = w_stream, .cost = 4,
                        .prereq = 2 });   /* depende de ai_larga (id 1) */
    for (int f = 1; f <= 3; f++) {
        GJ_FrameBegin();
        GJ_RunAll(&m);
        GJ_Reduce(r_suma, &m, &m);
        const GJStats *st = GJ_Stats();
        printf("frame %2d: ran=%u deferred=%u  ai_larga aplazos=%llu\n",
               f, st->ran, st->deferred,
               (unsigned long long)GJ_DeferredCount(1));
    }

    printf("FASE 4: ida y vuelta determinista (dos mundos gemelos, memcmp)\n");
    GJ_Shutdown();
    {
        static char ca[4096], cb[4096];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        size_t oa = 0, ob = 0;
        for (int w = 0; w < 2; w++) {
            char *dst = w ? cb : ca;
            size_t *off = w ? &ob : &oa;
            World mm; memset(&mm, 0, sizeof mm);
            GJConfig c4 = { 0, 8 };
            if (GJ_Init(&c4) != 0) { printf("DEMO_ERROR init\n"); return 1; }
            GJ_Define(&(GJJob){ .name = "ai_corta", .work = w_ai,
                                .user = (void *)(intptr_t)12, .cost = 3 });
            GJ_Define(&(GJJob){ .name = "ai_larga", .work = w_ai,
                                .user = (void *)(intptr_t)48, .cost = 6 });
            GJ_Define(&(GJJob){ .name = "stream",   .work = w_stream, .cost = 4 });
            for (int f = 0; f < 5; f++) {
                GJ_FrameBegin(); GJ_RunAll(&mm); GJ_Reduce(r_suma, &mm, &mm);
                const GJStats *st = GJ_Stats();
                *off += (size_t)snprintf(dst + *off, 128, "%u %u %u %s\n",
                        st->ran, st->deferred, st->costUsed, mm.last_event);
            }
            GJ_Shutdown();
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        printf("mundos gemelos: %s\n", ig ? "IDÉNTICOS (memcmp)" : "DIVERGENTES");
        if (!ig) { printf("A=|%s|\nB=|%s|\n", ca, cb); return 1; }
    }

    printf("DEMO_OK\n");
    GJ_Shutdown();
    return 0;
}
