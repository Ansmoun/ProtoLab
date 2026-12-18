/* gprofile — zonas jerárquicas de perfil (F2 #7, catálogo §6.10).
 * Reloj INYECTABLE (determinismo de la casa), self-time exacto, top-10
 * determinista y reporte textual reproducible. Sin raylib, sin malloc,
 * sin reloj real en la lógica verificada. No duplica telemetry/rlt:
 * la jerarquía y el tiempo propio son la dimensión nueva.
 */
#ifndef GPROFILE_H
#define GPROFILE_H

#include <stddef.h>
#include <stdint.h>

#define GPA_PROF_MAX    256
#define GPA_PROF_DEPTH  16
#define GPA_TOP         10

typedef struct {
    const char* nombre;      /* internado, estable */
    uint32_t hits;
    double totalMs;          /* incluye hijos */
    double selfMs;           /* total - hijos */
    double presupuestoMs;    /* 0 = sin presupuesto */
    int    exceso;           /* presupuesto > 0 y total > presupuesto */
} GPA_ZonaStat;

typedef double (*GPA_RelojFn)(void* ud);   /* ms monótonos inyectables */

typedef enum {
    GPA_OK = 0,
    GPA_ERR_ARGS,
    GPA_ERR_LLENO,
    GPA_ERR_ESTADO,
    GPA_ERR_RELOJ
} GPA_Result;

const char* GPA_ResultStr(GPA_Result r);

GPA_Result GPA_SetReloj(GPA_RelojFn fn, void* ud);

GPA_Result GPA_ZonaBegin(const char* nombre, double presupuestoMs);
GPA_Result GPA_ZonaEnd(void);

void GPA_FrameBegin(void);
void GPA_FrameEnd(void);

uint32_t   GPA_ZonaCount(void);
GPA_Result GPA_ZonaAt(uint32_t i, GPA_ZonaStat* out);
GPA_Result GPA_Top10(GPA_ZonaStat out[GPA_TOP], uint32_t* n);
GPA_Result GPA_Reporte(char* buf, size_t cap, size_t* usados);

void GPA_Init(void);
void GPA_Shutdown(void);

#endif /* GPROFILE_H */
