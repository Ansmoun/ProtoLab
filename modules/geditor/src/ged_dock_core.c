/* ged_dock_core — núcleo del dock de assets. Ver ged_dock.h. */
#include "ged_dock.h"
#include "ged.h"

#include <string.h>

#ifndef GED_DOCK_DISABLED

static GED_DockItem D[GED_DOCK_MAX];

void GED_DockReset(void)
{
    memset(D, 0, sizeof D);
}

/* valida el objetivo contra el documento ACTIVO y devuelve el índice
 * de la propiedad STR, o -1 */
static int prop_str_index(int ent, int schema_id, const char* prop)
{
    char tmp[GED_MAX_NAME];
    if (!GED_GetStr(ent, schema_id, prop, tmp, (int)sizeof tmp)) return -1;
    const GED_Schema* sc = GED_SchemaOf(schema_id);
    if (!sc) return -1;
    for (int i = 0; i < sc->prop_count; i++)
        if (strncmp(sc->props[i].name, prop, GED_MAX_NAME) == 0) return i;
    return -1;
}

int GED_DockBind(int ent, int schema_id, const char* prop, const char* asset_name)
{
    if (!prop || !asset_name) return -1;
    int pi = prop_str_index(ent, schema_id, prop);
    if (pi < 0) return -1;
    int asset = GA_Find(asset_name);
    if (asset < 0) return -1;

    /* re-bind del mismo objetivo: actualiza en su sitio */
    for (int i = 0; i < GED_DOCK_MAX; i++) {
        if (D[i].used && D[i].ent == ent && D[i].schema == schema_id && D[i].prop == pi) {
            D[i].asset = asset;
            D[i].version = GA_Version(asset);
            return i;
        }
    }
    for (int i = 0; i < GED_DOCK_MAX; i++) {
        if (!D[i].used) {
            memset(&D[i], 0, sizeof D[i]);
            D[i].used = true;
            D[i].ent = ent;
            D[i].schema = schema_id;
            D[i].prop = pi;
            D[i].asset = asset;
            D[i].version = GA_Version(asset);
            return i;
        }
    }
    return -1;
}

bool GED_DockUnbind(int binding)
{
    if (binding < 0 || binding >= GED_DOCK_MAX || !D[binding].used) return false;
    D[binding].used = false;
    return true;
}

int GED_DockCount(void)
{
    int n = 0;
    for (int i = 0; i < GED_DOCK_MAX; i++)
        if (D[i].used) n++;
    return n;
}

bool GED_DockAt(int binding, GED_DockItem* out)
{
    if (binding < 0 || binding >= GED_DOCK_MAX || !D[binding].used || !out) return false;
    *out = D[binding];
    return true;
}

int GED_DockSync(void)
{
    int changes = 0;
    for (int i = 0; i < GED_DOCK_MAX; i++) {
        if (!D[i].used) continue;
        if (!GED_EntityAlive(D[i].ent)) continue;      /* entidad muerta: ignorar */
        if (!GA_Name(D[i].asset)) continue;            /* asset fuera: ignorar */
        uint32_t v = GA_Version(D[i].asset);
        if (v != D[i].version) {
            D[i].version = v;
            GED_MarkDirty(D[i].ent);
            changes++;
        }
    }
    return changes;
}

#endif /* GED_DOCK_DISABLED */
