/* ged_core — núcleo C99 del inspector de geditor. Ver ged.h y docs/INSPECTOR.md. */
#include "ged.h"

#include <string.h>

#ifndef GED_DISABLED

typedef struct {
    int ent;      /* -1 si ranura libre */
    char name[GED_MAX_NAME];
    int parent;   /* -1 = raíz */
    int comp_count;                      /* componentes presentes */
    int comps[GED_MAX_COMPS_PER_ENT];    /* schema ids, orden de alta */
    bool dirty;
} GED_Entity;

typedef struct {
    unsigned char kind; /* 0 = prop, 1 = parent */
    int ent, schema, prop;  /* objetivo (kind 0) */
    GED_Value old_v, new_v;
    int parent_old, parent_new; /* kind 1 */
} GED_Op;

typedef struct {
    int ent;
    GED_Value v[GED_MAX_PROPS];
} GED_CompVals;

static struct {
    GED_Entity e[GED_MAX_ENTITIES];
    int entity_count;

    GED_Schema schemas[GED_MAX_SCHEMAS];
    int schema_count;

    /* valores por (entidad, componente) en paralelo a comps[] */
    GED_CompVals vals[GED_MAX_ENTITIES][GED_MAX_COMPS_PER_ENT];

    GED_Op undo[GED_MAX_OPS];
    int undo_n;
    GED_Op redo[GED_MAX_OPS];
    int redo_n;

    int selected;
} S;

static const GED_Value V0;

static int find_prop(const GED_Schema* sc, const char* prop)
{
    if (!sc || !prop) return -1;
    for (int i = 0; i < sc->prop_count; i++)
        if (strncmp(sc->props[i].name, prop, GED_MAX_NAME) == 0) return i;
    return -1;
}

static int find_comp(int ent, int schema_id)
{
    for (int i = 0; i < S.e[ent].comp_count; i++)
        if (S.e[ent].comps[i] == schema_id) return i;
    return -1;
}

static bool value_ok(const GED_Prop* p, const GED_Value* v)
{
    switch (p->type) {
    case GED_T_INT: case GED_T_FLOAT: case GED_T_BOOL: return true;
    case GED_T_ENUM: return v->i >= 0 && v->i < p->enum_count;
    case GED_T_STR: return true;
    }
    return false;
}

static void push_op(int ent, int schema, int prop, GED_Value old_v, GED_Value new_v)
{
    /* merge determinista: misma propiedad que el TOPE → UNA op (arrastre) */
    if (S.undo_n > 0) {
        GED_Op* top = &S.undo[S.undo_n - 1];
        if (top->kind == 0 && top->ent == ent && top->schema == schema &&
            top->prop == prop) {
            top->new_v = new_v;
            return;
        }
    }
    if (S.undo_n == GED_MAX_OPS) { /* presupuesto: cae la más vieja */
        memmove(&S.undo[0], &S.undo[1], sizeof(GED_Op) * (GED_MAX_OPS - 1));
        S.undo_n--;
    }
    GED_Op* op = &S.undo[S.undo_n++];
    memset(op, 0, sizeof *op);
    op->kind = 0;
    op->ent = ent; op->schema = schema; op->prop = prop;
    op->old_v = old_v; op->new_v = new_v;
}

/* op de jerarquía: SIN merge (cada reparent es una operación) */
static void push_parent_op(int ent, int parent_old, int parent_new)
{
    if (S.undo_n == GED_MAX_OPS) {
        memmove(&S.undo[0], &S.undo[1], sizeof(GED_Op) * (GED_MAX_OPS - 1));
        S.undo_n--;
    }
    GED_Op* op = &S.undo[S.undo_n++];
    memset(op, 0, sizeof *op);
    op->kind = 1;
    op->ent = ent;
    op->parent_old = parent_old;
    op->parent_new = parent_new;
}

static void store(int ent, int ci, int pi, const GED_Value* v)
{
    S.vals[ent][ci].v[pi] = *v;
    S.e[ent].dirty = true;
}

