/* gmat — ProtoLab módulo 24 (P-03/B7): materiales declarativos
 *
 * Registro en datos (nombre, clase de sort, estado de pasada), cola con
 * sort key de 64 bits (clase | profundidad | secuencia), radix sort
 * estable de 4 pasadas, cache de estado por hash y material por
 * defecto. Contrato: ficha alfa-S1 (Central). C99 puro.
 *
 * v0.3.0 (pase F0): modelo de shading unificado como dato del material
 * (UNLIT/LAMBERT/PHONG), uniforms reflejo de la API (tabla canónica por
 * modelo, bloque float[16] con slots) e instancias de material con
 * override por slot (G2: ShaderMaterial sobre base). Fichas:
 * filament/alfa-F1 + godot/alfa-G2. Ver docs/DISENO.md.
 */
#ifndef GMAT_H
#define GMAT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GMAT_VERSION "gmat v0.3.0"
#define GMAT_MAX_NAME 31 /* tope del nombre (el host dimensiona storage) */
#define GMAT_BLOCK 16    /* uniformes: 16 floats por material/instancia */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GMatResult {
    GMAT_OK = 0,
    GMAT_ERR_ARG = -1,
    GMAT_ERR_FULL = -2,      /* registro lleno o cola llena */
    GMAT_ERR_DUP = -3        /* nombre duplicado */
} GMatResult;

/* Clases de sort fijas, orden de época (techo 8). */
typedef enum GMatClass {
    GMAT_CL_BACKGROUND = 0,
    GMAT_CL_OPAQUE = 1,
    GMAT_CL_DECAL = 2,
    GMAT_CL_ALPHA = 3,
    GMAT_CL_FX = 4,
    GMAT_CL_POST_PROCESS = 5,
    GMAT_CL_COUNT = 6
} GMatClass;

/* Modelo de shading unificado (F1: el material ESCOGE el modelo, no el
 * renderer; G2: los enums SON la interfaz). Epoca: sin PBR. */
typedef enum GMatShading {
    GMAT_SH_UNLIT   = 0,   /* sin luz: color puro (HUD, FX, decals) */
    GMAT_SH_LAMBERT = 1,   /* difuso N·L */
    GMAT_SH_PHONG   = 2    /* difuso + especular (shininess) */
} GMatShading;

/* Uniform reflejo de la API (F1: parámetros con tipo; G2: offsets
 * calculados). El valor del enum = nº de floats del tipo. */
typedef enum GMatUType {
    GMAT_U_FLOAT = 1,
    GMAT_U_VEC2  = 2,
    GMAT_U_VEC3  = 3,
    GMAT_U_VEC4  = 4
} GMatUType;

typedef struct GMatUniformDesc {
    const char* name;   /* nombre canónico (el backend busca por él) */
    GMatUType   type;
    uint8_t     slot;   /* offset en floats dentro del bloque [0,15] */
} GMatUniformDesc;

/* Estado de pasada: UNA fuente de verdad para coverage y cache. */
typedef struct GMatState {
    bool  blend;        /* mezcla real → cola transparente */
    bool  depth_write;
    bool  cull_back;
    float alpha_ref;    /* >0 ⇒ perforado (va al pase opaco con test) */
} GMatState;

typedef struct GMatDef {
    const char* name;      /* único, no NULL, no vacío */
    GMatClass   cls;       /* clase base de sort */
    int         sort_off;  /* fino, ∈ [-8, 7] */
    GMatState   state;
    uint32_t    shader_id; /* opaco para el renderer */
    GMatShading shading;   /* v0.3: modelo de shading unificado */
    float       block[GMAT_BLOCK]; /* v0.3: defaults de uniforms (slots) */
} GMatDef;

/* v0.3: instancia de material (G2: ShaderMaterial sobre base). Los
 * overrides son por SLOT de float; mask bit s = float s sobreescrito. */
typedef struct GMatInst {
    int      base_id;
    uint32_t override_mask;
    float    block[GMAT_BLOCK];
} GMatInst;

typedef struct GMatStats {
    uint32_t submits;
    uint32_t sorted;          /* invocaciones a Sort */
    uint32_t state_changes;   /* transiciones reales de estado */
    uint32_t ooms;            /* cola llena */
    uint32_t chain_draws;     /* v0.2: draws de next_pass (no ocupan cola) */
} GMatStats;

typedef struct GMatSystem {
    GMatDef*  mats;
    char*     names;    /* GMAT_MAX_NAME+1 por material */
    int*      next;     /* v0.2: cadena next_pass por material (-1 = ninguna) */
    int       max_mats;
    int       count;

    uint64_t* keys;     /* cola */
    uint16_t* idx;
    uint64_t* tmp_keys;
    uint16_t* tmp_idx;
    int       max_items;
    int       items;

    uint64_t last_state; /* hash del estado dibujado (cache) */
    GMatStats stats;

    GMatInst* insts;    /* v0.3: storage de instancias (host) */
    int       max_insts;
    int       inst_count;
} GMatSystem;

