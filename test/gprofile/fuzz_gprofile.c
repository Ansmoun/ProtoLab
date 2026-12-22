/* fuzz_gprofile.c — fuzz gtest de gprofile (puerta 4, U-4).
 *
 * 20k iteraciones, reloj falso determinista, modelo de estado ESPEJO
 * (máquina de pila que replica la contabilidad total/self/max).
 * Invariantes por iteración: stats del módulo == modelo (calls, total,
 * self, max), contadores globales == modelo, Top consistente con self.
 *
 * H2 ×2: cada iteración corre DOS veces (Shutdown+Init entre ambas,
 * reloj reiniciado) y el hash del dump del frame debe ser idéntico.
 * Golden del dump en la iteración 1000 (texto; los acumulativos de
 * sesión quedan fuera de la comparación byte a byte — OMEGA).
 */
#include "gprofile.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

/* reloj falso: acumulador con paso variable por iteración */
static uint64_t g_t = 0;
static uint64_t g_step = 7;
static uint64_t fake_now(void)
{
    g_t += g_step;
    return g_t;
}

/* ------------------------------------------------- modelo espejo */

#define M_MAX GPR_MAX_DEPTH

typedef struct MFrame {
    int      id;
    uint64_t start;
    uint64_t children;
} MFrame;

typedef struct MZone {
    uint32_t calls;
    uint64_t total, self, max;
} MZone;

typedef struct Modelo {
    MZone  z[GPR_MAX_ZONES];
    MFrame stack[M_MAX];
    int    depth;
    int    pending;
    int    zoneCount;
    uint64_t begins, ends, discarded, unclosed, badCalls;
    uint32_t depthMax;
} Modelo;

static void m_reset(Modelo *m)
{
    memset(m, 0, sizeof *m);
}

static void m_close(Modelo *m, int nivel)
{
    MFrame *f = &m->stack[nivel];
    uint64_t delta = fake_now() - f->start;
    MZone *z = &m->z[f->id];
    z->total += delta;
    z->self += delta - f->children;
    if (delta > z->max) z->max = delta;
    if (nivel > 0) m->stack[nivel - 1].children += delta;
}

static void m_begin(Modelo *m, int id)
{
    if (id < 0 || id >= m->zoneCount || m->depth >= M_MAX) {
        m->discarded++;
        m->pending++;
        return;
    }
    m->stack[m->depth].id = id;
    m->stack[m->depth].start = fake_now();
    m->stack[m->depth].children = 0;
    m->depth++;
    if ((uint32_t)m->depth > m->depthMax) m->depthMax = (uint32_t)m->depth;
    m->z[id].calls++;
    m->begins++;
}

static void m_end(Modelo *m)
{
    if (m->depth == 0) {
        if (m->pending > 0) m->pending--;
        else m->badCalls++;
        return;
    }
    m->depth--;
    m_close(m, m->depth);
    m->ends++;
}

static void m_begin_frame(Modelo *m)
{
    while (m->depth > 0) {
        m->depth--;
        m_close(m, m->depth);
        m->unclosed++;
    }
    m->pending = 0;
    for (int i = 0; i < GPR_MAX_ZONES; i++) {
        m->z[i].calls = 0;
        m->z[i].total = 0;
        m->z[i].self = 0;
        m->z[i].max = 0;
    }
}

/* ------------------------------------------------- caso */

#define GOLDEN_AT 1000

static char g_golden_buf[2048];

/* corre UNA secuencia completa de ops derivada de (a, b); devuelve el
 * hash del dump del frame final */
static uint64_t correr_caso(uint32_t a, uint32_t b, Modelo *m)
{
    m_reset(m);
    g_t = 0;
    g_step = 1u + (b % 9u);
    GPR_Shutdown();
    GPR_Init();
    GPR_SetClock(fake_now);

    int nZonas = (int)(a % 5u);           /* 0..4 zonas registradas */
    for (int i = 0; i < nZonas; i++) {
        char nom[16];
        snprintf(nom, sizeof nom, "z%d", i);
        GPR_Zone(nom);
        m->zoneCount++;
    }
    GPR_BeginFrame();
    m_begin_frame(m);

    int ops = 4 + (int)(b % 13u);
    for (int i = 0; i < ops; i++) {
        uint32_t r = (a >> (i % 8u)) ^ ((b << (i % 5u)) | (b >> 3));
        switch (r % 6u) {
        case 0: case 1: {              /* begin de zona válida */
            uint32_t nz = nZonas ? (uint32_t)nZonas : 1u;
            int id = (int)((r >> 4) % nz);
            GPR_ZoneBegin(id);
            m_begin(m, id);
            break;
        }
        case 2:                        /* end */
            GPR_ZoneEnd();
            m_end(m);
            break;
        case 3: {                      /* begin con id malo */
            int id = (r & 1u) ? -1 : 99;
            GPR_ZoneBegin(id);
            m_begin(m, id);
            break;
        }
        case 4: {                      /* begin/end inmediato (hoja) */
            uint32_t nz = nZonas ? (uint32_t)nZonas : 1u;
            int id = (int)((r >> 6) % nz);
            GPR_ZoneBegin(id);
            m_begin(m, id);
            GPR_ZoneEnd();
            m_end(m);
            break;
        }
        case 5:                        /* frame nuevo */
            GPR_BeginFrame();
            m_begin_frame(m);
            break;
        }
    }

    char buf[2048];
    GPR_Dump(buf, sizeof buf);
    return GT_Hash(buf, strlen(buf));
}

static int fz_iter(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    (void)ud;

    Modelo m;
    uint64_t h1 = correr_caso(a, b, &m);

    /* invariantes: módulo == modelo */
    for (int i = 0; i < GPR_ZoneCount() && i < GPR_MAX_ZONES; i++) {
        const GPRZoneStats *s = GPR_Stats(i);
        const MZone *z = &m.z[i];
        if (s->calls != z->calls || s->totalNs != z->total
            || s->selfNs != z->self || s->maxNs != z->max)
            return 1;
    }
    const GPRGlobalStats *g = GPR_Global();
    if (g->begins != m.begins || g->ends != m.ends
        || g->discardedBegins != m.discarded || g->unclosed != m.unclosed
        || g->badCalls != m.badCalls || g->depthMax != m.depthMax)
        return 2;

    /* Top consistente: selfNs DESC */
    GPRZoneStats top[GPR_MAX_ZONES];
    int n = GPR_Top(top, GPR_MAX_ZONES);
    for (int i = 1; i < n; i++)
        if (top[i - 1].selfNs < top[i].selfNs) return 3;

    /* H2 ×2: segunda corrida desde cero, mismo caso → mismo dump */
    uint64_t h2 = correr_caso(a, b, &m);
    if (h1 != h2) return 4;

    if (caso == (uint32_t)GOLDEN_AT) {
        GPR_Dump(g_golden_buf, sizeof g_golden_buf);
    }
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gprofile fuzz");
    GT_Fuzz(t, "fuzz 20k", 0x67707046u /* 'gppF' */, 20000, fz_iter, NULL);
    /* golden del estado capturado en la iteración GOLDEN_AT */
    if (g_golden_buf[0] != '\0')
        GT_GoldenText(t, "../../test/gprofile/golden/fuzz_perfil_v1.txt", g_golden_buf);
    else
        GT_Check(t, 0, "fuzz: la iteración %d no dejó dump", GOLDEN_AT);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