/* valida y escribe; push_op SOLO si el valor cambia (Godot: sin op no-op) */
static bool edit(int ent, int schema_id, const char* prop,
                 unsigned char want_type, const GED_Value* v)
{
    if (ent < 0 || ent >= GED_MAX_ENTITIES || S.e[ent].ent < 0) return false;
    if (schema_id < 0 || schema_id >= S.schema_count) return false;
    int ci = find_comp(ent, schema_id);
    if (ci < 0) return false;
    const GED_Schema* sc = &S.schemas[schema_id];
    int pi = find_prop(sc, prop);
    if (pi < 0) return false;
    const GED_Prop* p = &sc->props[pi];
    if (p->type != want_type || !value_ok(p, v)) return false;

    GED_Value cur = S.vals[ent][ci].v[pi];
    bool changed = (p->type == GED_T_FLOAT)
                       ? cur.f != v->f
                       : (p->type == GED_T_STR)
                             ? strncmp(cur.s, v->s, GED_MAX_NAME) != 0
                             : cur.i != v->i;
    if (!changed) return true; /* válido, pero sin op ni dirty */

    push_op(ent, schema_id, pi, cur, *v);
    S.redo_n = 0; /* editar tras undo invalida el redo (semántica estándar) */
    store(ent, ci, pi, v);
    return true;
}

/* --- ciclo de vida -------------------------------------------------------- */

void GED_Init(void)
{
    memset(&S, 0, sizeof S);
    for (int i = 0; i < GED_MAX_ENTITIES; i++) S.e[i].ent = -1;
    S.selected = -1;
}

/* --- schema ---------------------------------------------------------------- */

int GED_RegisterSchema(const GED_Schema* s)
{
    if (!s || s->prop_count <= 0 || s->prop_count > GED_MAX_PROPS) return -1;
    if (S.schema_count == GED_MAX_SCHEMAS) return -1;
    for (int i = 0; i < s->prop_count; i++) {
        const GED_Prop* p = &s->props[i];
        if (p->type >= GED_T_STR + 1) return -1;
        if (p->type == GED_T_ENUM && (p->enum_count <= 0 || p->enum_count > 8))
            return -1;
        if (!p->name[0]) return -1;
    }
    S.schemas[S.schema_count] = *s;
    return S.schema_count++;
}

int GED_SchemaCount(void) { return S.schema_count; }

const GED_Schema* GED_SchemaOf(int schema_id)
{
    if (schema_id < 0 || schema_id >= S.schema_count) return 0;
    return &S.schemas[schema_id];
}

/* --- entidades -------------------------------------------------------------- */

int GED_AddEntity(const char* name)
{
    for (int i = 0; i < GED_MAX_ENTITIES; i++) {
        if (S.e[i].ent == -1) {
            S.e[i].ent = i;
            S.e[i].parent = -1;
            S.e[i].comp_count = 0;
            S.e[i].dirty = false;
            if (name) {
                strncpy(S.e[i].name, name, GED_MAX_NAME - 1);
                S.e[i].name[GED_MAX_NAME - 1] = 0;
            }
            S.entity_count++;
            return i;
        }
    }
    return -1;
}

bool GED_RemoveEntity(int ent)
{
    if (ent < 0 || ent >= GED_MAX_ENTITIES || S.e[ent].ent < 0) return false;
    /* los hijos del eliminado suben a su padre (sin huérfanos colgantes) */
    int abuelo = S.e[ent].parent;
    for (int i = 0; i < GED_MAX_ENTITIES; i++)
        if (S.e[i].ent >= 0 && S.e[i].parent == ent) S.e[i].parent = abuelo;
    S.e[ent].parent = -1;
    S.e[ent].ent = -1;
    S.e[ent].comp_count = 0;
    S.e[ent].dirty = false;
    S.e[ent].name[0] = 0;
    S.entity_count--;
    if (S.selected == ent) S.selected = -1;
    return true;
}

bool GED_RenameEntity(int ent, const char* name)
{
    if (ent < 0 || ent >= GED_MAX_ENTITIES || S.e[ent].ent < 0 || !name || !name[0])
        return false;
    strncpy(S.e[ent].name, name, GED_MAX_NAME - 1);
    S.e[ent].name[GED_MAX_NAME - 1] = 0;
    return true;
}

int GED_EntityCount(void) { return S.entity_count; }
const char* GED_EntityName(int ent)
{
    return (ent >= 0 && ent < GED_MAX_ENTITIES && S.e[ent].ent >= 0) ? S.e[ent].name : 0;
}
bool GED_EntityAlive(int ent)
{
    return ent >= 0 && ent < GED_MAX_ENTITIES && S.e[ent].ent >= 0;
}

/* --- componentes ------------------------------------------------------------- */

int GED_AddComp(int ent, int schema_id)
{
    if (!GED_EntityAlive(ent)) return -1;
    if (schema_id < 0 || schema_id >= S.schema_count) return -1;
    if (find_comp(ent, schema_id) >= 0) return 0; /* ya presente: no dup */
    if (S.e[ent].comp_count == GED_MAX_COMPS_PER_ENT) return -1;
    int ci = S.e[ent].comp_count++;
    S.e[ent].comps[ci] = schema_id;
    S.vals[ent][ci].v[0] = V0; /* restos limpios; defaults = 0 */
    for (int pi = 1; pi < GED_MAX_PROPS; pi++) S.vals[ent][ci].v[pi] = V0;
    S.e[ent].dirty = true;
    return 1;
}

