/* ged — geditor (P-06) núcleo del INSPECTOR de escena en vivo.
 * Contrato S5 (ficha alfa-S5, cuartel Central-): inspector por SCHEMA
 * (no property-list dinámica), jerarquía de entidades, edición validada
 * con dirty flags, undo/redo multi-historia con MERGE por objetivo
 * (el merge de arrastres continuos de Godot G3, en versión determinista).
 *
 * C99 puro, cero malloc, cero relojes (el merge es por objetivo contiguo,
 * no por timestamp). La capa Nuklear llega en la siguiente unidad; este
 * núcleo es lo que esa capa leerá y escribirá.
 *
 * Compile-out: -DGED_DISABLED (modo fantasma).
 */
#ifndef GED_H
#define GED_H

#define GED_VERSION "ged v0.4.1 (S5-inspector+multi-doc)"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GED_DISABLED

/* presupuestos fijos (sin malloc) */
#ifndef GED_MAX_ENTITIES
#define GED_MAX_ENTITIES 128
#endif
#ifndef GED_MAX_SCHEMAS
#define GED_MAX_SCHEMAS 16
#endif
#ifndef GED_MAX_PROPS
#define GED_MAX_PROPS 8
#endif
#ifndef GED_MAX_COMPS_PER_ENT
#define GED_MAX_COMPS_PER_ENT 8
#endif
#ifndef GED_MAX_OPS
#define GED_MAX_OPS 256
#endif
#ifndef GED_MAX_DOCS
#define GED_MAX_DOCS 4
#endif
#ifndef GED_MAX_NAME
#define GED_MAX_NAME 32
#endif

/* tipos de propiedad (S5 §2: int/float/recurso/enum) */
enum {
    GED_T_INT = 0,
    GED_T_FLOAT = 1,
    GED_T_BOOL = 2,
    GED_T_ENUM = 3,   /* índice en la tabla de nombres del schema */
    GED_T_STR = 4     /* id de recurso (gassets) o texto corto */
};

typedef struct {
    char name[GED_MAX_NAME];
    unsigned char type;                    /* GED_T_* */
    char enum_names[8][GED_MAX_NAME];      /* solo GED_T_ENUM */
    int enum_count;
} GED_Prop;

typedef struct {
    char name[GED_MAX_NAME];
    int prop_count;
    GED_Prop props[GED_MAX_PROPS];
} GED_Schema;

typedef union {
    int i;        /* INT, BOOL (0/1), ENUM (índice) */
    float f;      /* FLOAT */
    char s[GED_MAX_NAME]; /* STR */
} GED_Value;

/* --- ciclo de vida ------------------------------------------------------- */
/* GED_Init reinicia el documento ACTIVO (no toca los demás). */
void GED_Init(void);

/* --- multi-documento (S5 §2: una historia de undo POR documento) ---------- */
/* Pool estático de GED_MAX_DOCS documentos. El documento 0 es el principal:
 * existe desde el arranque y NO se cierra (GED_DocClose(0) = false).
 * Toda la API global (entidades, schemas, edición, undo/redo, save/load,
 * selección, dirty) opera sobre el documento ACTIVO.
 * GED_DocOpen activa el documento que abre; cerrar el activo vuelve al 0.
 * Los schemas son POR documento: cada doc registra los suyos. */
int  GED_DocOpen(void);         /* abre y activa: handle, o -1 si el pool está lleno */
bool GED_DocClose(int doc);     /* libera la ranura (no el 0); activo→0 si era él */
bool GED_DocActivate(int doc);  /* cambia el documento activo */
int  GED_DocActive(void);       /* handle del documento activo */
int  GED_DocCount(void);        /* documentos abiertos (>= 1) */

/* --- schema (registro previo; el orden de registro = id) ------------------ */
int  GED_RegisterSchema(const GED_Schema* s); /* id o -1 si inválido/lleno */
int  GED_SchemaCount(void);
const GED_Schema* GED_SchemaOf(int schema_id);

