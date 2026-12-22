/* gworld — ProtoLab módulo 27: Entidades, escena y ciclo de vida (P-01 v0.1)
 *
 * El dueño del mundo: tabla plana de entidades con ids generacionales
 * (estilo edict de Quake/GoldSrc: handle = gen<<16|index, lápida al
 * liberar, el handle viejo nunca resucita), composición por componentes
 * en tablas planas por tipo (attach/get/detach O(1), slots fijos), y
 * queries por tipo en orden de índice (determinista). El tick es por
 * fases con orden fijo: el consumidor llama; el mundo garantiza orden
 * y que los muertos no piensan. C99 puro, cero malloc tras Init.
 * Diseño: docs/ENGINE.md.
 */
#ifndef GWORLD_H
#define GWORLD_H

#include <stdbool.h>
#include <stdint.h>

#define GWORLD_VERSION "gworld v0.4.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GWResult {
    GW_OK = 0,
    GW_ERR_ARG = -1,        /* argumento inválido (tipo no registrado, etc.) */
    GW_ERR_FULL = -2,       /* techo de entidades o de slots de componente */
    GW_ERR_NOT_FOUND = -3   /* handle muerto / componente no adjunto */
} GWResult;

#define GW_ALIVE_NO 0        /* GW_Alive(false) para handle viejo/muerto */

typedef uint32_t GWEntity;   /* gen<<16 | index; 0 = handle nulo */

typedef struct GWConfig {
    uint32_t maxEntities;    /* 0 = 4096 */
    uint32_t maxTypes;       /* 0 = 16 tipos de componente */
} GWConfig;

typedef struct GWCompType {
    uint32_t slotSize;       /* bytes por entidad (0 = sin datos, solo flag) */
    uint32_t maxSlots;       /* 0 = maxEntities */
    const char *name;        /* diagnóstico; puede ser NULL */
} GWCompType;

typedef struct GWStats {
    uint32_t live;           /* entidades vivas ahora */
    uint64_t spawnedTotal;
    uint64_t destroyedTotal;
    uint64_t genMax;         /* generación máxima alcanzada (lápidas) */
} GWStats;

/* Vida del mundo */
int  GW_Init(const GWConfig *cfg);
void GW_Shutdown(void);
int  GW_RegisterType(const GWCompType *t);   /* id >= 0 o error */

/* Ciclo de vida */
GWEntity GW_Spawn(void);                 /* 0 si mundo lleno */
int      GW_Destroy(GWEntity e);         /* lápida; OK / NOT_FOUND */
int      GW_Alive(GWEntity e);
uint32_t GW_Generation(GWEntity e);

/* Componentes */
int GW_Attach(GWEntity e, int typeId, const void *data);  /* data opcional si slotSize=0 */
int GW_Detach(GWEntity e, int typeId);
void *GW_Get(GWEntity e, int typeId);    /* NULL si muerto o sin componente */
int  GW_Has(GWEntity e, int typeId);     /* 1/0, o <0 si handle malo */

/* Query por tipo: iteración en orden de índice (determinista).
 * Uso: for (GWEntity e = GW_QueryFirst(t); e; e = GW_QueryNext(t, e)) */
GWEntity GW_QueryFirst(int typeId);
GWEntity GW_QueryNext(int typeId, GWEntity prev);

/* Jerarquía padre/hijo (v0.4): un padre por entidad, hijos en orden de
 * índice (determinista). GW_SetParent con padre 0 desparenta; ciclos
 * rechazados; GW_Destroy de un padre destruye en cascada (hijos primero,
 * índice ascendente, lápidas contables). Los handles se validan: un
 * padre muerto no se ve por ninguna consulta. */
int      GW_SetParent(GWEntity e, GWEntity parent); /* OK/ARG/NOT_FOUND */
GWEntity GW_Parent(GWEntity e);                    /* 0 = sin padre */
GWEntity GW_ChildFirst(GWEntity parent);            /* índice ascendente */
GWEntity GW_ChildNext(GWEntity parent, GWEntity prev);

/* Query multi-tipo (v0.3): intersección de DOS tipos, mismo orden
 * determinista. typeIdB < 0 = solo A. */
GWEntity GW_Query2First(int typeIdA, int typeIdB);
GWEntity GW_Query2Next(int typeIdA, int typeIdB, GWEntity prev);

/* Iterador por MÁSCARA de tipos (v0.5): entidades vivas con TODOS los
 * tipos cuyo bit (typeId, 0..31) esté a 1 en typeMask, en índice
 * ascendente (determinista). Máscara 0 o con un bit fuera de rango
 * (>= tipos registrados) retorna 0 (sin resultados). Uso:
 * for (GWEntity e = GW_QueryMaskFirst(m); e; e = GW_QueryMaskNext(m, e)) */
GWEntity GW_QueryMaskFirst(uint32_t typeMask);
GWEntity GW_QueryMaskNext(uint32_t typeMask, GWEntity prev);

/* Consulta directa por índice (para iterar TODO el mundo en orden) */
GWEntity GW_EntityAt(uint32_t index);    /* 0 si fuera de rango o muerta */

/* Serialización de escena (v0.2): formato GWLD1 determinista.
 * GW_Save vuelca TODAS las ranuras (celdas gen/flags + componentes usados
 * y sus datos). GW_Load exige un mundo RECÉN iniciado con maxEntities y
 * los tipos registrados en el MISMO orden y con los MISMOS tamaños. */
#define GWLD1_MAGIC 0x31444C57u   /* "GWLD1" little-endian (v0.2, sin jerarquía) */
#define GWLD2_MAGIC 0x32444C57u   /* "GWLD2" little-endian (v0.4: + padres) */
int  GW_Save(void *buf, uint32_t cap, uint32_t *sizeOut);  /* OK o FULL */
int  GW_Load(const void *buf, uint32_t size);              /* OK o ARG */

const GWStats *GW_Stats(void);
const char *GW_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GWORLD_H */
