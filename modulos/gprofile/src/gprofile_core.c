/* gprofile_core.c v0.1.0 — núcleo del profiler de zonas (ver gprofile.h)
 * C99, cero malloc, un hilo. Contrato: docs/DISENO.md.
 * Nota de layout: GFPZona comparte prefijo con GFPZoneStats (5 campos
 * idénticos) — el cast de GFP_ZoneStats es seguro por prefijo, nunca
 * a ciegas (lección gmesh). */
/* Reloj de plataforma: POSIX clock_gettime (CLOCK_MONOTONIC). */
#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 199309L
#endif

#include "gprofile.h"

#include <string.h>
#include <stdio.h>
#include <time.h>

typedef struct GFPZona {
    const char* nombre;            /* apunta a gp.nombres[id], válido hasta Reset */
    unsigned    llamadas;
    unsigned long long total_ns;   /* inclusivo acumulado del frame */
    unsigned long long self_ns;    /* calculado al cerrar frame */
    unsigned long long max_ns;
    /* --- fin del prefijo GFPZoneStats --- */
    unsigned long long hijos_ns;   /* interno: suma de totales de hijos directos */
    unsigned usada;
} GFPZona;

typedef struct GFPNivel {
    int zona;
    unsigned long long inicio_ns;
    unsigned long long hijos_ns;   /* acumula totales de hijos directos de esta invocación */
} GFPNivel;

static struct {
    unsigned iniciado;
    GFPZona zonas[GFP_MAX_ZONAS];
    char nombres[GFP_MAX_ZONAS][GFP_NOMBRE_MAX];
    GFPNivel pila[GFP_MAX_PROFUNDA];
    int profundo;
    int profundo_max;
    unsigned frame_activo;
    unsigned frames;
    unsigned long long (*reloj)(void*);
    void* reloj_ud;
} gp;

static unsigned long long reloj_ns(void)
{
    if (gp.reloj) return gp.reloj(gp.reloj_ud);
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (unsigned long long)ts.tv_sec * 1000000000ull
         + (unsigned long long)ts.tv_nsec;
}

int GFP_Init(void)
{
    if (gp.iniciado) return GFP_ERR_INIT;
    memset(&gp, 0, sizeof gp);
    gp.iniciado = 1;
    return GFP_OK;
}

void GFP_Reset(void)
{
    memset(&gp, 0, sizeof gp);
}

void GFP_SetClock(unsigned long long (*fn)(void*), void* ud)
{
    gp.reloj = fn;
    gp.reloj_ud = ud;
}

int GFP_Profundo(void)
{
    return gp.iniciado ? gp.profundo : GFP_ERR_INIT;
}

unsigned GFP_Frames(void)
{
    return gp.frames;
}

static int zona_de(const char* nombre)
{
    for (int i = 0; i < GFP_MAX_ZONAS; i++)
        if (gp.zonas[i].usada && strcmp(gp.nombres[i], nombre) == 0)
            return i;
    return -1;
}

int GFP_ZonaId(const char* nombre)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (!nombre) return GFP_ERR_NULL;
    return zona_de(nombre);
}

int GFP_FrameBegin(void)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (gp.profundo != 0 || gp.frame_activo) return GFP_ERR_FRAME;
    for (int i = 0; i < GFP_MAX_ZONAS; i++) {
        GFPZona* z = &gp.zonas[i];
        z->llamadas = 0;
        z->total_ns = 0;
        z->self_ns = 0;
        z->max_ns = 0;
        z->hijos_ns = 0;
    }
    gp.frame_activo = 1;
    return GFP_OK;
}

int GFP_Begin(const char* nombre)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (!nombre) return GFP_ERR_NULL;
    if (!gp.frame_activo) return GFP_ERR_FRAME;
    if (gp.profundo >= GFP_MAX_PROFUNDA) return GFP_ERR_LLENO;
    int id = zona_de(nombre);
    if (id < 0) {
        int libre = -1;
        for (int i = 0; i < GFP_MAX_ZONAS; i++)
            if (!gp.zonas[i].usada) { libre = i; break; }
        if (libre < 0) return GFP_ERR_LLENO;
        if (strlen(nombre) >= GFP_NOMBRE_MAX) return GFP_ERR_LLENO;
        strcpy(gp.nombres[libre], nombre);
        gp.zonas[libre].usada = 1;
        gp.zonas[libre].nombre = gp.nombres[libre];
        id = libre;
    }
    GFPNivel* n = &gp.pila[gp.profundo++];
    n->zona = id;
    n->inicio_ns = reloj_ns();
    n->hijos_ns = 0;
    if (gp.profundo > gp.profundo_max) gp.profundo_max = gp.profundo;
    return GFP_OK;
}

