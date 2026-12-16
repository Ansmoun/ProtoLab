/* ged_dock — geditor (P-06) S5 §orden 5: DOCK DE ASSETS.
 * Capa fina que enlaza las propiedades STR del inspector con gassets (P-02):
 * un binding (entidad, schema, prop) → asset de gassets; GED_DockSync detecta
 * versiones nuevas (recarga del HOST) y marca la entidad dirty.
 *
 * Dependencia DIRIGIDA: geditor → gassets (el dock llama a GA_*; gassets
 * no sabe que geditor existe). Sin malloc, sin relojes, determinista.
 * Compile-out: -DGED_DOCK_DISABLED.
 */
#ifndef GED_DOCK_H
#define GED_DOCK_H

#define GED_DOCK_VERSION "ged-dock v0.1.0 (S5-orden5-dock-assets)"

#include <stdbool.h>
#include <stdint.h>
#include "gassets.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GED_DOCK_DISABLED

#ifndef GED_DOCK_MAX
#define GED_DOCK_MAX 64
#endif

typedef struct {
    int ent;           /* entidad del objetivo */
    int schema;        /* schema del componente */
    int prop;          /* índice de la propiedad (STR) */
    int asset;         /* id en gassets */
    uint32_t version;  /* última versión vista */
    bool used;
} GED_DockItem;

/* Limpia TODOS los bindings (no toca el documento). */
void GED_DockReset(void);

/* Enlaza (ent, schema, prop) con el asset de nombre asset_name.
 * Valida: entidad viva, componente presente, propiedad STR existente
 * y asset registrado en gassets. Re-bind del mismo objetivo ACTUALIZA
 * el binding (mismo id, sin duplicado). Devuelve el id o -1. */
int  GED_DockBind(int ent, int schema_id, const char* prop, const char* asset_name);

bool GED_DockUnbind(int binding);       /* ranura libre para reuso */
int  GED_DockCount(void);               /* bindings vivos */
bool GED_DockAt(int binding, GED_DockItem* out);

/* Recorre los bindings en orden de id: si GA_Version cambió desde la
 * última vista, actualiza la versión, marca la entidad dirty
 * (GED_MarkDirty) y cuenta. Devuelve el nº de cambios detectados.
 * Bindings de entidades muertas o assets borrados se IGNORAN (sin crash). */
int  GED_DockSync(void);

#else /* GED_DOCK_DISABLED: el dock NO EXISTE */

typedef int GED_DockItemGhost;
static inline void GED_DockReset(void) {}
static inline int GED_DockBind(int e, int s, const char* p, const char* a) { (void)e;(void)s;(void)p;(void)a; return -1; }
static inline bool GED_DockUnbind(int b) { (void)b; return false; }
static inline int GED_DockCount(void) { return 0; }
static inline bool GED_DockAt(int b, void* o) { (void)b;(void)o; return false; }
static inline int GED_DockSync(void) { return 0; }

#endif /* GED_DOCK_DISABLED */

#ifdef __cplusplus
}
#endif
#endif /* GED_DOCK_H */
