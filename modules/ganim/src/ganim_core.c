/* ganim — núcleo del módulo 2. Diseño: docs/ENGINE.md. */

#include "ganim.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GAN_DEF_BONES 64
#define GAN_DEF_CLIPS 16
#define GAN_DEF_SAMPLERS 4
#define GAN_DEF_ARENA (256u * 1024u)
#define GAN_DEF_LAYERS 4
#define GAN_DEF_IK 4
#define GAN_DEF_EVENTS 32

typedef struct {
    char name[GAN_MAX_NAME + 1];
    int32_t parent;
    GANHumanoid humanoid;
    GANTransform rest;  /* reposo (local) */
    GANTransform local; /* pose mezclada del último Tick */
    GANTransform base;  /* F0: pose ANTES de capas/IK (para lerp/localBase) */
    GANTransform world;
    bool worldValid;
    bool finger; /* dedo: saltado con calidad GAN_Q_NO_FINGERS */
    bool sampled; /* F0: actualizado este Tick (capas/IK solo tocan estos) */
} GanBone;

typedef struct {
    int32_t bone;
    GANChannel ch;
    uint32_t tOffset; /* en la arena: tiempos (float) */
    uint32_t vOffset; /* en la arena: valores (quat 16B o vec3 12B) */
    int32_t count;
} GanTrack;

typedef struct {
    float t;
    uint32_t id;
} GanEventDecl;

typedef struct {
    char name[GAN_MAX_NAME + 1];
    float dur;
    GanTrack* tracks;
    int trackCount, trackCap;
    bool confirmed; /* ClipEnd hecho: ya reproducible */
    GanEventDecl* events; /* F0: declarados, orden (t ASC, id ASC) */
    int evCount, evCap;
} GanClip;

typedef struct {
    int32_t clip;
    float t;
    bool loop;
    float speed;
    float weight;
    uint64_t mask;
    bool active;
} GanLayer;

typedef struct {
    int32_t upper, lower;
    float target[3];
    float pole[3];
    float weight;
    bool active;
} GanIK;

typedef struct {
    int32_t clip;
    float t;
    bool loop;
    float speed;
    float weight;   /* peso de mezcla actual */
    float fadeDir;  /* +1 entrando, -1 saliendo, 0 estable */
    float fadeT, fadeDur;
    bool active;
    bool ended; /* no-loop llegó al final: muere tras muestrear su pose */
} GanSampler;

static GanBone* g_bones;
static uint32_t g_boneCap, g_boneCount;
static GanClip* g_clips;
static uint32_t g_clipCap, g_clipCount;
static GanSampler* g_samp;
static uint32_t g_sampCap, g_sampCount;
static GanLayer* g_layers;
static uint32_t g_layerCap, g_layerCount;
static GanIK* g_iks;
static uint32_t g_ikCap, g_ikCount;
static GANEvent* g_evQueue;
static uint32_t g_evQueueCap;
static int g_evQueueCount;
static uint64_t g_eventsEmitted;
static uint8_t* g_arena;
static uint32_t g_arenaCap, g_arenaUsed;
static GANQuality g_quality;
static GANTransform g_identity;
static GANResult g_lastError;
static GANStats g_stats;

/* ---------------- matemáticas ------------------------------------------- */

static GANVec3 v3(float x, float y, float z) {
    GANVec3 v = {x, y, z};
    return v;
}

static GANVec3 v3_lerp(GANVec3 a, GANVec3 b, float t) {
    return v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
              a.z + (b.z - a.z) * t);
}

