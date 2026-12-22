/* gprofile_core.c — núcleo de gprofile (cero malloc, cero reloj de muro).
 *
 * Contabilidad EXACTA: al cerrar una zona, delta = now − start va a
 * total de la zona y se suma a childrenNs del padre; self = delta −
 * childrenNs propios. La pila guarda (id, start, childrenAcumulado).
 *
 * Emparejamiento Begin/End en TODOS los bordes: un begin que no apila
 * (pila llena o id malo) queda pendiente y lo empareja el siguiente End
 * huérfano; la pila jamás se desincroniza. Zonas sin cerrar al
 * BeginFrame se cierran de urgencia con coste hasta el borde.
 */
#include "gprofile.h"

#ifndef GPR_DISABLED

#include <stdio.h>
#include <string.h>

typedef struct GPRFrame {
    int      id;
    uint64_t startNs;
    uint64_t childrenNs; /* acumulado de hijos directos ya cerrados */
} GPRFrame;

typedef struct GPRZoneSlot {
    char     name[GPR_NAME_MAX];
    uint32_t calls;
    uint64_t totalNs, selfNs, maxNs;   /* frame actual */
    uint64_t sumTotalNs, sumSelfNs;    /* totales de sesión */
    uint32_t sumCalls;
} GPRZoneSlot;

static GPRZoneSlot  g_zones[GPR_MAX_ZONES];
static int          g_zoneCount = 0;
static GPRFrame     g_stack[GPR_MAX_DEPTH];
static int          g_depth = 0;
static int          g_pending = 0;      /* begins sin apilar por emparejar */
static uint64_t   (*g_clock)(void) = NULL;
static GPRGlobalStats g_global;
static int          g_inited = 0;
static uint64_t     g_benchSamples[GPR_MAX_FRAME_SAMPLES];
static uint32_t     g_benchCount = 0;
static uint32_t     g_benchDropped = 0;
static uint64_t     g_benchTotal = 0;

static uint64_t ahora(void)
{
    return g_clock ? g_clock() : 0;
}

static GPRZoneStats statsOf(int i)
{
    GPRZoneStats s;
    s.calls = g_zones[i].calls;
    s.totalNs = g_zones[i].totalNs;
    s.selfNs = g_zones[i].selfNs;
    s.maxNs = g_zones[i].maxNs;
    return s;
}

int GPR_Init(void)
{
    memset(g_zones, 0, sizeof g_zones);
    memset(&g_global, 0, sizeof g_global);
    g_zoneCount = 0;
    g_depth = 0;
    g_pending = 0;
    g_clock = NULL;
    g_inited = 1;
    GPR_BenchmarkReset();
    return 0;
}

void GPR_Shutdown(void)
{
    g_zoneCount = 0;
    g_depth = 0;
    g_pending = 0;
    g_inited = 0;
    GPR_BenchmarkReset();
}

void GPR_SetClock(uint64_t (*fn)(void))
{
    g_clock = fn;
}

int GPR_Zone(const char *name)
{
    if (!g_inited || !name) return -1;
    /* el interning compara la forma TRUNCADA (contrato): un nombre de
     * 40 chars y sus primeros 31 son la misma zona */
    char clave[GPR_NAME_MAX];
    snprintf(clave, sizeof clave, "%s", name);
    for (int i = 0; i < g_zoneCount; i++)
        if (strcmp(g_zones[i].name, clave) == 0) return i;
    if (g_zoneCount >= GPR_MAX_ZONES) return -1;
    GPRZoneSlot *z = &g_zones[g_zoneCount];
    memset(z, 0, sizeof *z);
    memcpy(z->name, clave, sizeof clave);
    return g_zoneCount++;
}

/* cierra el nivel i de la pila atribuyendo el delta a su zona y al
 * padre (si lo hay); devuelve el delta */
static uint64_t cerrarNivel(int nivel)
{
    GPRFrame *f = &g_stack[nivel];
    uint64_t delta = ahora() - f->startNs;
    GPRZoneSlot *z = &g_zones[f->id];
    z->totalNs += delta;
    z->selfNs += delta - f->childrenNs;
    if (delta > z->maxNs) z->maxNs = delta;
    z->sumTotalNs += delta;
    z->sumSelfNs += delta - f->childrenNs;
    if (nivel > 0)
        g_stack[nivel - 1].childrenNs += delta;
    return delta;
}

void GPR_ZoneBegin(int id)
{
    if (!g_inited) return;
    if (id < 0 || id >= g_zoneCount || g_depth >= GPR_MAX_DEPTH) {
        g_global.discardedBegins++;
        g_pending++;
        return;
    }
    g_stack[g_depth].id = id;
    g_stack[g_depth].startNs = ahora();
    g_stack[g_depth].childrenNs = 0;
    g_depth++;
    if ((uint32_t)g_depth > g_global.depthMax)
        g_global.depthMax = (uint32_t)g_depth;
    g_zones[id].calls++;
    g_zones[id].sumCalls++;
    g_global.begins++;
}