/* --- entidades (ids estables por ranura; quitar libera la ranura) --------- */
int  GED_AddEntity(const char* name);         /* id o -1 */
bool GED_RemoveEntity(int ent);
bool GED_RenameEntity(int ent, const char* name);
int  GED_EntityCount(void);
const char* GED_EntityName(int ent);
bool GED_EntityAlive(int ent);

/* --- componentes por entidad ---------------------------------------------- */
int  GED_AddComp(int ent, int schema_id);     /* 1 ok / 0 dup / -1 lleno */
bool GED_HasComp(int ent, int schema_id);
int  GED_CompAt(int ent, int index);          /* i-ésimo schema_id o -1 */

/* --- jerarquía (S5 §2: árbol de entidades) -------------------------------- */
/* SetParent valida: entidad viva, padre vivo (o -1 = raíz) y SIN ciclos.
 * Quitar una entidad re-parenta sus hijos a su padre (sin huérfanos).
 * Los hijos se enumeran por ID ASCENDENTE (determinista).
 * El reparent es op de undo (sin merge); quitar entidad NO es undoable. */
bool GED_SetParent(int ent, int parent);      /* parent -1 = raíz */
int  GED_Parent(int ent);                     /* -1 si raíz o muerta */
int  GED_ChildCount(int parent);
int  GED_ChildAt(int parent, int index);      /* -1 si fuera de rango */
int  GED_Depth(int ent);                      /* raíz = 0; -1 si muerta */
int  GED_TreeAt(int root, int index);         /* preorden DFS del subárbol */

/* --- guardado redondo epairs versionado (S5 §2, T4) ------------------------ */
/* Formato texto "GEDSCENE 1": schemas + entidades + parent + comp + sval,
 * Write/Parse SIMÉTRICOS (toda línea que Write emite, Parse la lee).
 * Save devuelve bytes escritos (sin \0) o -1 si NO CABE (doc intacto).
 * Load es ATÓMICO: ante cualquier error el documento queda como estaba;
 * una carga exitosa REEMPLAZA todo (schemas incluidos) y limpia undo/redo.
 * Cadenas entre comillas (nombres y STR); sin comillas internas. */
int  GED_SaveText(char* out, int cap);
bool GED_LoadText(const char* text);

/* --- edición validada (S5: widgets por tipo) ------------------------------ */
/* Set valida: entidad viva, componente presente, propiedad existente y
 * tipo coincidente (enum en rango, str copiado con truncamiento seguro).
 * Empuja op de undo; si el TOPE de la pila es la MISMA propiedad, hace
 * MERGE (top.new = v): el arrastre continuo es UNA operación. */
bool GED_SetInt(int ent, int schema_id, const char* prop, int v);
bool GED_SetFloat(int ent, int schema_id, const char* prop, float v);
bool GED_SetBool(int ent, int schema_id, const char* prop, bool v);
bool GED_SetEnum(int ent, int schema_id, const char* prop, int index);
bool GED_SetStr(int ent, int schema_id, const char* prop, const char* v);

bool GED_GetInt(int ent, int schema_id, const char* prop, int* out);
bool GED_GetFloat(int ent, int schema_id, const char* prop, float* out);
bool GED_GetBool(int ent, int schema_id, const char* prop, bool* out);
bool GED_GetEnum(int ent, int schema_id, const char* prop, int* out);
bool GED_GetStr(int ent, int schema_id, const char* prop, char* out, int cap);

/* --- selección (inspector muestra UNA entidad) ---------------------------- */
void GED_Select(int ent);   /* -1 = nada */
int  GED_Selected(void);

/* --- dirty (guardado redondo: el save limpia) ------------------------------ */
/* GED_MarkDirty: para capas externas (dock de assets) que detectan cambios
 * fuera de un Set (p. ej. recarga de un recurso); entidad muerta = no-op. */
bool GED_Dirty(int ent);
void GED_ClearDirty(int ent);
void GED_MarkDirty(int ent);
int  GED_DirtyCount(void);

/* --- undo/redo (una historia por documento, S5 §2) ------------------------- */
bool GED_CanUndo(void);
bool GED_CanRedo(void);
bool GED_Undo(void);   /* restaura el valor previo de la última op */
bool GED_Redo(void);
int  GED_Ops(void);    /* operaciones en la pila de undo */
int  GED_Undone(void); /* operaciones en la pila de redo */