GANQuat GAN_QuatMul(GANQuat a, GANQuat b) {
    return (GANQuat){
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

GANQuat GAN_QuatNlerp(GANQuat a, GANQuat b, float t) {
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (dot < 0) { /* camino corto */
        b.x = -b.x;
        b.y = -b.y;
        b.z = -b.z;
        b.w = -b.w;
    }
    GANQuat r = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                 a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
    float n = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (n > 1e-9f) {
        r.x /= n;
        r.y /= n;
        r.z /= n;
        r.w /= n;
    }
    return r;
}

GANVec3 GAN_QuatRotate(GANQuat q, GANVec3 v) {
    GANVec3 u = v3(q.x, q.y, q.z);
    float uvx = u.y * v.z - u.z * v.y + q.w * v.x;
    float uvy = u.z * v.x - u.x * v.z + q.w * v.y;
    float uvz = u.x * v.y - u.y * v.x + q.w * v.z;
    float cx = u.y * uvz - u.z * uvy;
    float cy = u.z * uvx - u.x * uvz;
    float cz = u.x * uvy - u.y * uvx;
    return v3(v.x + 2.0f * cx, v.y + 2.0f * cy, v.z + 2.0f * cz);
}

static void tr_identity(GANTransform* t) {
    t->pos = v3(0, 0, 0);
    t->rot = (GANQuat){0, 0, 0, 1};
    t->scale = v3(1, 1, 1);
}

/* ---------------- ciclo de vida ------------------------------------------ */

GANResult GAN_Init(const GANConfig* cfg) {
    GAN_Shutdown();
    GANConfig def;
    if (!cfg) {
        memset(&def, 0, sizeof def);
        cfg = &def;
    }
    g_boneCap = cfg->maxBones ? cfg->maxBones : GAN_DEF_BONES;
    g_clipCap = cfg->maxClips ? cfg->maxClips : GAN_DEF_CLIPS;
    g_sampCap = cfg->maxSamplers ? cfg->maxSamplers : GAN_DEF_SAMPLERS;
    g_arenaCap = cfg->clipArenaKB ? cfg->clipArenaKB * 1024u
                                  : GAN_DEF_ARENA;
    g_layerCap = cfg->maxLayers ? cfg->maxLayers : GAN_DEF_LAYERS;
    g_ikCap = cfg->maxIK ? cfg->maxIK : GAN_DEF_IK;
    g_evQueueCap = cfg->maxEvents ? cfg->maxEvents : GAN_DEF_EVENTS;
    g_bones = (GanBone*)calloc(g_boneCap, sizeof(GanBone));
    g_clips = (GanClip*)calloc(g_clipCap, sizeof(GanClip));
    g_samp = (GanSampler*)calloc(g_sampCap, sizeof(GanSampler));
    g_layers = (GanLayer*)calloc(g_layerCap, sizeof(GanLayer));
    g_iks = (GanIK*)calloc(g_ikCap, sizeof(GanIK));
    g_evQueue = (GANEvent*)calloc(g_evQueueCap, sizeof(GANEvent));
    g_arena = (uint8_t*)malloc(g_arenaCap);
    if (!g_bones || !g_clips || !g_samp || !g_arena || !g_layers || !g_iks ||
        !g_evQueue) {
        GAN_Shutdown();
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    for (uint32_t i = 0; i < g_clipCap; i++) {
        g_clips[i].trackCap = 16;
        g_clips[i].tracks =
            (GanTrack*)malloc(g_clips[i].trackCap * sizeof(GanTrack));
        g_clips[i].evCap = (int)g_evQueueCap;
        g_clips[i].events =
            (GanEventDecl*)malloc(g_clips[i].evCap * sizeof(GanEventDecl));
        if (!g_clips[i].tracks || !g_clips[i].events) {
            GAN_Shutdown();
            g_lastError = GAN_ERR_ARG;
            return GAN_ERR_ARG;
        }
    }
    g_boneCount = g_clipCount = g_sampCount = g_arenaUsed = 0;
    g_layerCount = g_ikCount = 0;
    g_evQueueCount = 0;
    g_eventsEmitted = 0;
    g_quality = GAN_Q_FULL;
    tr_identity(&g_identity);
    g_lastError = GAN_OK;
    memset(&g_stats, 0, sizeof g_stats);
    return GAN_OK;
}

void GAN_Shutdown(void) {
    if (g_clips) {
        for (uint32_t i = 0; i < g_clipCap; i++) {
            free(g_clips[i].tracks);
            free(g_clips[i].events);
        }
    }
    free(g_bones);
    free(g_clips);
    free(g_samp);
    free(g_layers);
    free(g_iks);
    free(g_evQueue);
    free(g_arena);
    g_bones = NULL;
    g_clips = NULL;
    g_samp = NULL;
    g_layers = NULL;
    g_iks = NULL;
    g_evQueue = NULL;
    g_arena = NULL;
    g_boneCap = g_boneCount = 0;
    g_clipCap = g_clipCount = 0;
    g_sampCap = g_sampCount = 0;
    g_layerCap = g_layerCount = 0;
    g_ikCap = g_ikCount = 0;
    g_evQueueCap = 0;
    g_evQueueCount = 0;
    g_eventsEmitted = 0;
    g_arenaCap = g_arenaUsed = 0;
    g_quality = GAN_Q_FULL;
    memset(&g_stats, 0, sizeof g_stats);
    g_lastError = GAN_OK;
}

/* ---------------- esqueleto ---------------------------------------------- */

static bool name_ok(const char* n) {
    return n && n[0] != '\0' && strlen(n) <= GAN_MAX_NAME;
}

int GAN_DefineBone(const char* name, int32_t parent,
                   GANHumanoid humanoid) {
    g_lastError = GAN_OK;
    if (!name_ok(name) || parent >= (int32_t)g_boneCount) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    if (g_boneCount >= g_boneCap) {
        g_lastError = GAN_ERR_FULL;
        return -1;
    }
    for (uint32_t i = 0; i < g_boneCount; i++) {
        if (strcmp(g_bones[i].name, name) == 0) {
            g_lastError = GAN_ERR_ARG;
            return -1;
        }
    }
    GanBone* b = &g_bones[g_boneCount];
    memset(b, 0, sizeof *b);
    strcpy(b->name, name);
    b->parent = parent;
    b->humanoid = humanoid;
    tr_identity(&b->rest);
    tr_identity(&b->local);
    b->finger = humanoid == GAN_H_LEFT_INDEX || humanoid == GAN_H_RIGHT_INDEX;
    return (int)g_boneCount++;
}

int GAN_BoneId(const char* name) {
    if (!name) return -1;
    for (uint32_t i = 0; i < g_boneCount; i++)
        if (strcmp(g_bones[i].name, name) == 0) return (int)i;
    return -1;
}

const char* GAN_BoneName(int id) {
    if (id < 0 || (uint32_t)id >= g_boneCount) return NULL;
    return g_bones[id].name;
}

int GAN_BoneParent(int id) {
    if (id < 0 || (uint32_t)id >= g_boneCount) return -1;
    return g_bones[id].parent;
}

GANHumanoid GAN_Humanoid(int id) {
    if (id < 0 || (uint32_t)id >= g_boneCount) return GAN_H_NONE;
    return g_bones[id].humanoid;
}

int GAN_BoneCount(void) {
    return (int)g_boneCount;
}

GANResult GAN_SetRest(int id, const GANTransform* local) {
    if (id < 0 || (uint32_t)id >= g_boneCount || !local) return GAN_ERR_ARG;
    g_bones[id].rest = *local;
    return GAN_OK;
}

void GAN_SetQuality(GANQuality q) {
    if (q >= GAN_Q_FULL && q <= GAN_Q_CORE) g_quality = q;
}

GANQuality GAN_Quality(void) {
    return g_quality;
}

/* ---------------- clips --------------------------------------------------- */

static void* arena_take(uint32_t bytes) {
    if (g_arenaUsed + bytes > g_arenaCap) return NULL;
    void* p = g_arena + g_arenaUsed;
    g_arenaUsed += bytes;
    return p;
}

int GAN_ClipBegin(const char* name, float durSec) {
    g_lastError = GAN_OK;
    if (!name_ok(name) || durSec <= 0) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    if (g_clipCount > 0 && !g_clips[g_clipCount - 1].confirmed) {
        g_lastError = GAN_ERR_ARG; /* hay un clip sin cerrar */
        return -1;
    }
    if (g_clipCount >= g_clipCap) {
        g_lastError = GAN_ERR_FULL;
        return -1;
    }
    for (uint32_t i = 0; i < g_clipCount; i++) {
        if (strcmp(g_clips[i].name, name) == 0) {
            g_lastError = GAN_ERR_ARG;
            return -1;
        }
    }
    GanClip* c = &g_clips[g_clipCount];
    {
        /* conserva los buffers preasignados en Init: el memset los
         * borraba (double-free de pistas cazado por el oráculo; cola de
         * eventos inútil con evCap=0, cazado por el oráculo F0) */
        GanTrack* tracks = c->tracks;
        int cap = c->trackCap;
        GanEventDecl* events = c->events;
        int evCap = c->evCap;
        memset(c, 0, sizeof *c);
        c->tracks = tracks;
        c->trackCap = cap;
        c->events = events;
        c->evCap = evCap;
    }
    strcpy(c->name, name);
    c->dur = durSec;
    c->trackCount = 0;
    c->confirmed = false;
    return (int)g_clipCount++; /* el id se confirma con ClipEnd */
}

GANResult GAN_Track(int clipId, int boneId, GANChannel ch,
                    const float* times, const void* values, int count) {
    g_lastError = GAN_OK;
    if (clipId < 0 || (uint32_t)clipId >= g_clipCount || !times || !values ||
        count <= 0 || g_clips[clipId].confirmed) {
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    if (boneId < 0 || (uint32_t)boneId >= g_boneCount) {
        g_lastError = GAN_ERR_NOT_FOUND;
        return GAN_ERR_NOT_FOUND;
    }
    GanClip* c = &g_clips[clipId];
    if (c->trackCount >= c->trackCap) {
        c->trackCap *= 2;
        GanTrack* nr =
            (GanTrack*)realloc(c->tracks, c->trackCap * sizeof(GanTrack));
        if (!nr) {
            c->trackCap /= 2;
            g_lastError = GAN_ERR_FULL;
            return GAN_ERR_FULL;
        }
        c->tracks = nr;
    }
    uint32_t vsize = (ch == GAN_CH_ROT) ? 16 : 12;
    float* ts = (float*)arena_take(count * sizeof(float));
    uint8_t* vs = (uint8_t*)arena_take(count * vsize);
    if (!ts || !vs) {
        g_lastError = GAN_ERR_FULL; /* la arena NO retrocede: presupuesto */
        return GAN_ERR_FULL;
    }
    memcpy(ts, times, count * sizeof(float));
    memcpy(vs, values, count * vsize);
    GanTrack* tr = &c->tracks[c->trackCount++];
    tr->bone = boneId;
    tr->ch = ch;
    tr->tOffset = (uint32_t)((uint8_t*)ts - g_arena);
    tr->vOffset = (uint32_t)(vs - g_arena);
    tr->count = count;
    return GAN_OK;
}

int GAN_ClipEnd(void) {
    g_lastError = GAN_OK;
    if (g_clipCount == 0 || g_clips[g_clipCount - 1].confirmed) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    g_clips[g_clipCount - 1].confirmed = true;
    return (int)g_clipCount - 1;
}

int GAN_ClipId(const char* name) {
    if (!name) return -1;
    for (uint32_t i = 0; i < g_clipCount; i++)
        if (g_clips[i].confirmed && strcmp(g_clips[i].name, name) == 0)
            return (int)i;
    return -1;
}

float GAN_ClipDuration(int clipId) {
    if (clipId < 0 || (uint32_t)clipId >= g_clipCount ||
        !g_clips[clipId].confirmed)
        return 0;
    return g_clips[clipId].dur;
}

/* ---------------- muestreo ------------------------------------------------ */

static int find_key(const float* ts, int count, float t) {
    /* búsqueda lineal: pistas de la era eran cortas y cache-friendly */
    int seg = 0;
    while (seg + 1 < count && ts[seg + 1] <= t) seg++;
    return seg;
}

/* slerp: SOLO para muestrear keyframes (precisión en toda la pista);
 * la mezcla entre samplers usa nlerp (barato, caminos < 1 rad) */
static GANQuat quat_slerp(GANQuat a, GANQuat b, float t) {
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (dot < 0) {
        b.x = -b.x;
        b.y = -b.y;
        b.z = -b.z;
        b.w = -b.w;
        dot = -dot;
    }
    float k0, k1;
    if (dot > 0.9995f) {
        k0 = 1 - t;
        k1 = t; /* casi paralelos: nlerp es indistinguible */
    } else {
        float theta = acosf(dot);
        float s = sinf(theta);
        k0 = sinf((1 - t) * theta) / s;
        k1 = sinf(t * theta) / s;
    }
    GANQuat r = {a.x * k0 + b.x * k1, a.y * k0 + b.y * k1,
                 a.z * k0 + b.z * k1, a.w * k0 + b.w * k1};
    float n = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (n > 1e-9f) {
        r.x /= n;
        r.y /= n;
        r.z /= n;
        r.w /= n;
    }
    return r;
}

static void sample_track(const GanClip* c, const GanTrack* tr, float t,
                         GANTransform* out) {
    const float* ts = (const float*)(g_arena + tr->tOffset);
    const uint8_t* vs = g_arena + tr->vOffset;
    if (t <= ts[0]) {
        t = ts[0];
    } else if (t >= ts[tr->count - 1]) {
        t = ts[tr->count - 1]; /* clamp a extremos: el loop decide el sampler */
    }
    int seg = find_key(ts, tr->count, t);
    int next = seg + 1 < tr->count ? seg + 1 : seg;
    float span = ts[next] - ts[seg];
    float k = span > 1e-9f ? (t - ts[seg]) / span : 0;
    if (tr->ch == GAN_CH_ROT) {
        const GANQuat* q = (const GANQuat*)vs;
        out->rot = quat_slerp(q[seg], q[next], k);
    } else if (tr->ch == GAN_CH_POS) {
        const GANVec3* p = (const GANVec3*)vs;
        out->pos = v3_lerp(p[seg], p[next], k);
    } else {
        const GANVec3* s = (const GANVec3*)vs;
        out->scale = v3_lerp(s[seg], s[next], k);
    }
    (void)c;
}

/* ---------------- reproducción -------------------------------------------- */

int GAN_Play(int clipId, bool loop, float speed) {
    g_lastError = GAN_OK;
    if (clipId < 0 || (uint32_t)clipId >= g_clipCount ||
        !g_clips[clipId].confirmed) {
        g_lastError = GAN_ERR_NOT_FOUND;
        return -1;
    }
    if (speed <= 0) speed = 1.0f;
    if (g_sampCount >= g_sampCap) {
        /* reutiliza un sampler parado (lápida, como en gui) */
        int slot = -1;
        for (uint32_t i = 0; i < g_sampCount; i++) {
            if (!g_samp[i].active) {
                slot = (int)i;
                break;
            }
        }
        if (slot < 0) {
            g_lastError = GAN_ERR_FULL;
            return -1;
        }
        GanSampler* s = &g_samp[slot];
        s->clip = clipId;
        s->t = 0;
        s->loop = loop;
        s->speed = speed;
        s->weight = 1.0f;
        s->fadeDir = 0;
        s->active = true;
        return slot;
    }
    GanSampler* s = &g_samp[g_sampCount];
    memset(s, 0, sizeof *s);
    s->clip = clipId;
    s->loop = loop;
    s->speed = speed;
    s->weight = 1.0f;
    s->active = true;
    return (int)g_sampCount++;
}

GANResult GAN_CrossFade(int samplerId, int clipId, float durSec, bool loop,
                        float speed) {
    g_lastError = GAN_OK;
    if (samplerId < 0 || (uint32_t)samplerId >= g_sampCount ||
        clipId < 0 || (uint32_t)clipId >= g_clipCount ||
        !g_clips[clipId].confirmed || durSec <= 0) {
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    int fresh = GAN_Play(clipId, loop, speed);
    if (fresh < 0) return g_lastError;
    g_samp[samplerId].fadeDir = -1;
    g_samp[samplerId].fadeT = 0;
    g_samp[samplerId].fadeDur = durSec;
    g_samp[fresh].weight = 0.0f;
    g_samp[fresh].fadeDir = 1;
    g_samp[fresh].fadeT = 0;
    g_samp[fresh].fadeDur = durSec;
    return GAN_OK;
}

GANResult GAN_Stop(int samplerId, float fadeSec) {
    if (samplerId < 0 || (uint32_t)samplerId >= g_sampCount ||
        !g_samp[samplerId].active)
        return GAN_ERR_NOT_FOUND;
    if (fadeSec <= 0) {
        g_samp[samplerId].active = false;
        return GAN_OK;
    }
    g_samp[samplerId].fadeDir = -1;
    g_samp[samplerId].fadeT = 0;
    g_samp[samplerId].fadeDur = fadeSec;
    return GAN_OK;
}

bool GAN_SamplerActive(int samplerId) {
    if (samplerId < 0 || (uint32_t)samplerId >= g_sampCount) return false;
    return g_samp[samplerId].active;
}

float GAN_SamplerTime(int samplerId) {
    if (samplerId < 0 || (uint32_t)samplerId >= g_sampCount) return 0;
    return g_samp[samplerId].t;
}

GANResult GAN_SetTime(int samplerId, float t) {
    if (samplerId < 0 || (uint32_t)samplerId >= g_sampCount)
        return GAN_ERR_NOT_FOUND;
    g_samp[samplerId].t = t > 0 ? t : 0;
    return GAN_OK;
}

/* ---------------- F0: matemáticas de matrices e IK ----------------------- */

static GANQuat quat_conj(GANQuat q) {
    return (GANQuat){-q.x, -q.y, -q.z, q.w};
}

static GANQuat quat_norm(GANQuat q) {
    float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n > 1e-9f) {
        q.x /= n;
        q.y /= n;
        q.z /= n;
        q.w /= n;
    }
    return q;
}

static GANQuat quat_axis_angle(GANVec3 axis, float ang) {
    float s = sinf(ang * 0.5f);
    return (GANQuat){axis.x * s, axis.y * s, axis.z * s, cosf(ang * 0.5f)};
}

static GANVec3 v3_cross(GANVec3 a, GANVec3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
              a.x * b.y - a.y * b.x);
}

static float v3_dot(GANVec3 a, GANVec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float v3_len(GANVec3 a) {
    return sqrtf(v3_dot(a, a));
}

static GANVec3 v3_norm(GANVec3 a) {
    float n = v3_len(a);
    if (n > 1e-9f) return v3(a.x / n, a.y / n, a.z / n);
    return v3(0, 0, 0);
}

/* rotación de arco mínimo de a a b (AMBOS normalizados) */
static GANQuat quat_from_to(GANVec3 a, GANVec3 b) {
    float d = v3_dot(a, b);
    if (d > 0.999999f) return (GANQuat){0, 0, 0, 1};
    if (d < -0.999999f) {
        GANVec3 axis = v3_cross(a, v3(0, 0, 1));
        if (v3_len(axis) < 1e-6f) axis = v3_cross(a, v3(1, 0, 0));
        axis = v3_norm(axis);
        return (GANQuat){axis.x, axis.y, axis.z, 0.0f}; /* 180 grados */
    }
    GANVec3 c = v3_cross(a, b);
    GANQuat q = {c.x, c.y, c.z, 1.0f + d};
    return quat_norm(q);
}

/* mat4 COLUMN-MAJOR de T·R·S (m[col*4+fila]; m[15]=1) */
static void world_to_mat16(const GANTransform* t, float* m) {
    float xx = t->rot.x * t->rot.x, yy = t->rot.y * t->rot.y,
          zz = t->rot.z * t->rot.z;
    float xy = t->rot.x * t->rot.y, xz = t->rot.x * t->rot.z,
          yz = t->rot.y * t->rot.z;
    float wx = t->rot.w * t->rot.x, wy = t->rot.w * t->rot.y,
          wz = t->rot.w * t->rot.z;
    m[0] = (1.0f - 2.0f * (yy + zz)) * t->scale.x;
    m[1] = (2.0f * (xy + wz)) * t->scale.x;
    m[2] = (2.0f * (xz - wy)) * t->scale.x;
    m[3] = 0.0f;
    m[4] = (2.0f * (xy - wz)) * t->scale.y;
    m[5] = (1.0f - 2.0f * (xx + zz)) * t->scale.y;
    m[6] = (2.0f * (yz + wx)) * t->scale.y;
    m[7] = 0.0f;
    m[8] = (2.0f * (xz + wy)) * t->scale.z;
    m[9] = (2.0f * (yz - wx)) * t->scale.z;
    m[10] = (1.0f - 2.0f * (xx + yy)) * t->scale.z;
    m[11] = 0.0f;
    m[12] = t->pos.x;
    m[13] = t->pos.y;
    m[14] = t->pos.z;
    m[15] = 1.0f;
}

/* ---------------- F0: skinning CPU matricial ----------------------------- */

bool GAN_GetMatrix(int boneId, float out16[16]) {
    if (boneId < 0 || (uint32_t)boneId >= g_boneCount || !out16) return false;
    world_to_mat16(&g_bones[boneId].world, out16);
    return true;
}

int GAN_SkinPalette(float* out, uint32_t maxBones) {
    if (!out) return -1;
    uint32_t n = g_boneCount < maxBones ? g_boneCount : maxBones;
    for (uint32_t i = 0; i < n; i++)
        world_to_mat16(&g_bones[i].world, out + (size_t)i * 16);
    return (int)n;
}

/* ---------------- F0: capas ------------------------------------------------ */

int GAN_LayerAdd(int clipId, bool loop, float speed, uint64_t mask,
                 float weight) {
    g_lastError = GAN_OK;
    if (clipId < 0 || (uint32_t)clipId >= g_clipCount ||
        !g_clips[clipId].confirmed || speed <= 0) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    if (weight < 0) weight = 0;
    if (weight > 1) weight = 1;
    int slot = -1;
    if (g_layerCount >= g_layerCap) {
        for (uint32_t i = 0; i < g_layerCount; i++) {
            if (!g_layers[i].active) {
                slot = (int)i;
                break;
            }
        }
        if (slot < 0) {
            g_lastError = GAN_ERR_FULL;
            return -1;
        }
    }
    GanLayer* l = slot >= 0 ? &g_layers[slot] : &g_layers[g_layerCount];
    memset(l, 0, sizeof *l);
    l->clip = clipId;
    l->t = 0;
    l->loop = loop;
    l->speed = speed;
    l->weight = weight;
    l->mask = mask;
    l->active = true;
    if (slot < 0) slot = (int)g_layerCount++;
    return slot;
}

GANResult GAN_LayerWeight(int layerId, float weight) {
    if (layerId < 0 || (uint32_t)layerId >= g_layerCount ||
        !g_layers[layerId].active)
        return GAN_ERR_NOT_FOUND;
    if (weight < 0) weight = 0;
    if (weight > 1) weight = 1;
    g_layers[layerId].weight = weight;
    return GAN_OK;
}

GANResult GAN_LayerRemove(int layerId) {
    if (layerId < 0 || (uint32_t)layerId >= g_layerCount ||
        !g_layers[layerId].active)
        return GAN_ERR_NOT_FOUND;
    g_layers[layerId].active = false; /* lápida: el id queda estable */
    return GAN_OK;
}

bool GAN_LayerActive(int layerId) {
    if (layerId < 0 || (uint32_t)layerId >= g_layerCount) return false;
    return g_layers[layerId].active;
}

int GAN_LayerCount(void) {
    int n = 0;
    for (uint32_t i = 0; i < g_layerCount; i++)
        if (g_layers[i].active) n++;
    return n;
}

/* ---------------- F0: IK 2-bone analítico --------------------------------- */

int GAN_IKAdd(int boneUpper, int boneLower, const float target[3],
              const float poleHint[3]) {
    g_lastError = GAN_OK;
    if (boneUpper < 0 || (uint32_t)boneUpper >= g_boneCount || boneLower < 0 ||
        (uint32_t)boneLower >= g_boneCount || !target || !poleHint ||
        g_bones[boneUpper].parent < 0 ||
        g_bones[boneLower].parent != boneUpper) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    int slot = -1;
    if (g_ikCount >= g_ikCap) {
        for (uint32_t i = 0; i < g_ikCount; i++) {
            if (!g_iks[i].active) {
                slot = (int)i;
                break;
            }
        }
        if (slot < 0) {
            g_lastError = GAN_ERR_FULL;
            return -1;
        }
    }
    GanIK* ik = slot >= 0 ? &g_iks[slot] : &g_iks[g_ikCount];
    memset(ik, 0, sizeof *ik);
    ik->upper = boneUpper;
    ik->lower = boneLower;
    ik->target[0] = target[0];
    ik->target[1] = target[1];
    ik->target[2] = target[2];
    ik->pole[0] = poleHint[0];
    ik->pole[1] = poleHint[1];
    ik->pole[2] = poleHint[2];
    ik->weight = 1.0f;
    ik->active = true;
    if (slot < 0) slot = (int)g_ikCount++;
    return slot;
}

GANResult GAN_IKTarget(int ikId, float x, float y, float z) {
    if (ikId < 0 || (uint32_t)ikId >= g_ikCount || !g_iks[ikId].active)
        return GAN_ERR_NOT_FOUND;
    g_iks[ikId].target[0] = x;
    g_iks[ikId].target[1] = y;
    g_iks[ikId].target[2] = z;
    return GAN_OK;
}

GANResult GAN_IKWeight(int ikId, float weight) {
    if (ikId < 0 || (uint32_t)ikId >= g_ikCount || !g_iks[ikId].active)
        return GAN_ERR_NOT_FOUND;
    if (weight < 0) weight = 0;
    if (weight > 1) weight = 1;
    g_iks[ikId].weight = weight;
    return GAN_OK;
}

GANResult GAN_IKRemove(int ikId) {
    if (ikId < 0 || (uint32_t)ikId >= g_ikCount || !g_iks[ikId].active)
        return GAN_ERR_NOT_FOUND;
    g_iks[ikId].active = false; /* lápida: el id queda estable */
    return GAN_OK;
}

bool GAN_IKActive(int ikId) {
    if (ikId < 0 || (uint32_t)ikId >= g_ikCount) return false;
    return g_iks[ikId].active;
}

/* ---------------- F0: eventos --------------------------------------------- */

GANResult GAN_EventAdd(int clipId, float tSec, uint32_t id) {
    g_lastError = GAN_OK;
    if (clipId < 0 || (uint32_t)clipId >= g_clipCount || tSec < 0 ||
        tSec > g_clips[clipId].dur) {
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    GanClip* c = &g_clips[clipId];
    if (c->evCount >= c->evCap) {
        g_lastError = GAN_ERR_FULL;
        return GAN_ERR_FULL;
    }
    int pos = c->evCount;
    while (pos > 0 &&
           (c->events[pos - 1].t > tSec ||
            (c->events[pos - 1].t == tSec && c->events[pos - 1].id > id))) {
        c->events[pos] = c->events[pos - 1];
        pos--;
    }
    c->events[pos].t = tSec;
    c->events[pos].id = id;
    c->evCount++;
    return GAN_OK;
}

int GAN_EventCount(void) {
    return g_evQueueCount;
}

bool GAN_EventAt(int i, GANEvent* out) {
    if (i < 0 || i >= g_evQueueCount || !out) return false;
    *out = g_evQueue[i];
    return true;
}

void GAN_EventsClear(void) {
    g_evQueueCount = 0;
}

/* ---------------- Tick: muestrear + capas + IK + componer ---------------- */

static void ev_push(int clipId, float t, uint32_t id, int samplerId) {
    if ((uint32_t)g_evQueueCount >= g_evQueueCap)
        return; /* cola fija: el desbordamiento se descarta (contrato) */
    GANEvent* e = &g_evQueue[g_evQueueCount++];
    e->clipId = clipId;
    e->tSec = t;
    e->id = id;
    e->samplerId = samplerId;
}

/* eventos del clip en la ventana [tPrev, tNew); con wrap de loop la
 * ventana es [tPrev, dur) unión [0, tNew) (contrato: un Tick no salta
 * más de un ciclo) */
static void ev_emit_clip(const GanClip* c, int clipId, int samplerId,
                         float tPrev, float tNew, bool wrapped) {
    for (int i = 0; i < c->evCount; i++) {
        float t = c->events[i].t;
        bool inside = t >= tPrev && t < tNew;
        if (wrapped) inside = t >= tPrev || t < tNew;
        if (inside) ev_push(clipId, t, c->events[i].id, samplerId);
    }
}

static void compose_world(void) {
    for (uint32_t bi = 0; bi < g_boneCount; bi++) {
        GanBone* b = &g_bones[bi];
        if (b->parent < 0) {
            b->world = b->local;
        } else {
            const GANTransform* p = &g_bones[b->parent].world;
            GANVec3 posE = v3(b->local.pos.x * p->scale.x,
                              b->local.pos.y * p->scale.y,
                              b->local.pos.z * p->scale.z);
            b->world.pos = v3(p->pos.x + GAN_QuatRotate(p->rot, posE).x,
                              p->pos.y + GAN_QuatRotate(p->rot, posE).y,
                              p->pos.z + GAN_QuatRotate(p->rot, posE).z);
            b->world.rot = GAN_QuatMul(p->rot, b->local.rot);
            b->world.scale = v3(p->scale.x * b->local.scale.x,
                                p->scale.y * b->local.scale.y,
                                p->scale.z * b->local.scale.z);
        }
        b->worldValid = true;
    }
}

/* IK 2-bone: ley de cosenos con longitudes REPOSO; solución cerrada.
 * Devuelve true si aplicó alguna corrección (el caller recompone). */
static bool ik_solve(GanIK* ik) {
    GanBone* up = &g_bones[ik->upper];
    GanBone* lo = &g_bones[ik->lower];
    const GANTransform* P =
        up->parent >= 0 ? &g_bones[up->parent].world : &g_identity;

    /* longitudes de reposo (escala ignorada por contrato) */
    float L1 = v3_len(lo->rest.pos);
    if (L1 < 1e-9f) return false;
    float L2 = L1; /* sin hijo: segmento simétrico (contrato documentado) */
    GANVec3 axisLow = v3(0, 1, 0); /* eje implícito del lower hoja */
    for (uint32_t ci = 0; ci < g_boneCount; ci++) {
        if (g_bones[ci].parent == ik->lower) {
            L2 = v3_len(g_bones[ci].rest.pos);
            axisLow = v3_norm(g_bones[ci].rest.pos);
            break;
        }
    }
    if (L2 < 1e-9f || v3_len(axisLow) < 1e-9f) return false;

    /* target y pole: mundo -> espacio local de P (escala al final) */
    GANQuat Pconj = quat_conj(P->rot);
    GANVec3 tP = GAN_QuatRotate(
        Pconj, v3(ik->target[0] - P->pos.x, ik->target[1] - P->pos.y,
                  ik->target[2] - P->pos.z));
    GANVec3 pP = GAN_QuatRotate(
        Pconj, v3(ik->pole[0] - P->pos.x, ik->pole[1] - P->pos.y,
                  ik->pole[2] - P->pos.z));
    if (fabsf(P->scale.x) > 1e-9f) tP.x /= P->scale.x;
    if (fabsf(P->scale.y) > 1e-9f) tP.y /= P->scale.y;
    if (fabsf(P->scale.z) > 1e-9f) tP.z /= P->scale.z;

    GANVec3 pA = up->local.pos;
    GANVec3 d = v3(tP.x - pA.x, tP.y - pA.y, tP.z - pA.z);
    float dist = v3_len(d);
    if (dist < 1e-9f) return false;
    GANVec3 dirT = v3_norm(d);

    /* clamp del alcance: fuera de rango el hueso APUNTA al target */
    float distEff = dist;
    float minD = fabsf(L1 - L2), maxD = L1 + L2;
    if (distEff < minD) distEff = minD;
    if (distEff > maxD) distEff = maxD;
    if (distEff < 1e-9f) return false;

    float cosA = (L1 * L1 + distEff * distEff - L2 * L2) / (2.0f * L1 * distEff);
    if (cosA > 1) cosA = 1;
    if (cosA < -1) cosA = -1;
    float angA = acosf(cosA);

    /* lado del doblez: dos candidatos (+angA/-angA); gana el codo más
     * cerca del pole (componente perpendicular a dirT); empate -> +1 */
    GANVec3 poleV = v3(pP.x - pA.x, pP.y - pA.y, pP.z - pA.z);
    GANVec3 axis = v3_cross(poleV, d);
    if (v3_len(axis) < 1e-9f) {
        axis = v3_cross(dirT, v3(0, 0, 1));
        if (v3_len(axis) < 1e-9f) axis = v3_cross(dirT, v3(1, 0, 0));
    }
    axis = v3_norm(axis);
    if (v3_len(axis) < 1e-9f) return false;
    float poleAlong = v3_dot(poleV, dirT);
    GANVec3 polePerp = v3(poleV.x - dirT.x * poleAlong,
                          poleV.y - dirT.y * poleAlong,
                          poleV.z - dirT.z * poleAlong);
    GANVec3 u = dirT;
    float best = -1e30f;
    for (int s = 1; s >= -1; s--) {
        GANQuat q = quat_axis_angle(axis, (float)s * angA);
        GANVec3 cand = GAN_QuatRotate(q, dirT);
        GANVec3 rel = v3(L1 * cand.x, L1 * cand.y, L1 * cand.z);
        float score = v3_dot(rel, polePerp);
        if (score > best) {
            best = score;
            u = cand;
        }
    }

    /* upper: girar su eje actual (en espacio P) hacia u */
    GANVec3 axisU = v3_norm(lo->rest.pos); /* eje del upper: hacia lower */
    GANQuat rotUpBase = up->local.rot;
    GANVec3 dirU = GAN_QuatRotate(rotUpBase, axisU);
    GANQuat qFix = quat_from_to(dirU, u);
    GANQuat newUp = quat_norm(GAN_QuatMul(
        GAN_QuatMul(quat_conj(P->rot), GAN_QuatMul(qFix, P->rot)),
        rotUpBase));
    up->local.rot = GAN_QuatNlerp(rotUpBase, newUp, ik->weight);

    /* lower: su eje (hijo o implícito) debe apuntar de B al target */
    GANVec3 B = v3(pA.x + L1 * u.x, pA.y + L1 * u.y, pA.z + L1 * u.z);
    GANVec3 w = v3_norm(v3(tP.x - B.x, tP.y - B.y, tP.z - B.z));
    GANQuat rotLoBase = lo->local.rot;
    GANVec3 dirL = GAN_QuatRotate(
        GAN_QuatMul(up->local.rot, rotLoBase), axisLow);
    GANQuat qFixL = quat_from_to(dirL, w);
    GANQuat newLo = quat_norm(GAN_QuatMul(
        GAN_QuatMul(quat_conj(up->local.rot),
                    GAN_QuatMul(qFixL, up->local.rot)),
        rotLoBase));
    lo->local.rot = GAN_QuatNlerp(rotLoBase, newLo, ik->weight);
    return true;
}

void GAN_Tick(float dt) {
    /* 0) consume de la casa: la cola de eventos dura hasta el próximo Tick */
    g_evQueueCount = 0;

    /* 1) samplers: avance + fades + eventos de la ventana [tPrev, tNew) */
    for (uint32_t i = 0; i < g_sampCount; i++) {
        GanSampler* s = &g_samp[i];
        if (!s->active) continue;
        const GanClip* c = &g_clips[s->clip];
        float tPrev = s->t;
        s->t += dt * s->speed;
        bool wrapped = false;
        if (s->loop) {
            if (s->t >= c->dur) {
                s->t = fmodf(s->t, c->dur);
                wrapped = s->t < tPrev;
            }
        } else if (s->t >= c->dur) {
            s->t = c->dur;
            if (s->fadeDir == 0) s->ended = true; /* muere tras muestrear */
        }
        ev_emit_clip(c, (int)s->clip, (int)i, tPrev, s->t, wrapped);
        if (s->fadeDir != 0) {
            s->fadeT += dt;
            float k = s->fadeDur > 0 ? s->fadeT / s->fadeDur : 1;
            if (k > 1) k = 1;
            s->weight = s->fadeDir > 0 ? k : 1 - k;
            if (k >= 1) {
                if (s->fadeDir < 0) {
                    s->active = false; /* saliente muere (lápida) */
                    s->weight = 0;
                }
                s->fadeDir = 0;
            }
        }
    }
    /* orden (t, id) global del diseño: inserción estable en la cola fija */
    for (int i = 1; i < g_evQueueCount; i++) {
        GANEvent e = g_evQueue[i];
        int j = i - 1;
        while (j >= 0 &&
               (g_evQueue[j].tSec > e.tSec ||
                (g_evQueue[j].tSec == e.tSec && g_evQueue[j].id > e.id))) {
            g_evQueue[j + 1] = g_evQueue[j];
            j--;
        }
        g_evQueue[j + 1] = e;
    }
    g_eventsEmitted += (uint64_t)g_evQueueCount;

    /* 2) pose local base = reposo + samplers ponderados (solo huesos con
     * calidad; los excluidos conservan su última pose — LOD de la era) */
    for (uint32_t bi = 0; bi < g_boneCount; bi++) {
        GanBone* b = &g_bones[bi];
        b->sampled = false;
        if (g_quality == GAN_Q_NO_FINGERS && b->finger) continue;
        if (g_quality == GAN_Q_CORE && b->humanoid == GAN_H_NONE) continue;
        b->local = b->rest;
        float weightTotal = 0;
        for (uint32_t si = 0; si < g_sampCount; si++) {
            const GanSampler* s = &g_samp[si];
            if (!s->active || s->weight <= 0) continue;
            const GanClip* c = &g_clips[s->clip];
            GANTransform tmp;
            bool toco = false;
            for (int ti = 0; ti < c->trackCount; ti++) {
                const GanTrack* tr = &c->tracks[ti];
                if (tr->bone != (int32_t)bi) continue;
                sample_track(c, tr, s->t, &tmp);
                float w = s->weight;
                if (tr->ch == GAN_CH_ROT) {
                    b->local.rot = GAN_QuatNlerp(b->local.rot, tmp.rot, w);
                } else if (tr->ch == GAN_CH_POS) {
                    b->local.pos = v3_lerp(b->local.pos, tmp.pos, w);
                } else {
                    b->local.scale = v3_lerp(b->local.scale, tmp.scale, w);
                }
                toco = true;
            }
            if (toco) weightTotal += s->weight;
        }
        (void)weightTotal;
        b->base = b->local; /* F0: la base de capas/IK es la pose muestreada */
        b->sampled = true;
    }

    /* 2b) F0: capas en orden de layerId ASC; cada una mezcla SOLO los
     * canales que su clip pista, sobre el resultado de la anterior
     * (con una capa: exactamente lerp(localBase, localCapa, peso)) */
    for (uint32_t li = 0; li < g_layerCount; li++) {
        GanLayer* l = &g_layers[li];
        if (!l->active) continue;
        const GanClip* c = &g_clips[l->clip];
        l->t += dt * l->speed;
        if (l->loop) {
            if (l->t >= c->dur) l->t = fmodf(l->t, c->dur);
        } else if (l->t > c->dur) {
            l->t = c->dur; /* no-loop: retiene su pose final */
        }
        if (l->weight <= 0) continue; /* inerte: sin coste de mezcla */
        for (uint32_t bi = 0; bi < g_boneCount; bi++) {
            GanBone* b = &g_bones[bi];
            if (!b->sampled) continue;
            if (!((l->mask >> bi) & 1u)) continue;
            for (int ti = 0; ti < c->trackCount; ti++) {
                const GanTrack* tr = &c->tracks[ti];
                if (tr->bone != (int32_t)bi) continue;
                GANTransform tmp;
                sample_track(c, tr, l->t, &tmp);
                if (tr->ch == GAN_CH_ROT) {
                    b->local.rot = GAN_QuatNlerp(b->local.rot, tmp.rot, l->weight);
                } else if (tr->ch == GAN_CH_POS) {
                    b->local.pos = v3_lerp(b->local.pos, tmp.pos, l->weight);
                } else {
                    b->local.scale = v3_lerp(b->local.scale, tmp.scale, l->weight);
                }
            }
        }
    }

    /* 3) pose mundial: una pasada, padres primero (orden de declaración) */
    compose_world();

    /* 3b) F0: IK en orden de ikId ASC; cada solve re-compone para que el
     * siguiente vea el mundo actualizado (cadenas cortas: coste O(huesos)) */
    bool ikHubo = false;
    for (uint32_t ii = 0; ii < g_ikCount; ii++) {
        GanIK* ik = &g_iks[ii];
        if (!ik->active || ik->weight <= 0) continue;
        if (ik_solve(ik)) ikHubo = true;
    }
    if (ikHubo) compose_world();

    /* los no-loop que llegaron al final mueren DESPUÉS de dejar su pose
     * final puesta (si murieran antes, el último frame perdería la pose) */
    for (uint32_t i = 0; i < g_sampCount; i++) {
        if (g_samp[i].ended) {
            g_samp[i].ended = false;
            g_samp[i].active = false;
        }
    }

    g_stats.ticks++;
}

/* ---------------- consultas ------------------------------------------------ */

const GANTransform* GAN_GetLocal(int boneId) {
    if (boneId < 0 || (uint32_t)boneId >= g_boneCount) return NULL;
    return &g_bones[boneId].local;
}

const GANTransform* GAN_GetWorld(int boneId) {
    if (boneId < 0 || (uint32_t)boneId >= g_boneCount) return NULL;
    return &g_bones[boneId].world;
}

uint32_t GAN_PoseCapture(GANTransform *localOut, GANTransform *worldOut,
                         uint32_t max) {
    if (max == 0 || (!localOut && !worldOut)) return 0;
    uint32_t n = g_boneCount < max ? g_boneCount : max;
    if (n > 0 && !g_bones[0].worldValid) compose_world();
    for (uint32_t i = 0; i < n; i++) {
        if (localOut) localOut[i] = g_bones[i].local;
        if (worldOut) worldOut[i] = g_bones[i].world;
    }
    return n;
}

GANResult GAN_PoseRestore(const GANTransform *local, uint32_t count) {
    if (count != g_boneCount || (count > 0 && !local)) {
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    for (uint32_t i = 0; i < count; i++) g_bones[i].local = local[i];
    compose_world();
    g_lastError = GAN_OK;
    return GAN_OK;
}

GANResult GAN_GetError(void) {
    return g_lastError;
}

const GANStats* GAN_GetStats(void) {
    g_stats.bones = g_boneCount;
    g_stats.clips = g_clipCount;
    uint32_t active_count = 0;
    for (uint32_t i = 0; i < g_sampCount; i++)
        if (g_samp[i].active) active_count++;
    g_stats.samplersActive = active_count;
    g_stats.layersActive = (uint32_t)GAN_LayerCount();
    g_stats.ikActive = 0;
    for (uint32_t i = 0; i < g_ikCount; i++)
        if (g_iks[i].active) g_stats.ikActive++;
    g_stats.eventsEmitted = (uint32_t)(g_eventsEmitted & 0xFFFFFFFFu);
    return &g_stats;
}