bool GED_HasComp(int ent, int schema_id)
{
    return GED_EntityAlive(ent) && find_comp(ent, schema_id) >= 0;
}

int GED_CompAt(int ent, int index)
{
    if (!GED_EntityAlive(ent) || index < 0 || index >= S.e[ent].comp_count)
        return -1;
    return S.e[ent].comps[index];
}

/* --- jerarquía ------------------------------------------------------------- */

bool GED_SetParent(int ent, int parent)
{
    if (!GED_EntityAlive(ent)) return false;
    if (parent == -1) {
        if (S.e[ent].parent == -1) return true; /* ya raíz: válido, sin op */
        push_parent_op(ent, S.e[ent].parent, -1);
        S.redo_n = 0;
        S.e[ent].parent = -1;
        S.e[ent].dirty = true;
        return true;
    }
    if (!GED_EntityAlive(parent)) return false;
    /* ciclo: subir desde el padre propuesto; si llego a ent, rechazo */
    int sube = parent, pasos = 0;
    while (sube >= 0 && pasos++ < GED_MAX_ENTITIES) {
        if (sube == ent) return false;
        sube = S.e[sube].parent;
    }
    if (S.e[ent].parent == parent) return true; /* sin cambio: sin op */
    push_parent_op(ent, S.e[ent].parent, parent);
    S.redo_n = 0;
    S.e[ent].parent = parent;
    S.e[ent].dirty = true;
    return true;
}

int GED_Parent(int ent)
{
    return GED_EntityAlive(ent) ? S.e[ent].parent : -1;
}

int GED_ChildCount(int parent)
{
    if (!GED_EntityAlive(parent)) return 0;
    int n = 0;
    for (int i = 0; i < GED_MAX_ENTITIES; i++)
        if (S.e[i].ent >= 0 && S.e[i].parent == parent) n++;
    return n;
}

int GED_ChildAt(int parent, int index)
{
    if (!GED_EntityAlive(parent) || index < 0) return -1;
    int n = 0;
    for (int i = 0; i < GED_MAX_ENTITIES; i++) {
        if (S.e[i].ent >= 0 && S.e[i].parent == parent) {
            if (n == index) return i;
            n++;
        }
    }
    return -1;
}

int GED_Depth(int ent)
{
    if (!GED_EntityAlive(ent)) return -1;
    int d = 0, sube = S.e[ent].parent, pasos = 0;
    while (sube >= 0 && pasos++ < GED_MAX_ENTITIES) {
        d++;
        sube = S.e[sube].parent;
    }
    return d;
}

/* preorden DFS del subárbol: raíz en 0, hijos por id ascendente.
 * Iterativo con pila fija (cero recursión, cero malloc). */
int GED_TreeAt(int root, int index)
{
    if (!GED_EntityAlive(root) || index < 0) return -1;
    typedef struct { int id, next_child; } Frame;
    Frame pila[GED_MAX_ENTITIES];
    int tope = 0, visitados = 0;
    pila[tope].id = root;
    pila[tope].next_child = 0;
    tope++;
    while (tope > 0) {
        Frame* f = &pila[tope - 1];
        if (f->next_child == 0) {
            if (visitados == index) return f->id;
            visitados++;
        }
        int hijo = GED_ChildAt(f->id, f->next_child);
        if (hijo >= 0) {
            f->next_child++;
            if (tope < GED_MAX_ENTITIES) {
                pila[tope].id = hijo;
                pila[tope].next_child = 0;
                tope++;
            }
        } else {
            tope--;
        }
    }
    return -1;
}

/* --- edición ------------------------------------------------------------------ */

bool GED_SetInt(int ent, int s, const char* p, int v)
{
    GED_Value val; val.i = v;
    return edit(ent, s, p, GED_T_INT, &val);
}

bool GED_SetFloat(int ent, int s, const char* p, float v)
{
    GED_Value val; val.f = v;
    return edit(ent, s, p, GED_T_FLOAT, &val);
}

bool GED_SetBool(int ent, int s, const char* p, bool v)
{
    GED_Value val; val.i = v ? 1 : 0;
    return edit(ent, s, p, GED_T_BOOL, &val);
}

bool GED_SetEnum(int ent, int s, const char* p, int index)
{
    GED_Value val; val.i = index;
    return edit(ent, s, p, GED_T_ENUM, &val);
}

