/* test_gstream_f0 — oráculo F0 de gstream v0.3.0 (gtest, la casa).
 * docs/DISENO.md es el contrato: prioridad por distancia en 2 clases,
 * presupuesto de IO por coste con anti-hambre, precarga predictiva con
 * sesgo por velocidad. Cada semántica de la §1-§3 queda fijada por número.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gtest.h"
#include "gstream.h"

/* sección centrada en (0,0,z) con half=5 en los 3 ejes */
static GSTSection* mk(GSTWorld* w, float z, uint32_t cost) {
    GSTSectionDesc d = {0};
    d.minx = d.miny = -5;
    d.maxx = d.maxy = 5;
    d.minz = z - 5;
    d.maxz = z + 5;
    d.loadCost = cost;
    return GST_AddSection(w, &d);
}

static GSTCamera cam_at(float z) {
    GSTCamera c = {0};
    c.px = 0;
    c.py = 0;
    c.pz = z;
    c.fx = 0;
    c.fy = 0;
    c.fz = 1;
    return c;
}

static int id_of(const GSTSection* s) { return s ? (int)s->id : -1; }

static void tick0(GSTWorld* w) {
    GSTCamera c = cam_at(0);
    GST_Tick(w, &c);
}

/* ------------------------------------------------------------------ */
/* 1. prioridad por distancia (reemplaza FIFO)                         */
/* ------------------------------------------------------------------ */

