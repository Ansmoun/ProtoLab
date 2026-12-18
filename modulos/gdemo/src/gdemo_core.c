/* gdemo — núcleo (escenas headless; sin raylib, sin malloc) */
#include "gdemo.h"
#include "gprofile.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    char     nombre[GDM_NOMBRE_MAX];
    uint32_t frames;
    void  (*iniciar)(void* ud);
    void  (*avanzar)(uint32_t frame, void* ud);
    uint32_t (*huella)(void* ud);
    void*    ud;
} Escena;

typedef struct {
    Escena escenas[GDM_MAX_ESCENAS];
    uint32_t nescenas;
    int perfil;
} Estado;

static Estado g;

/* snprintf acumulado honesto: suma lo ESCRITO (truncado si no cabe) */
static size_t acc(size_t u, size_t cap, int w)
{
    if (w < 0) w = 0;
    if ((size_t)w > cap - u - 1) w = (int)(cap - u - 1);
    return u + (size_t)w;
}

const char* GDM_ResultStr(GDM_Result r)
{
    switch (r) {
    case GDM_OK:         return "OK";
    case GDM_ERR_ARGS:   return "ARGS";
    case GDM_ERR_LLENO:  return "LLENO";
    case GDM_ERR_ESTADO: return "ESTADO";
    }
    return "?";
}

void GDM_Init(void) { memset(&g, 0, sizeof g); }
void GDM_Shutdown(void) { GDM_Init(); }

void GDM_Perfil(int activar) { g.perfil = activar ? 1 : 0; }

GDM_Result GDM_Registrar(const GDM_Escena* e)
{
    if (!e || !e->nombre || !e->nombre[0] || !e->iniciar || !e->avanzar ||
        !e->huella)
        return GDM_ERR_ARGS;
    if (strlen(e->nombre) >= GDM_NOMBRE_MAX) return GDM_ERR_ARGS;
    if (g.nescenas >= GDM_MAX_ESCENAS) return GDM_ERR_LLENO;
    for (uint32_t i = 0; i < g.nescenas; ++i)
        if (strcmp(g.escenas[i].nombre, e->nombre) == 0) return GDM_ERR_LLENO;

    Escena* d = &g.escenas[g.nescenas++];
    size_t n = strlen(e->nombre);
    memcpy(d->nombre, e->nombre, n);
    d->nombre[n] = 0;
    d->frames = e->frames;
    d->iniciar = e->iniciar;
    d->avanzar = e->avanzar;
    d->huella = e->huella;
    d->ud = e->ud;
    return GDM_OK;
}

uint32_t GDM_Count(void) { return g.nescenas; }

/* corre la escena: iniciar + n avances (con o sin zonas de perfil);
 * devuelve la huella del estado final */
static uint32_t correr(const Escena* e, uint32_t n)
{
    e->iniciar(e->ud);
    for (uint32_t f = 0; f < n; ++f) {
        if (g.perfil) {
            if (GPA_ZonaBegin(e->nombre, 0.0) != GPA_OK) g.perfil = 0;
        }
        e->avanzar(f, e->ud);
        if (g.perfil) GPA_ZonaEnd();
    }
    return e->huella(e->ud);
}

static int zona_sesion(void)
{
    if (!g.perfil) return 0;
    if (GPA_ZonaBegin("demo", 0.0) != GPA_OK) {
        g.perfil = 0;
        return 0;
    }
    return 1;
}

GDM_Result GDM_Auto(char* buf, size_t cap, size_t* usados)
{
    if (!buf || cap == 0) return GDM_ERR_ARGS;
    int sesion = zona_sesion();
    size_t u = 0;
    u = acc(u, cap, snprintf(buf + u, cap - u, "DEMO auto: %u escenas\n",
                             (unsigned)g.nescenas));
    for (uint32_t i = 0; i < g.nescenas; ++i) {
        const Escena* e = &g.escenas[i];
        uint32_t h = correr(e, e->frames);
        u = acc(u, cap, snprintf(buf + u, cap - u,
                                 "%s frames=%u huella=%08x\n",
                                 e->nombre, (unsigned)e->frames, h));
    }
    if (sesion) GPA_ZonaEnd();
    if (usados) *usados = u;
    return GDM_OK;
}

static const Escena* buscar(const char* nombre)
{
    if (!nombre) return 0;
    for (uint32_t i = 0; i < g.nescenas; ++i)
        if (strcmp(g.escenas[i].nombre, nombre) == 0) return &g.escenas[i];
    return 0;
}

GDM_Result GDM_Shot(const char* nombre, uint32_t n,
                    char* buf, size_t cap, size_t* usados)
{
    if (!buf || cap == 0) return GDM_ERR_ARGS;
    const Escena* e = buscar(nombre);
    if (!e) return GDM_ERR_ESTADO;
    if (n > e->frames) return GDM_ERR_ESTADO;   /* no se inventan frames */
    int sesion = zona_sesion();
    uint32_t h = correr(e, n);
    size_t u = 0;
    u = acc(0, cap, snprintf(buf, cap, "DEMO shot %s frames=%u huella=%08x\n",
                             e->nombre, (unsigned)n, h));
    if (sesion) GPA_ZonaEnd();
    if (usados) *usados = u;
    return GDM_OK;
}