int GFP_End(void)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (gp.profundo == 0) return GFP_ERR_VACIA;
    GFPNivel* n = &gp.pila[--gp.profundo];
    unsigned long long total = reloj_ns() - n->inicio_ns;
    GFPZona* z = &gp.zonas[n->zona];
    z->llamadas++;
    z->total_ns += total;
    z->hijos_ns += n->hijos_ns;   /* hijos directos contados en esta invocación */
    if (total > z->max_ns) z->max_ns = total;
    if (gp.profundo > 0)
        gp.pila[gp.profundo - 1].hijos_ns += total; /* el subárbol cuenta como hijo directo del padre */
    return GFP_OK;
}

int GFP_FrameEnd(void)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (!gp.frame_activo) return GFP_ERR_FRAME;
    if (gp.profundo != 0) return GFP_ERR_VACIA;
    for (int i = 0; i < GFP_MAX_ZONAS; i++) {
        GFPZona* z = &gp.zonas[i];
        if (z->usada)
            z->self_ns = z->total_ns >= z->hijos_ns
                       ? z->total_ns - z->hijos_ns : 0;
    }
    gp.frame_activo = 0;
    gp.frames++;
    return GFP_OK;
}

const GFPZoneStats* GFP_ZoneStats(int id)
{
    if (!gp.iniciado || id < 0 || id >= GFP_MAX_ZONAS) return NULL;
    if (!gp.zonas[id].usada) return NULL;
    return (const GFPZoneStats*)&gp.zonas[id];
}

int GFP_Top(GFPZoneStats* out, int max)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (!out) return GFP_ERR_NULL;
    if (max <= 0) return 0;
    GFPZoneStats vivas[GFP_MAX_ZONAS];
    int n = 0;
    for (int i = 0; i < GFP_MAX_ZONAS; i++) {
        if (!gp.zonas[i].usada) continue;
        GFPZoneStats* d = &vivas[n++];
        d->nombre = gp.zonas[i].nombre;
        d->llamadas = gp.zonas[i].llamadas;
        d->total_ns = gp.zonas[i].total_ns;
        d->self_ns = gp.zonas[i].self_ns;
        d->max_ns = gp.zonas[i].max_ns;
    }
    for (int i = 1; i < n; i++) {
        GFPZoneStats k = vivas[i];
        int j = i - 1;
        while (j >= 0 && (vivas[j].self_ns < k.self_ns
               || (vivas[j].self_ns == k.self_ns
                   && strcmp(vivas[j].nombre, k.nombre) > 0))) {
            vivas[j + 1] = vivas[j];
            j--;
        }
        vivas[j + 1] = k;
    }
    int m = n < max ? n : max;
    for (int i = 0; i < m; i++) out[i] = vivas[i];
    return m;
}

long GFP_Report(char* buf, size_t cap)
{
    if (!gp.iniciado) return GFP_ERR_INIT;
    if (!buf) return GFP_ERR_NULL;
    GFPZoneStats orden[GFP_MAX_ZONAS];
    int n = GFP_Top(orden, GFP_MAX_ZONAS);
    if (n < 0) return n;
    long w = snprintf(buf, cap,
        "== gprofile overlay ==\n"
        "frame=%u zonas=%d profundo_max=%d\n"
        "%12s %12s %9s %12s  zona\n"
        "-----------------------------------------------\n",
        gp.frames, n, gp.profundo_max,
        "self_ns", "total_ns", "llamadas", "max_ns");
    if (w < 0 || (size_t)w >= cap) return -1;
    for (int i = 0; i < n; i++) {
        long l = snprintf(buf + w, cap - (size_t)w,
            "%12llu %12llu %9u %12llu  %s\n",
            orden[i].self_ns, orden[i].total_ns,
            orden[i].llamadas, orden[i].max_ns, orden[i].nombre);
        if (l < 0 || (size_t)(w + l) >= cap) return -1;
        w += l;
    }
    return w;
}
