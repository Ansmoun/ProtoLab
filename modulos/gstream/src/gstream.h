/* gstream — ProtoLab módulo 6: Carga y Descarga de 3D.
 *
 * El DIRECTOR de escena: parte el mundo en secciones (AABB descargables),
 * decide por tick qué es visible (frustum), qué nivel de detalle toca
 * (escalones por distancia) y qué se carga o descarga (cola PRESUPUESTADA
 * con histéresis). No renderiza ni carga bytes: entrega listas al dueño del
 * render. Determinista: misma cámara = mismas listas (contrato con gnet).
 * C99 puro, sin raylib, sin malloc por tick.
 */
#ifndef GSTREAM_H
#define GSTREAM_H

#include <stdbool.h>
#include <stdint.h>

#define GSTREAM_VERSION "gstream v0.3.0"

/* ---------------- presupuestos (0 = defecto) ------------------------------ */

typedef struct GSTConfig {
    uint32_t maxSections; /* 0 = 512 secciones */
    uint32_t loadBudget;  /* 0 = 2 cargas por tick como máximo */
    float loadDist;       /* 0 = 80: radio de carga */
    float unloadDist;     /* 0 = 100: radio de descarga (>= loadDist) */
    /* --- F0 --- */
    float preloadDist;    /* 0 = OFF: banda de precarga (loadDist, X] */
    float velBias;        /* 0 = 0.25: sesgo de prioridad por velocidad
                           * de cámara (clamp 0..0.95) */
    uint32_t ioBudget;    /* 0 = sin techo: unidades de IO (loadCost) por
                           * tick; corta con el primero que se agote junto
                           * a loadBudget (secciones) */
} GSTConfig;

/* ---------------- cámara (un dato, no un objeto de raylib) ----------------- */

typedef struct GSTCamera {
    float px, py, pz;  /* posición */
    float fx, fy, fz;  /* forward (lo normaliza el módulo) */
    float fovYDeg;     /* 0 = 60 */
    float aspect;      /* 0 = 16/9 */
    float nearZ, farZ; /* 0 = 0.1 / 500 */
} GSTCamera;

/* ---------------- secciones ------------------------------------------------- */

#define GST_MAX_LODS 4

typedef struct GSTSectionDesc {
    float minx, miny, minz; /* AABB de la sección */
    float maxx, maxy, maxz;
    uint32_t lodCount;      /* 1..GST_MAX_LODS escalones (0 = 1) */
    float lods[GST_MAX_LODS - 1]; /* distancias de cambio, crecientes */
    uint32_t instances;     /* copias del recurso que viven aquí */
    uint32_t loadCost;      /* F0: unidades de IO que consume cargar la
                             * sección (0 = 1). PESO declarado, no bytes. */
} GSTSectionDesc;

typedef struct GSTSection {
    uint32_t id;
    bool loaded;
    bool queued;     /* en la cola de carga */
    bool visible;    /* cargada y dentro del frustum este tick */
    uint32_t lod;    /* LOD seleccionado este tick (0 = máximo detalle) */
    uint32_t instances;
} GSTSection;

typedef struct GSTWorld GSTWorld;

GSTWorld* GST_New(const GSTConfig* cfg);
void GST_Free(GSTWorld* w);

GSTSection* GST_AddSection(GSTWorld* w, const GSTSectionDesc* d);
void GST_RemoveSection(GSTWorld* w, GSTSection* s); /* swap-remove */
uint32_t GST_SectionCount(const GSTWorld* w);
GSTSection* GST_SectionAt(GSTWorld* w, uint32_t i); /* índice vivo actual */

/* el tick del director: una llamada por frame con la cámara */
void GST_Tick(GSTWorld* w, const GSTCamera* cam);

/* ---------------- resultados del último tick -------------------------------- */

uint32_t GST_VisibleCount(const GSTWorld* w);
const GSTSection* GST_VisibleAt(const GSTWorld* w, uint32_t i);
uint32_t GST_LoadedCount(const GSTWorld* w);
uint32_t GST_JustLoadedCount(const GSTWorld* w);   /* este tick */
const GSTSection* GST_JustLoadedAt(const GSTWorld* w, uint32_t i);
uint32_t GST_JustUnloadedCount(const GSTWorld* w); /* este tick */
const GSTSection* GST_JustUnloadedAt(const GSTWorld* w, uint32_t i);

/* distancia de la cámara al AABB de la sección (0 si dentro) */
float GST_SectionDist(const GSTWorld* w, const GSTSection* s);

/* F0: presupuesto de IO y cola (orden de PRIORIDAD, no de llegada) */
uint32_t GST_IoLeft(const GSTWorld* w);   /* unidades no consumidas por el
                                           * último Tick (se repone cada tick) */
uint32_t GST_QueueCount(const GSTWorld* w);
const GSTSection* GST_QueueAt(const GSTWorld* w, uint32_t i);

#endif /* GSTREAM_H */