typedef enum GMatKeyMode {
    GMAT_SORT_SEQ = 0,     /* opaco: minimiza cambios de estado (secuencia) */
    GMAT_SORT_DEPTH = 1    /* transparente: lejos primero */
} GMatKeyMode;

/* ---- registro (los defs se copian; el nombre se copia también) ---- */

/* El host posee el sistema y los storages (cero malloc).
 * next_storage: v0.2, un int por material (cadena next_pass). */
GMatResult GMAT_Init(GMatSystem* s, GMatDef* mat_storage, int max_mats,
                     char* name_storage, size_t name_cap, int* next_storage);

/* El id 0 es el material por defecto "default" (registrado en Init). */
GMatResult GMAT_Register(GMatSystem* s, const GMatDef* def, int* out_id);

/* -1 si no existe (el llamante usa entonces GMAT_DefaultId(s)). */
int GMAT_Find(const GMatSystem* s, const char* name);
int GMAT_DefaultId(const GMatSystem* s);
const GMatDef* GMAT_Get(const GMatSystem* s, int id);

/* ---- cola con sort key y radix sort --------------------------------- */

GMatResult GMAT_QueueInit(GMatSystem* s, uint64_t* key_storage,
                          uint16_t* idx_storage, uint64_t* tmp_key,
                          uint16_t* tmp_idx, int max_items);

/* depth ∈ [0,1] normalizado (0 = cerca). seq = orden de envío. */
GMatResult GMAT_Submit(GMatSystem* s, int mat_id, float depth,
                       GMatKeyMode mode, uint32_t seq);

/* Radix estable de 4 pasadas de 16 bits (sin alloc). */
void GMAT_Sort(GMatSystem* s);

/* "Dibujo" simulado: recorre la cola ordenada y cuenta cambios de
 * estado REALES (transiciones del hash de estado). Devuelve draws. */
int GMAT_Walk(GMatSystem* s);

int GMAT_QueueCount(const GMatSystem* s);
uint64_t GMAT_QueueKey(const GMatSystem* s, int i);
int GMAT_QueueMat(const GMatSystem* s, int i); /* id del material en i */

/* hash del estado (cache de pipelines): dos materiales con igual
 * estado NO cuentan como cambio en los stats. */
uint32_t GMAT_StateHash(const GMatState* st);

/* ---- v0.2: next_pass encadenable (G2) -------------------------------- */

/* Encadena: tras dibujar `id`, Walk dibuja `next_id` INMEDIATAMENTE con
 * el mismo sort (no ocupa hueco de cola; herede clave y profundidad).
 * next_id = -1 desencadena. Valida: ids existentes, no auto-ciclo, y
 * que la cadena resultante no cierre ciclo (check O(prof)). */
GMatResult GMAT_SetNextPass(GMatSystem* s, int id, int next_id);
int GMAT_NextPass(const GMatSystem* s, int id); /* -1 si ninguna */

/* ---- v0.3: shading + uniforms reflejo de la API ---------------------- */

/* Tabla canónica de uniformes POR MODELO (dato estático, no código):
 * devuelve el nº de uniformes y copia el puntero a la tabla. */
int GMAT_UniformDescs(GMatShading sh, const GMatUniformDesc** out);

/* Hash de pipeline: estado de pasada + modelo de shading (dos materiales
 * con igual raster-state pero distinto shading SON cambio de pipeline). */
uint32_t GMAT_PipelineHash(const GMatDef* d);

/* Escribe/lee un uniforme del bloque del material por NOMBRE canónico.
 * n debe ser exactamente el nº de floats del tipo; si no, GMAT_ERR_ARG
 * sin escribir. Los defaults se escriben en Register. */
GMatResult GMAT_SetUniform(GMatSystem* s, int mat_id, const char* name,
                           const float* v, int n);
GMatResult GMAT_GetUniform(const GMatSystem* s, int mat_id,
                           const char* name, float* out, int n);

/* ---- v0.3: instancias de material (G2: ShaderMaterial sobre base) ---- */

/* Storage de instancias del host (cero malloc tras Init). */
GMatResult GMAT_InstInit(GMatSystem* s, GMatInst* storage, int max_insts);

/* Crea una instancia: hereda el bloque COMPLETO del base, mask 0. */
GMatResult GMAT_InstCreate(GMatSystem* s, int base_id, int* out_iid);

/* Override por nombre canónico del shading del BASE; marca los bits del
 * mask de los slots escritos. */
GMatResult GMAT_InstSet(GMatSystem* s, int iid, const char* name,
                        const float* v, int n);

/* Bloque efectivo de la instancia (ya materializado en create/set). */
GMatResult GMAT_InstResolve(const GMatSystem* s, int iid, float out[16]);
int         GMAT_InstBase(const GMatSystem* s, int iid);
int         GMAT_InstCount(const GMatSystem* s);

/* ---- observables (telemetry) ----------------------------------------- */

const GMatStats* GMAT_Stats(const GMatSystem* s);

#ifdef __cplusplus
}
#endif
#endif /* GMAT_H */
