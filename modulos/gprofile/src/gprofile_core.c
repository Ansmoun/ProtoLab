/* gprofile — núcleo (zonas jerárquicas; sin raylib, sin malloc, determinista) */
#include "gprofile.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char* nombre;
    double presupuestoMs;
} Interna;

typedef struct {
    uint32_t idx;        /* índice de interna */
    double t0;           /* reloj al begin */
    int cubierto;        /* hay ancestro con el mismo idx: no suma a total */
} Marco;

typedef struct {
    Interna  interna[GPA_PROF_MAX];
    uint32_t ninterna;
    Marco    pila[GPA_PROF_DEPTH];
    int      prof;

    /* acumulación del frame en curso */
    uint32_t hits[GPA_PROF_MAX];
    double   total[GPA_PROF_MAX];   /* incluye hijos */
    double   hijos[GPA_PROF_MAX];   /* suma de totales de hijos directos */

    /* frame congelado (consulta) */
    GPA_ZonaStat congelado[GPA_PROF_MAX];
    uint32_t ncongelado;
    int      hay_congelado;

    GPA_RelojFn reloj;
    void* relojUd;
} Estado;

static Estado g;

const char* GPA_ResultStr(GPA_Result r)
{
    switch (r) {
    case GPA_OK:         return "OK";
    case GPA_ERR_ARGS:   return "ARGS";
    case GPA_ERR_LLENO:  return "LLENO";
    case GPA_ERR_ESTADO: return "ESTADO";
    case GPA_ERR_RELOJ:  return "RELOJ";
    }
    return "?";
}

void GPA_Init(void) { memset(&g, 0, sizeof g); }

void GPA_Shutdown(void) { GPA_Init(); }

GPA_Result GPA_SetReloj(GPA_RelojFn fn, void* ud)
{
    if (!fn) return GPA_ERR_ARGS;
    g.reloj = fn;
    g.relojUd = ud;
    return GPA_OK;
}

static int interna_de(const char* nombre)
{
    for (uint32_t i = 0; i < g.ninterna; ++i)
        if (strcmp(g.interna[i].nombre, nombre) == 0) return (int)i;
    if (g.ninterna >= GPA_PROF_MAX) return -1;
    g.interna[g.ninterna].nombre = nombre;
    g.interna[g.ninterna].presupuestoMs = 0.0;
    return (int)g.ninterna++;
}

GPA_Result GPA_ZonaBegin(const char* nombre, double presupuestoMs)
{
    if (!g.reloj) return GPA_ERR_RELOJ;
    if (!nombre) return GPA_ERR_ARGS;
    if (g.prof >= GPA_PROF_DEPTH) return GPA_ERR_LLENO;
    int idx = interna_de(nombre);
    if (idx < 0) return GPA_ERR_LLENO;
    if (g.interna[idx].presupuestoMs == 0.0 && presupuestoMs > 0.0)
        g.interna[idx].presupuestoMs = presupuestoMs;

    Marco* m = &g.pila[g.prof];
    m->idx = (uint32_t)idx;
    m->cubierto = 0;
    for (int i = 0; i < g.prof; ++i)
        if (g.pila[i].idx == (uint32_t)idx) { m->cubierto = 1; break; }
    m->t0 = g.reloj(g.relojUd);   /* 1ª llamada de reloj de la zona */
    ++g.prof;
    return GPA_OK;
}

GPA_Result GPA_ZonaEnd(void)
{
    if (!g.reloj) return GPA_ERR_RELOJ;
    if (g.prof <= 0) return GPA_ERR_ESTADO;
    --g.prof;
    Marco* m = &g.pila[g.prof];
    double t1 = g.reloj(g.relojUd);   /* 2ª llamada de reloj de la zona */
    double total = t1 - m->t0;
    uint32_t idx = m->idx;
    ++g.hits[idx];
    /* total = suma de spans NO cubiertos por un ancestro del mismo nombre
     * (la recursión no duplica el muro); hijos sube al padre directo */
    if (!m->cubierto) g.total[idx] += total;
    if (g.prof > 0)
        g.hijos[g.pila[g.prof - 1].idx] += total;  /* sube al padre directo */
    return GPA_OK;
}

void GPA_FrameBegin(void)
{
    memset(g.hits, 0, sizeof g.hits);
    memset(g.total, 0, sizeof g.total);
    memset(g.hijos, 0, sizeof g.hijos);
    g.prof = 0;
}

void GPA_FrameEnd(void)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < g.ninterna; ++i) {
        if (g.hits[i] == 0) continue;
        GPA_ZonaStat* s = &g.congelado[n++];
        s->nombre = g.interna[i].nombre;
        s->hits = g.hits[i];
        s->totalMs = g.total[i];
        s->selfMs = g.total[i] - g.hijos[i];   /* R3: exacto con reloj inyectable */
        s->presupuestoMs = g.interna[i].presupuestoMs;
        s->exceso = (s->presupuestoMs > 0.0 && s->totalMs > s->presupuestoMs);
    }
    g.ncongelado = n;
    g.hay_congelado = 1;
}

uint32_t GPA_ZonaCount(void) { return g.hay_congelado ? g.ncongelado : 0; }

GPA_Result GPA_ZonaAt(uint32_t i, GPA_ZonaStat* out)
{
    if (!out) return GPA_ERR_ARGS;
    if (!g.hay_congelado || i >= g.ncongelado) return GPA_ERR_ARGS;
    *out = g.congelado[i];
    return GPA_OK;
}

/* selección por selfMs descendente; empate EXACTO por nombre ascendente */
static int menor(const GPA_ZonaStat* a, const GPA_ZonaStat* b)
{
    if (a->selfMs > b->selfMs) return 1;
    if (a->selfMs < b->selfMs) return 0;
    return strcmp(a->nombre, b->nombre) < 0;
}

GPA_Result GPA_Top10(GPA_ZonaStat out[GPA_TOP], uint32_t* n)
{
    if (!out || !n) return GPA_ERR_ARGS;
    if (!g.hay_congelado) return GPA_ERR_ESTADO;
    *n = g.ncongelado < GPA_TOP ? g.ncongelado : GPA_TOP;
    /* selección por inserción estable sobre una copia parcial:
     * para cada puesto, el mejor restante (determinista, sin malloc) */
    int usado[GPA_PROF_MAX];
    memset(usado, 0, sizeof usado);
    for (uint32_t k = 0; k < *n; ++k) {
        int mejor = -1;
        for (uint32_t i = 0; i < g.ncongelado; ++i) {
            if (usado[i]) continue;
            if (mejor < 0 || menor(&g.congelado[i], &g.congelado[mejor]))
                mejor = (int)i;
        }
        usado[mejor] = 1;
        out[k] = g.congelado[mejor];
    }
    return GPA_OK;
}

GPA_Result GPA_Reporte(char* buf, size_t cap, size_t* usados)
{
    if (!buf || cap == 0) return GPA_ERR_ARGS;
    if (!g.hay_congelado) return GPA_ERR_ESTADO;
    size_t u = 0;
    u += (size_t)snprintf(buf + u, cap - u, "PERF: %u zonas\n",
                          (unsigned)g.ncongelado);
    for (uint32_t i = 0; i < g.ncongelado; ++i) {
        const GPA_ZonaStat* s = &g.congelado[i];
        u += (size_t)snprintf(buf + u, cap - u,
                              "%-24s hits=%-6u total=%9.4f self=%9.4f %s\n",
                              s->nombre, (unsigned)s->hits, s->totalMs,
                              s->selfMs,
                              s->exceso ? "EXCESO" : "OK");
    }
    if (usados) *usados = u;
    return GPA_OK;
}