#else /* GED_DISABLED: el módulo NO EXISTE */

typedef int GED_SchemaGhost;
static inline void GED_Init(void) {}
static inline int GED_DocOpen(void) { return -1; }
static inline bool GED_DocClose(int d) { (void)d; return false; }
static inline bool GED_DocActivate(int d) { (void)d; return false; }
static inline int GED_DocActive(void) { return 0; }
static inline int GED_DocCount(void) { return 0; }
static inline int GED_RegisterSchema(const void* s) { (void)s; return -1; }
static inline int GED_SchemaCount(void) { return 0; }
static inline const void* GED_SchemaOf(int i) { (void)i; return 0; }
static inline int GED_AddEntity(const char* n) { (void)n; return -1; }
static inline bool GED_RemoveEntity(int e) { (void)e; return false; }
static inline bool GED_RenameEntity(int e, const char* n) { (void)e; (void)n; return false; }
static inline int GED_EntityCount(void) { return 0; }
static inline const char* GED_EntityName(int e) { (void)e; return 0; }
static inline bool GED_EntityAlive(int e) { (void)e; return false; }
static inline int GED_AddComp(int e, int s) { (void)e; (void)s; return -1; }
static inline bool GED_HasComp(int e, int s) { (void)e; (void)s; return false; }
static inline int GED_CompAt(int e, int i) { (void)e; (void)i; return -1; }
static inline bool GED_SetParent(int e, int p) { (void)e; (void)p; return false; }
static inline int GED_Parent(int e) { (void)e; return -1; }
static inline int GED_ChildCount(int p) { (void)p; return 0; }
static inline int GED_ChildAt(int p, int i) { (void)p; (void)i; return -1; }
static inline int GED_Depth(int e) { (void)e; return -1; }
static inline int GED_TreeAt(int r, int i) { (void)r; (void)i; return -1; }
static inline bool GED_SetInt(int e, int s, const char* p, int v) { (void)e;(void)s;(void)p;(void)v; return false; }
static inline bool GED_SetFloat(int e, int s, const char* p, float v) { (void)e;(void)s;(void)p;(void)v; return false; }
static inline bool GED_SetBool(int e, int s, const char* p, bool v) { (void)e;(void)s;(void)p;(void)v; return false; }
static inline bool GED_SetEnum(int e, int s, const char* p, int i) { (void)e;(void)s;(void)p;(void)i; return false; }
static inline bool GED_SetStr(int e, int s, const char* p, const char* v) { (void)e;(void)s;(void)p;(void)v; return false; }
static inline bool GED_GetInt(int e, int s, const char* p, int* o) { (void)e;(void)s;(void)p;(void)o; return false; }
static inline bool GED_GetFloat(int e, int s, const char* p, float* o) { (void)e;(void)s;(void)p;(void)o; return false; }
static inline bool GED_GetBool(int e, int s, const char* p, bool* o) { (void)e;(void)s;(void)p;(void)o; return false; }
static inline bool GED_GetEnum(int e, int s, const char* p, int* o) { (void)e;(void)s;(void)p;(void)o; return false; }
static inline bool GED_GetStr(int e, int s, const char* p, char* o, int c) { (void)e;(void)s;(void)p;(void)o;(void)c; return false; }
static inline void GED_Select(int e) { (void)e; }
static inline int GED_Selected(void) { return -1; }
static inline bool GED_Dirty(int e) { (void)e; return false; }
static inline void GED_ClearDirty(int e) { (void)e; }
static inline void GED_MarkDirty(int e) { (void)e; }
static inline int GED_DirtyCount(void) { return 0; }
static inline bool GED_CanUndo(void) { return false; }
static inline bool GED_CanRedo(void) { return false; }
static inline bool GED_Undo(void) { return false; }
static inline bool GED_Redo(void) { return false; }
static inline int GED_Ops(void) { return 0; }
static inline int GED_Undone(void) { return 0; }

#endif /* GED_DISABLED */

#ifdef __cplusplus
}
#endif
#endif /* GED_H */
