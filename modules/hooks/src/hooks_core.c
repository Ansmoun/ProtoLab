/* hooks — núcleo del módulo 20. Diseño: docs/ENGINE.md. */

#include "hooks.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GH_DEF_ANCHORS 128
#define GH_DEF_ATTACH 128
#define GH_DEF_RATE 12.0f

typedef struct {
    char name[GH_MAX_NAME + 1];
    int32_t parent; /* -1 = raíz (hospedador) */
    GHTransform local;
    GHTransform world;
    bool hostSet; /* el motor alimentó este hospedador este frame */
} GaAnchor;

typedef struct {
    char name[GH_MAX_NAME + 1];
    int32_t anchor;
    GHTransform local;
    GHSmooth smooth;
    float rate;
    GHScale scaleMode;
    GHTransform world;
    bool hasWorld;  /* primera Resolve: el smooth salta al objetivo */
    bool active;    /* lápida: los ids son estables, el slot se reutiliza */
} GaAttach;

static GaAnchor* g_anchors;
static uint32_t g_anchorCap, g_anchorCount;
static GaAttach* g_attach;
static uint32_t g_attachCap, g_attachCount;
static float g_rateDef;
static GHResult g_lastError;
static GHStats g_stats;

/* ---------------- matemáticas mínimas ---------------------------------- */

static GHVec3 v3(float x, float y, float z) {
    GHVec3 v = {x, y, z};
    return v;
}