void GPR_ZoneEnd(void)
{
    if (!g_inited) return;
    if (g_depth == 0) {
        if (g_pending > 0) {
            g_pending--; /* empareja un begin descartado */
        } else {
            g_global.badCalls++;
        }
        return;
    }
    g_depth--;
    cerrarNivel(g_depth);
    g_global.ends++;
}

void GPR_BeginFrame(void)
{
    if (!g_inited) return;
    /* zonas sin cerrar: cierre de urgencia, contado */
    while (g_depth > 0) {
        g_depth--;
        cerrarNivel(g_depth);
        g_global.unclosed++;
    }
    g_pending = 0; /* los begins sin apilar mueren con el frame */
    for (int i = 0; i < g_zoneCount; i++) {
        g_zones[i].calls = 0;
        g_zones[i].totalNs = 0;
        g_zones[i].selfNs = 0;
        g_zones[i].maxNs = 0;
    }
}

void GPR_EndFrame(void)
{
    /* sellado lógico: las stats por frame ya son consistentes; los ends
     * posteriores antes del próximo BeginFrame siguen acumulando en el
     * mismo frame (el consumidor cierra el frame real en BeginFrame). */
}

int GPR_ZoneCount(void) { return g_inited ? g_zoneCount : 0; }

const GPRZoneStats *GPR_Stats(int id)
{
    if (!g_inited || id < 0 || id >= g_zoneCount) return NULL;
    return (const GPRZoneStats *)&g_zones[id].calls;
}

int GPR_Top(GPRZoneStats *out, int n)
{
    if (!g_inited || !out || n <= 0) return 0;
    int escritas = 0;
    for (int i = 0; i < g_zoneCount; i++) {
        if (g_zones[i].calls == 0) continue;
        if (escritas >= n) break;
        GPRZoneStats s = statsOf(i);
        int pos = escritas;
        for (int j = 0; j < escritas; j++) {
            if (s.selfNs > out[j].selfNs) { pos = j; break; }
        }
        for (int j = escritas; j > pos; j--)
            out[j] = out[j - 1];
        out[pos] = s;
        escritas++;
    }
    return escritas;
}

const char *GPR_ZoneName(int id)
{
    if (!g_inited || id < 0 || id >= g_zoneCount) return NULL;
    return g_zones[id].name;
}

int GPR_Session(int id, uint64_t *sumTotalNs, uint64_t *sumSelfNs,
                uint32_t *sumCalls)
{
    if (!g_inited || id < 0 || id >= g_zoneCount) return -1;
    if (sumTotalNs) *sumTotalNs = g_zones[id].sumTotalNs;
    if (sumSelfNs) *sumSelfNs = g_zones[id].sumSelfNs;
    if (sumCalls) *sumCalls = g_zones[id].sumCalls;
    return 0;
}

int GPR_Dump(char *buf, int cap)
{
    if (!g_inited || !buf || cap <= 0) return 0;
    int usados = 0;
    buf[0] = '\0';
    for (int i = 0; i < g_zoneCount; i++) {
        if (g_zones[i].calls == 0) continue;
        int n = snprintf(buf + usados, (size_t)(cap - usados),
                         "%s %llu %llu %u %llu\n",
                         g_zones[i].name,
                         (unsigned long long)g_zones[i].selfNs,
                         (unsigned long long)g_zones[i].totalNs,
                         g_zones[i].calls,
                         (unsigned long long)g_zones[i].maxNs);
        if (n < 0) break;
        if (usados + n >= cap) { /* truncado limpio: línea incompleta fuera */
            buf[usados] = '\0';
            break;
        }
        usados += n;
    }
    return usados;
}

const GPRGlobalStats *GPR_Global(void) { return g_inited ? &g_global : NULL; }

void GPR_BenchmarkReset(void)
{
    g_benchCount = 0;
    g_benchDropped = 0;
    g_benchTotal = 0;
}

void GPR_BenchmarkSample(uint64_t frameNs)
{
    if (g_benchCount >= GPR_MAX_FRAME_SAMPLES) {
        g_benchDropped++;
        return;
    }
    uint32_t pos = g_benchCount;
    while (pos > 0 && g_benchSamples[pos - 1] > frameNs) {
        g_benchSamples[pos] = g_benchSamples[pos - 1];
        pos--;
    }
    g_benchSamples[pos] = frameNs;
    g_benchCount++;
    g_benchTotal += frameNs;
}

const GPRFrameStats *GPR_BenchmarkStats(void)
{
    static GPRFrameStats s;
    if (!g_inited) return NULL;
    s.count = g_benchCount;
    s.dropped = g_benchDropped;
    s.totalNs = g_benchTotal;
    s.avgNs = g_benchCount ? g_benchTotal / g_benchCount : 0;
    s.p99Ns = g_benchCount ?
        g_benchSamples[((g_benchCount - 1) * 99u) / 100u] : 0;
    s.worstNs = g_benchCount ? g_benchSamples[g_benchCount - 1] : 0;
    return &s;
}

#endif /* GPR_DISABLED */