bool GED_SetStr(int ent, int s, const char* p, const char* v)
{
    if (!v) return false;
    GED_Value val;
    strncpy(val.s, v, GED_MAX_NAME - 1);
    val.s[GED_MAX_NAME - 1] = 0;
    return edit(ent, s, p, GED_T_STR, &val);
}

static bool read_val(int ent, int schema_id, const char* prop,
                     unsigned char want_type, GED_Value* out)
{
    if (ent < 0 || ent >= GED_MAX_ENTITIES || S.e[ent].ent < 0 || !out) return false;
    int ci = find_comp(ent, schema_id);
    if (ci < 0) return false;
    int pi = find_prop(&S.schemas[schema_id], prop);
    if (pi < 0 || S.schemas[schema_id].props[pi].type != want_type) return false;
    *out = S.vals[ent][ci].v[pi];
    return true;
}

bool GED_GetInt(int e, int s, const char* p, int* o)
{
    GED_Value v; if (!read_val(e, s, p, GED_T_INT, &v)) return false; *o = v.i; return true;
}
bool GED_GetFloat(int e, int s, const char* p, float* o)
{
    GED_Value v; if (!read_val(e, s, p, GED_T_FLOAT, &v)) return false; *o = v.f; return true;
}
bool GED_GetBool(int e, int s, const char* p, bool* o)
{
    GED_Value v; if (!read_val(e, s, p, GED_T_BOOL, &v)) return false; *o = v.i != 0; return true;
}
bool GED_GetEnum(int e, int s, const char* p, int* o)
{
    GED_Value v; if (!read_val(e, s, p, GED_T_ENUM, &v)) return false; *o = v.i; return true;
}
bool GED_GetStr(int e, int s, const char* p, char* out, int cap)
{
    GED_Value v;
    if (!read_val(e, s, p, GED_T_STR, &v) || !out || cap <= 0) return false;
    strncpy(out, v.s, (size_t)cap - 1);
    out[cap - 1] = 0;
    return true;
}

/* --- selección ------------------------------------------------------------------ */

void GED_Select(int ent)
{
    if (ent >= -1 && ent < GED_MAX_ENTITIES && (ent == -1 || S.e[ent].ent >= 0))
        S.selected = ent;
}
int GED_Selected(void) { return S.selected; }

/* --- dirty ------------------------------------------------------------------------ */

bool GED_Dirty(int ent)
{
    return ent >= 0 && ent < GED_MAX_ENTITIES && S.e[ent].ent >= 0 && S.e[ent].dirty;
}
void GED_ClearDirty(int ent)
{
    if (ent >= 0 && ent < GED_MAX_ENTITIES) S.e[ent].dirty = false;
}
int GED_DirtyCount(void)
{
    int n = 0;
    for (int i = 0; i < GED_MAX_ENTITIES; i++)
        if (S.e[i].ent >= 0 && S.e[i].dirty) n++;
    return n;
}

/* --- undo/redo ---------------------------------------------------------------------- */

bool GED_CanUndo(void) { return S.undo_n > 0; }
bool GED_CanRedo(void) { return S.redo_n > 0; }
int GED_Ops(void) { return S.undo_n; }
int GED_Undone(void) { return S.redo_n; }

static void apply_op(const GED_Op* op, bool undo)
{
    if (op->kind == 1) {
        int p = undo ? op->parent_old : op->parent_new;
        if (op->ent >= 0 && op->ent < GED_MAX_ENTITIES && S.e[op->ent].ent >= 0)
            S.e[op->ent].parent = (p >= 0 && p < GED_MAX_ENTITIES && S.e[p].ent >= 0) ? p : -1;
        return;
    }
    int ci = find_comp(op->ent, op->schema);
    if (ci < 0) return;
    store(op->ent, ci, op->prop, undo ? &op->old_v : &op->new_v);
}

bool GED_Undo(void)
{
    if (S.undo_n == 0) return false;
    GED_Op op = S.undo[--S.undo_n];
    apply_op(&op, true);
    if (S.redo_n == GED_MAX_OPS) {
        memmove(&S.redo[0], &S.redo[1], sizeof(GED_Op) * (GED_MAX_OPS - 1));
        S.redo_n--;
    }
    S.redo[S.redo_n++] = op;
    return true;
}

bool GED_Redo(void)
{
    if (S.redo_n == 0) return false;
    GED_Op op = S.redo[--S.redo_n];
    apply_op(&op, false);
    if (S.undo_n == GED_MAX_OPS) {
        memmove(&S.undo[0], &S.undo[1], sizeof(GED_Op) * (GED_MAX_OPS - 1));
        S.undo_n--;
    }
    S.undo[S.undo_n++] = op;
    return true;
}

#endif /* GED_DISABLED */