static GHVec3 v3_add(GHVec3 a, GHVec3 b) {
    return v3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static GHVec3 v3_mul(GHVec3 a, GHVec3 b) {
    return v3(a.x * b.x, a.y * b.y, a.z * b.z);
}

GHQuat GH_QuatFromAxisAngle(GHVec3 axis, float rad) {
    float n = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (n < 1e-9f) return (GHQuat){0, 0, 0, 1};
    float s = sinf(rad * 0.5f) / n;
    return (GHQuat){axis.x * s, axis.y * s, axis.z * s, cosf(rad * 0.5f)};
}

GHQuat GH_QuatFromZRot(float rad) {
    return (GHQuat){0, 0, sinf(rad * 0.5f), cosf(rad * 0.5f)};
}

float GH_QuatToZRot(GHQuat q) {
    return atan2f(2.0f * (q.w * q.z + q.x * q.y),
                  1.0f - 2.0f * (q.y * q.y + q.z * q.z));
}

GHQuat GH_QuatMul(GHQuat a, GHQuat b) {
    return (GHQuat){
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

GHVec3 GH_QuatRotate(GHQuat q, GHVec3 v) {
    /* v + 2*cross(q.xyz, cross(q.xyz, v) + w*v) */
    GHVec3 u = v3(q.x, q.y, q.z);
    float uvx = u.y * v.z - u.z * v.y + q.w * v.x;
    float uvy = u.z * v.x - u.x * v.z + q.w * v.y;
    float uvz = u.x * v.y - u.y * v.x + q.w * v.z;
    float cx = u.y * uvz - u.z * uvy;
    float cy = u.z * uvx - u.x * uvz;
    float cz = u.x * uvy - u.y * uvx;
    return v3(v.x + 2.0f * cx, v.y + 2.0f * cy, v.z + 2.0f * cz);
}

/* ---------------- ciclo de vida ----------------------------------------- */

static void transform_identity(GHTransform* t) {
    t->pos = v3(0, 0, 0);
    t->rot = (GHQuat){0, 0, 0, 1};
    t->scale = v3(1, 1, 1);
}

GHResult GH_Init(const GHConfig* cfg) {
    GH_Shutdown();
    GHConfig def;
    if (!cfg) {
        def.maxAnchors = 0;
        def.maxAttachments = 0;
        def.smoothDefaultRate = 0;
        cfg = &def;
    }
    g_anchorCap = cfg->maxAnchors ? cfg->maxAnchors : GH_DEF_ANCHORS;
    g_attachCap = cfg->maxAttachments ? cfg->maxAttachments : GH_DEF_ATTACH;
    g_rateDef = cfg->smoothDefaultRate > 0 ? cfg->smoothDefaultRate
                                           : GH_DEF_RATE;
    g_anchors = (GaAnchor*)calloc(g_anchorCap, sizeof(GaAnchor));
    g_attach = (GaAttach*)calloc(g_attachCap, sizeof(GaAttach));
    if (!g_anchors || !g_attach) {
        free(g_anchors);
        free(g_attach);
        g_anchors = NULL;
        g_attach = NULL;
        g_lastError = GH_ERR_ARG;
        return GH_ERR_ARG;
    }
    g_anchorCount = 0;
    g_attachCount = 0;
    g_lastError = GH_OK;
    memset(&g_stats, 0, sizeof g_stats);
    return GH_OK;
}

void GH_Shutdown(void) {
    free(g_anchors);
    free(g_attach);
    g_anchors = NULL;
    g_attach = NULL;
    g_anchorCap = g_anchorCount = 0;
    g_attachCap = g_attachCount = 0;
    memset(&g_stats, 0, sizeof g_stats);
    g_lastError = GH_OK;
}

static bool name_ok(const char* n) {
    return n && n[0] != '\0' && strlen(n) <= GH_MAX_NAME;
}

/* ---------------- schema ------------------------------------------------ */

int GH_Define(const GHDef* def) {
    g_lastError = GH_OK;
    if (!def || !name_ok(def->name)) {
        g_lastError = GH_ERR_ARG;
        return -1;
    }
    if (g_anchorCount >= g_anchorCap) {
        g_lastError = GH_ERR_FULL;
        return -1;
    }
    if (GH_Id(def->name) >= 0) { /* duplicado: error honesto */
        g_lastError = GH_ERR_ARG;
        return -1;
    }
    if (def->parent >= (int32_t)g_anchorCount) {
        /* el padre se declara ANTES: el orden de declaración es el orden
         * de resolución (gratis, como las tablas de la era) */
        g_lastError = GH_ERR_ARG;
        return -1;
    }
    GaAnchor* a = &g_anchors[g_anchorCount];
    memset(a, 0, sizeof *a);
    strcpy(a->name, def->name);
    a->parent = def->parent;
    a->local.pos = def->pos;
    a->local.rot = def->rot;
    a->local.scale = def->scale;
    transform_identity(&a->world);
    return (int)g_anchorCount++;
}

int GH_DefineAll(const GHDef* defs, int n) {
    int first = -1;
    for (int i = 0; i < n; i++) {
        int id = GH_Define(&defs[i]);
        if (id < 0) return -1;
        if (first < 0) first = id;
    }
    return first;
}

int GH_Id(const char* name) {
    if (!name) return -1;
    for (uint32_t i = 0; i < g_anchorCount; i++)
        if (strcmp(g_anchors[i].name, name) == 0) return (int)i;
    return -1;
}

const char* GH_Name(int id) {
    if (id < 0 || (uint32_t)id >= g_anchorCount) return NULL;
    return g_anchors[id].name;
}

int GH_Parent(int id) {
    if (id < 0 || (uint32_t)id >= g_anchorCount) return -1;
    return g_anchors[id].parent;
}

int GH_Count(void) {
    return (int)g_anchorCount;
}

const GHTransform* GH_GetLocal(int id) {
    if (id < 0 || (uint32_t)id >= g_anchorCount) return NULL;
    return &g_anchors[id].local;
}

GHResult GH_SetLocal(int id, const GHTransform* t) {
    if (id < 0 || (uint32_t)id >= g_anchorCount || !t) return GH_ERR_ARG;
    g_anchors[id].local = *t;
    return GH_OK;
}

GHResult GH_SetHostTransform(int hostId, const GHTransform* world) {
    if (hostId < 0 || (uint32_t)hostId >= g_anchorCount || !world)
        return GH_ERR_ARG;
    if (g_anchors[hostId].parent != -1)
        return GH_ERR_ARG; /* solo raíces: los hijos se componen solos */
    g_anchors[hostId].world = *world;
    g_anchors[hostId].hostSet = true;
    return GH_OK;
}

/* ---------------- acoplamientos ----------------------------------------- */

int GH_Attach(const GHAttachDef* def) {
    g_lastError = GH_OK;
    if (!def || !name_ok(def->name)) {
        g_lastError = GH_ERR_ARG;
        return -1;
    }
    if (def->anchor < 0 || (uint32_t)def->anchor >= g_anchorCount) {
        g_lastError = GH_ERR_NOT_FOUND;
        return -1;
    }
    for (uint32_t i = 0; i < g_attachCount; i++) {
        if (g_attach[i].active &&
            strcmp(g_attach[i].name, def->name) == 0) {
            g_lastError = GH_ERR_ARG;
            return -1;
        }
    }
    if (g_attachCount >= g_attachCap) {
        g_lastError = GH_ERR_FULL;
        return -1;
    }
    if (def->smooth != GH_RIGID && def->smooth != GH_SMOOTH) {
        g_lastError = GH_ERR_TYPE;
        return -1;
    }
    /* reutiliza la primera lápida; si no hay, slot nuevo */
    uint32_t slot = g_attachCount;
    for (uint32_t i = 0; i < g_attachCount; i++) {
        if (!g_attach[i].active) {
            slot = i;
            break;
        }
    }
    GaAttach* at = &g_attach[slot];
    memset(at, 0, sizeof *at);
    strcpy(at->name, def->name);
    at->anchor = def->anchor;
    at->local.pos = def->pos;
    at->local.rot = def->rot;
    at->local.scale = def->scale;
    at->smooth = def->smooth;
    at->rate = def->rate > 0 ? def->rate : g_rateDef;
    at->scaleMode = def->scaleMode;
    at->hasWorld = false;
    at->active = true;
    if (slot == g_attachCount) g_attachCount++;
    return (int)slot;
}

GHResult GH_Detach(int attachId) {
    if (attachId < 0 || (uint32_t)attachId >= g_attachCount ||
        !g_attach[attachId].active)
        return GH_ERR_NOT_FOUND;
    /* lápida: ids estables (el swap de la era cambiaba ids por debajo) */
    g_attach[attachId].active = false;
    return GH_OK;
}

int GH_AttachmentsOf(int anchorId, int* outIds, int cap) {
    if (anchorId < 0 || (uint32_t)anchorId >= g_anchorCount) return -1;
    int n = 0;
    for (uint32_t i = 0; i < g_attachCount && n < cap; i++)
        if (g_attach[i].active && g_attach[i].anchor == anchorId)
            outIds[n++] = (int)i;
    return n;
}

/* ---------------- resolución en una pasada ------------------------------- */

static void compose(const GHTransform* parent, const GHTransform* local,
                    GHScale scaleMode, GHTransform* out) {
    GHVec3 scaled_position = v3_mul(local->pos, parent->scale);
    out->pos = v3_add(parent->pos, GH_QuatRotate(parent->rot, scaled_position));
    out->rot = GH_QuatMul(parent->rot, local->rot);
    if (scaleMode == GH_SCALE_COMPENSATE)
        out->scale = local->scale; /* el hijo ignora la escala del padre */
    else
        out->scale = v3_mul(parent->scale, local->scale);
}

static float damp(float cur, float target, float rate, float dt) {
    if (dt <= 0) return cur;
    return cur + (target - cur) * (1.0f - expf(-rate * dt));
}

static GHVec3 v3_damp(GHVec3 cur, GHVec3 target, float rate, float dt) {
    return v3(damp(cur.x, target.x, rate, dt), damp(cur.y, target.y, rate, dt),
              damp(cur.z, target.z, rate, dt));
}

static GHQuat quat_nlerp(GHQuat cur, GHQuat target, float t) {
    float dot = cur.x * target.x + cur.y * target.y + cur.z * target.z +
                cur.w * target.w;
    if (dot < 0) { /* camino corto: el truco barato de la era */
        target.x = -target.x;
        target.y = -target.y;
        target.z = -target.z;
        target.w = -target.w;
    }
    GHQuat r = {cur.x + (target.x - cur.x) * t,
                cur.y + (target.y - cur.y) * t,
                cur.z + (target.z - cur.z) * t,
                cur.w + (target.w - cur.w) * t};
    float n = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (n > 1e-9f) {
        r.x /= n;
        r.y /= n;
        r.z /= n;
        r.w /= n;
    }
    return r;
}

void GH_Resolve(float deltaSeconds) {
    /* el coste real lo mide el oráculo por fuera: aquí no hay reloj */

    /* pasada 1: anclas en orden de declaración (padres primero) */
    for (uint32_t i = 0; i < g_anchorCount; i++) {
        GaAnchor* a = &g_anchors[i];
        if (a->parent == -1) {
            if (!a->hostSet) transform_identity(&a->world);
        } else {
            compose(&g_anchors[a->parent].world, &a->local, GH_SCALE_INHERIT,
                    &a->world);
        }
        a->hostSet = false; /* el contrato: alimentar CADA frame */
    }

    /* pasada 2: acoplamientos activos */
    for (uint32_t i = 0; i < g_attachCount; i++) {
        GaAttach* at = &g_attach[i];
        if (!at->active) continue;
        GHTransform target;
        compose(&g_anchors[at->anchor].world, &at->local, at->scaleMode,
                &target);
        if (at->smooth == GH_SMOOTH && at->hasWorld) {
            /* damp con dt=0 no mueve nada: idempotencia del reloj */
            float k = 1.0f - expf(-at->rate * deltaSeconds);
            at->world.pos = v3_damp(at->world.pos, target.pos, at->rate,
                                    deltaSeconds);
            at->world.rot = quat_nlerp(at->world.rot, target.rot, k);
            at->world.scale = v3_damp(at->world.scale, target.scale,
                                      at->rate, deltaSeconds);
        } else {
            at->world = target; /* rígido o primera vez: salto exacto */
            at->hasWorld = true;
        }
    }

    g_stats.resolves++;
}
/* ---------------- consultas O(1) ---------------------------------------- */

const GHTransform* GH_GetWorld(int anchorId) {
    if (anchorId < 0 || (uint32_t)anchorId >= g_anchorCount) return NULL;
    return &g_anchors[anchorId].world;
}

const GHTransform* GH_GetAttachWorld(int attachId) {
    if (attachId < 0 || (uint32_t)attachId >= g_attachCount) return NULL;
    return &g_attach[attachId].world;
}

void GH_Get2D(int anchorId, float* outX, float* outY, float* outRot,
              float* outScaleXY) {
    const GHTransform* w = GH_GetWorld(anchorId);
    if (!w) return;
    if (outX) *outX = w->pos.x;
    if (outY) *outY = w->pos.y;
    if (outRot) *outRot = GH_QuatToZRot(w->rot);
    if (outScaleXY) *outScaleXY = (w->scale.x + w->scale.y) * 0.5f;
}

GHResult GH_GetError(void) {
    return g_lastError;
}

const GHStats* GH_GetStats(void) {
    g_stats.anchors = g_anchorCount;
    uint32_t active_count = 0;
    for (uint32_t i = 0; i < g_attachCount; i++)
        if (g_attach[i].active) active_count++;
    g_stats.attachments = active_count;
    return &g_stats;
}