static int fase_prioridad(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 1;
    GSTWorld* w = GST_New(&cfg);

    /* A se añade primero (entró antes a la cola), pero está más lejos */
    GSTSection* a = mk(w, 50, 0); /* dist 45 */
    GSTSection* b = mk(w, 30, 0); /* dist 25 */
    GSTCamera c = cam_at(0);
    GST_Tick(w, &c);
    GT_CheckEqI64(t, GST_JustLoadedCount(w), 1, "budget 1: carga 1/tick");
    GT_Check(t, id_of(GST_JustLoadedAt(w, 0)) == id_of(b),
             "la CERCANA carga primero (no FIFO): b(25) antes que a(45)");
    GT_CheckEqI64(t, GST_QueueCount(w), 1, "a queda en cola");
    GT_Check(t, id_of(GST_QueueAt(w, 0)) == id_of(a), "a es la única en cola");
    GST_Tick(w, &c);
    GT_Check(t, id_of(GST_JustLoadedAt(w, 0)) == id_of(a), "a carga al tick 2");
    GT_CheckEqI64(t, GST_QueueCount(w), 0, "cola vacía al final");

    /* desempate por índice: misma distancia → gana el menor índice */
    GSTWorld* w2 = GST_New(&cfg);
    GSTSection* e = mk(w2, 40, 0); /* idx 0, dist 35 */
    GSTSection* f = mk(w2, 40, 0); /* idx 1, dist 35 */
    GST_Tick(w2, &c);
    GT_Check(t, id_of(GST_JustLoadedAt(w2, 0)) == id_of(e),
             "empate exacto: índice menor primero (determinismo id Tech)");
    GT_Check(t, e->loaded && !f->loaded, "f espera al siguiente tick");
    GST_Free(w2);
    GST_Free(w);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2. clase real antes que precarga                                    */
/* ------------------------------------------------------------------ */

static int fase_clases(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 1;
    cfg.preloadDist = 120;
    GSTWorld* w = GST_New(&cfg);

    /* C precarga (105) se añade ANTES; D real (75) después */
    GSTSection* cc = mk(w, 110, 0); /* dist 105: banda (80,120] */
    GSTSection* dd = mk(w, 80, 0);  /* dist 75: banda real */
    GSTCamera c = cam_at(0);
    GST_Tick(w, &c);
    GT_Check(t, cc->queued && !cc->loaded, "precarga en cola");
    GT_Check(t, id_of(GST_JustLoadedAt(w, 0)) == id_of(dd),
             "clase REAL primero, aunque la precarga entró antes");
    GST_Free(w);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 3. presupuesto de IO por coste                                      */
/* ------------------------------------------------------------------ */

static int fase_io(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 10;
    cfg.ioBudget = 5;
    GSTWorld* w = GST_New(&cfg);
    GSTSection* g = mk(w, 25, 3); /* dist 20, coste 3 */
    GSTSection* h = mk(w, 35, 3); /* dist 30, coste 3 */
    GSTSection* i = mk(w, 45, 3); /* dist 40, coste 3 */
    GSTCamera c = cam_at(0);

    GST_Tick(w, &c);
    GT_Check(t, g->loaded && !h->loaded && !i->loaded,
             "ioBudget 5: g (3) carga; h (3) NO cabe tras g (restan 2)");
    GT_CheckEqU64(t, GST_IoLeft(w), 2, "ioLeft exacto tras el tick");
    GT_CheckEqI64(t, GST_QueueCount(w), 2, "h e i VUELVEN a la cola");
    GST_Tick(w, &c);
    GT_Check(t, h->loaded && !i->loaded,
             "tick 2 con presupuesto fresco: h carga, i no cabe");
    GT_CheckEqU64(t, GST_IoLeft(w), 2, "ioLeft 5-3=2");
    GST_Tick(w, &c);
    GT_Check(t, i->loaded, "tick 3: i carga");
    GT_CheckEqI64(t, GST_QueueCount(w), 0, "cola drenada");
    GST_Free(w);

    /* anti-hambre: coste > ioBudget, sola en cola → carga con overshoot */
    GSTConfig cfg2 = {0};
    cfg2.ioBudget = 2;
    GSTWorld* w2 = GST_New(&cfg2);
    GSTSection* j = mk(w2, 25, 5); /* coste 5 > presupuesto 2 */
    tick0(w2);
    GT_Check(t, j->loaded,
             "anti-hambre: si NADA cargó este tick, carga con overshoot");
    GT_CheckEqU64(t, GST_IoLeft(w2), 0, "overshoot deja ioLeft en 0");
    GST_Free(w2);

    /* la que no cabe no se pierde: cabe una menor detrás */
    GSTConfig cfg3 = {0};
    cfg3.ioBudget = 4;
    GSTWorld* w3 = GST_New(&cfg3);
    GSTSection* k = mk(w3, 25, 3); /* dist 20 */
    GSTSection* l = mk(w3, 35, 2); /* dist 30 */
    tick0(w3);
    GT_Check(t, k->loaded && !l->loaded && l->queued,
             "k(3) carga, l(2) no cabe y SIGUE en cola (no se descarta)");
    GT_CheckEqU64(t, GST_IoLeft(w3), 1, "ioLeft 4-3=1");
    tick0(w3);
    GT_Check(t, l->loaded, "tick siguiente: l carga con presupuesto fresco");

    /* sin techo de unidades: ioBudget 0 = comportamiento v0.2 */
    GSTConfig cfg4 = {0};
    GSTWorld* w4 = GST_New(&cfg4);
    mk(w4, 25, 0);
    mk(w4, 35, 0);
    tick0(w4);
    GT_CheckEqI64(t, GST_JustLoadedCount(w4), 2,
                  "ioBudget 0 = sin techo: ambas cargan");
    GT_CheckEqU64(t, GST_IoLeft(w4), 0, "GST_IoLeft=0 sin techo (contrato)");
    GST_Free(w4);
    GST_Free(w3);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 4. precarga predictiva: banda + sesgo por velocidad                 */
/* ------------------------------------------------------------------ */

static int fase_predictiva(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 1;
    cfg.loadDist = 40;
    cfg.preloadDist = 120;
    GSTWorld* w = GST_New(&cfg);

    /* Q DETRÁS se añade primero (índice menor); P adelante, misma distancia */
    GSTSection* q = mk(w, -90, 0); /* dist 85, detrás de la cámara */
    GSTSection* p = mk(w, 90, 0);  /* dist 85, EN la dirección de marcha */

    /* tick 1: cámara quieta en origen → v=0 → sin sesgo → empate 85 vs 85
     * → índice menor (Q, detrás) */
    tick0(w);
    GT_Check(t, q->loaded && !p->loaded,
             "sin movimiento: desempate por índice (Q detrás carga)");
    GT_Check(t, p->queued, "P (adelante) espera en cola");

    /* tick 2: cámara avanza +Z 10 → v=+Z: P recibe sesgo
     * key(P)=75*(1-0.25)=56.25 < key(Q)=95 (dot<0 no sesga) */
    { GSTCamera c = cam_at(10); GST_Tick(w, &c); }
    GT_Check(t, p->loaded,
             "sesgo por velocidad: la sección EN la dirección de marcha "
             "carga antes aunque Q tenga menor índice");
    GT_CheckEqI64(t, GST_QueueCount(w), 0, "cola drenada");
    GST_Free(w);

    /* histéresis de precarga: fuera de banda se cancela la cola */
    GSTWorld* w2 = GST_New(&cfg);
    GSTSection* r = mk(w2, 150, 0); /* dist 145 <= preloadDist 120? NO:
                                     * 145 > 120 → ni se encola */
    tick0(w2);
    GT_Check(t, !r->queued && !r->loaded,
             "fuera de la banda de precarga: ni se encola");
    GST_Free(w2);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 5. golden: guion de 60 ticks con reordenado + IO + precarga         */
/* ------------------------------------------------------------------ */

static void guion(GSTWorld* w, char* out, size_t cap) {
    size_t n = 0;
    out[0] = 0;
    for (int t = 1; t <= 60; t++) {
        float z = t <= 30 ? (float)(t - 1) * 3.0f : 87.0f - (t - 30) * 2.0f;
        GSTCamera c = cam_at(z);
        GST_Tick(w, &c);
        n += (size_t)snprintf(out + n, cap - n, "t%02d L:", t);
        for (uint32_t k = 0; k < GST_JustLoadedCount(w); k++)
            n += (size_t)snprintf(out + n, cap - n, "%u,",
                                  GST_JustLoadedAt(w, k)->id);
        n += (size_t)snprintf(out + n, cap - n, " U:");
        for (uint32_t k = 0; k < GST_JustUnloadedCount(w); k++)
            n += (size_t)snprintf(out + n, cap - n, "%u,",
                                  GST_JustUnloadedAt(w, k)->id);
        n += (size_t)snprintf(out + n, cap - n, " Q:");
        for (uint32_t k = 0; k < GST_QueueCount(w); k++)
            n += (size_t)snprintf(out + n, cap - n, "%u,",
                                  GST_QueueAt(w, k)->id);
        n += (size_t)snprintf(out + n, cap - n, " IO:%u\n", GST_IoLeft(w));
    }
}

static int fase_golden(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 2;
    cfg.ioBudget = 6;
    cfg.loadDist = 60;
    cfg.unloadDist = 80;
    cfg.preloadDist = 110;
    GSTWorld* w = GST_New(&cfg);
    /* grid 4x3x2 = 24 secciones a lo largo del eje */
    for (int k = 0; k < 24; k++) mk(w, (float)(k * 12) - 20.0f, (k % 3) + 1);
    static char run1[1 << 16], run2[1 << 16];
    guion(w, run1, sizeof run1);
    GST_Free(w);

    /* segunda corrida idéntica: misma secuencia de cámaras = misma run */
    GSTWorld* w2 = GST_New(&cfg);
    for (int k = 0; k < 24; k++) mk(w2, (float)(k * 12) - 20.0f, (k % 3) + 1);
    guion(w2, run2, sizeof run2);
    GT_CheckEqHash(t, GT_Hash(run2, strlen(run2)), GT_Hash(run1, strlen(run1)),
                   "dos corridas = misma run (FNV)");
    GT_GoldenText(t, "../../test/gstream/golden/f0_stream_v1.txt", run1);
    GST_Free(w2);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 6. fuzz con modelo espejo                                           */
/* ------------------------------------------------------------------ */

#define FZ_N 8
typedef struct {
    /* mundo espejo */
    float cz[FZ_N], half, cost[FZ_N];
    bool loaded[FZ_N], queued[FZ_N];
    /* config */
    float loadDist, unloadDist, preloadDist, velBias;
    uint32_t loadBudget, ioBudget;
    /* cámara */
    float camz, prevz;
    bool hasCam;
    uint32_t order[FZ_N], nOrder;
    uint32_t ioLeft;
    uint32_t nSec;
} FzMundo;

static float fz_dist(const FzMundo* m, int i) {
    float lo = m->cz[i] - m->half, hi = m->cz[i] + m->half;
    if (m->camz < lo) return lo - m->camz;
    if (m->camz > hi) return m->camz - hi;
    return 0;
}

static int fz_tick(FzMundo* m) {
    float v = m->hasCam ? m->camz - m->prevz : 0;
    m->prevz = m->camz;
    m->hasCam = true;
    float effPre =
        m->preloadDist > m->unloadDist ? m->preloadDist : 0.0f;
    for (int i = 0; i < (int)m->nSec; i++) {
        float d = fz_dist(m, i);
        if (!m->loaded[i] && !m->queued[i] &&
            (d <= m->loadDist || (effPre > 0 && d <= m->preloadDist)))
            m->queued[i] = true;
        if (m->queued[i] && d > m->unloadDist &&
            !(effPre > 0 && d <= m->preloadDist))
            m->queued[i] = false;
        if (m->loaded[i] && d > m->unloadDist) m->loaded[i] = false;
    }
    /* reordenar: clase, key (con sesgo para precarga), índice */
    uint32_t n = 0;
    float key[FZ_N];
    uint32_t cls[FZ_N];
    for (int i = 0; i < (int)m->nSec; i++) {
        if (!m->queued[i]) continue;
        m->order[n++] = (uint32_t)i;
        float d = fz_dist(m, i);
        cls[i] = d > m->loadDist ? 1 : 0;
        float k = d;
        if (cls[i] == 1 && fabsf(v) > 1e-9f && m->velBias > 0) {
            float sd = m->cz[i] - m->camz;
            float sl = fabsf(sd);
            if (sl > 1e-9f) {
                float dot = sd / sl * (v > 0 ? 1.0f : -1.0f);
                if (dot > 0) k = d * (1.0f - m->velBias * dot);
            }
        }
        key[i] = k;
    }
    for (uint32_t a = 1; a < n; a++) {
        uint32_t ia = m->order[a];
        uint32_t b = a;
        while (b > 0) {
            uint32_t ib = m->order[b - 1];
            bool menor = cls[ib] > cls[ia] ||
                         (cls[ib] == cls[ia] &&
                          (key[ib] > key[ia] ||
                           (key[ib] == key[ia] && ib > ia)));
            if (!menor) break;
            m->order[b] = m->order[b - 1];
            b--;
        }
        m->order[b] = ia;
    }
    /* drenar */
    uint32_t budget = m->loadBudget;
    m->ioLeft = m->ioBudget;
    bool any = false;
    for (uint32_t a = 0; a < n; a++) {
        if (!budget) break;
        uint32_t i = m->order[a];
        if (!m->queued[i]) continue;
        uint32_t cost = m->cost[i] ? m->cost[i] : 1;
        if (m->ioBudget > 0 && cost > m->ioLeft && any) continue;
        m->queued[i] = false;
        m->loaded[i] = true;
        budget--;
        any = true;
        if (m->ioBudget > 0)
            m->ioLeft = cost > m->ioLeft ? 0 : m->ioLeft - cost;
    }
    /* compactar: quedan solo las queued, en orden (igual que el módulo) */
    uint32_t mm = 0;
    for (uint32_t a2 = 0; a2 < n; a2++)
        if (m->queued[m->order[a2]]) m->order[mm++] = m->order[a2];
    m->nOrder = mm;
    return 0;
}

static int fz_caso(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    GTTester* t = ud;
    FzMundo m;
    memset(&m, 0, sizeof m);
    m.half = 5;
    m.nSec = FZ_N;
    m.loadDist = 40 + (a % 30);
    m.unloadDist = m.loadDist + 10 + (a % 20);
    m.preloadDist = (b & 1) ? m.unloadDist + 20 + (a % 40) : 0;
    m.velBias = 0.25f;
    m.loadBudget = 1 + (b % 3);
    m.ioBudget = (b & 2) ? 3 + (a % 8) : 0;
    for (int i = 0; i < FZ_N; i++) {
        m.cz[i] = (float)((int)((a >> (i % 8)) & 31) * 10) - 150.0f;
        m.cost[i] = ((b >> (i % 8)) & 7);
    }

    GSTConfig cfg = {0};
    cfg.loadBudget = m.loadBudget;
    cfg.ioBudget = m.ioBudget;
    cfg.loadDist = m.loadDist;
    cfg.unloadDist = m.unloadDist;
    cfg.preloadDist = m.preloadDist;
    GSTWorld* w = GST_New(&cfg);
    GSTSection* sec[FZ_N];
    for (int i = 0; i < FZ_N; i++) sec[i] = mk(w, m.cz[i], m.cost[i]);

    float z = -160.0f;
    for (int t = 0; t < 20; t++) {
        z += ((a >> (t % 8)) & 1) ? 6.0f : -4.0f;
        if (z > 200) z = 200;
        if (z < -200) z = -200;
        m.camz = z;
        fz_tick(&m);
        { GSTCamera c = cam_at(z); GST_Tick(w, &c); }
        if (GST_JustLoadedCount(w) != 0) {
            /* comparar cargadas: ids de justLoaded vs modelo */
            for (uint32_t k = 0; k < GST_JustLoadedCount(w); k++) {
                int id = id_of(GST_JustLoadedAt(w, k));
                int idx = -1;
                for (int i = 0; i < FZ_N; i++)
                    if (sec[i]->id == (uint32_t)id) idx = i;
                if (idx < 0 || !m.loaded[idx])
                    return 1; /* módulo cargó algo que el modelo no */
            }
        }
        /* cargadas totales */
        for (int i = 0; i < FZ_N; i++)
            if (sec[i]->loaded != m.loaded[i]) return 2;
        /* cola en orden de prioridad */
        if (GST_QueueCount(w) != 0) {
            uint32_t nq = 0;
            for (int i = 0; i < FZ_N; i++)
                if (m.queued[i]) nq++;
            if (GST_QueueCount(w) != nq) return 3;
            for (uint32_t k = 0; k < nq; k++) {
                uint32_t qid = GST_QueueAt(w, k)->id;
                if (k >= m.nOrder || qid != sec[m.order[k]]->id) return 4;
            }
        } else {
            for (int i = 0; i < FZ_N; i++)
                if (m.queued[i]) return 5;
        }
        if (m.ioBudget > 0 && GST_IoLeft(w) != m.ioLeft) return 6;
        if (m.ioBudget == 0 && GST_IoLeft(w) != 0) return 7;
    }
    (void)caso;
    GST_Free(w);
    return 0;
}

static int fase_fuzz(GTTester* t) {
    GT_Fuzz(t, "gstream_f0_espejo", 0x65A2B3C4u, 12000, fz_caso, t);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 7. presupuesto: tick 512 secciones + cola llena                     */
/* ------------------------------------------------------------------ */

static int fase_presupuesto(GTTester* t) {
    GSTConfig cfg = {0};
    cfg.loadBudget = 2;
    cfg.ioBudget = 4;
    cfg.preloadDist = 1200; /* TODO en banda de precarga: cola llena */
    GSTWorld* w = GST_New(&cfg);
    for (int i = 0; i < 512; i++) mk(w, (float)(i * 10), 1);
    /* llenar la cola: cámara lejos, todo en banda de precarga */
    { GSTCamera c = cam_at(-400); GST_Tick(w, &c); }
    volatile double acc = 0;
    double t0 = GT_NowMs();
    for (int i = 0; i < 2000; i++) {
        GSTCamera c = cam_at(-400 + (i % 40) * 0.5f);
        GST_Tick(w, &c);
        acc += GST_QueueCount(w);
    }
    double ms = GT_NowMs() - t0;
    printf("      GST_Tick 512 secciones + cola llena = %.5f ms (contrato "
           "<= 0.05)\n",
           ms / 2000.0);
    GT_Budget(t, "GST_Tick 512 secciones + cola llena", ms / 2000.0, 0.05);
    (void)acc;
    GST_Free(w);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gstream_f0");
    fase_prioridad(t);
    fase_clases(t);
    fase_io(t);
    fase_predictiva(t);
    fase_golden(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
