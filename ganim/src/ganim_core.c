/* ganim — núcleo del módulo 2. Diseño: docs/MOTOR.md. */

#include "ganim.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GAN_DEF_BONES 64
#define GAN_DEF_CLIPS 16
#define GAN_DEF_SAMPLERS 4
#define GAN_DEF_ARENA (256u * 1024u)

typedef struct {
    char nombre[GAN_MAX_NAME + 1];
    int32_t parent;
    GANHumanoid humanoid;
    GANTransform rest;  /* reposo (local) */
    GANTransform local; /* pose mezclada del último Tick */
    GANTransform world;
    bool worldValid;
    bool finger; /* dedo: saltado con calidad GAN_Q_NO_FINGERS */
} GanBone;

typedef struct {
    int32_t bone;
    GANChannel ch;
    uint32_t tOffset; /* en la arena: tiempos (float) */
    uint32_t vOffset; /* en la arena: valores (quat 16B o vec3 12B) */
    int32_t count;
} GanTrack;

typedef struct {
    char nombre[GAN_MAX_NAME + 1];
    float dur;
    GanTrack* tracks;
    int trackCount, trackCap;
    bool confirmed; /* ClipEnd hecho: ya reproducible */
} GanClip;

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
    g_bones = (GanBone*)calloc(g_boneCap, sizeof(GanBone));
    g_clips = (GanClip*)calloc(g_clipCap, sizeof(GanClip));
    g_samp = (GanSampler*)calloc(g_sampCap, sizeof(GanSampler));
    g_arena = (uint8_t*)malloc(g_arenaCap);
    if (!g_bones || !g_clips || !g_samp || !g_arena) {
        GAN_Shutdown();
        g_lastError = GAN_ERR_ARG;
        return GAN_ERR_ARG;
    }
    for (uint32_t i = 0; i < g_clipCap; i++) {
        g_clips[i].trackCap = 16;
        g_clips[i].tracks =
            (GanTrack*)malloc(g_clips[i].trackCap * sizeof(GanTrack));
        if (!g_clips[i].tracks) {
            GAN_Shutdown();
            g_lastError = GAN_ERR_ARG;
            return GAN_ERR_ARG;
        }
    }
    g_boneCount = g_clipCount = g_sampCount = g_arenaUsed = 0;
    g_quality = GAN_Q_FULL;
    tr_identity(&g_identity);
    g_lastError = GAN_OK;
    memset(&g_stats, 0, sizeof g_stats);
    return GAN_OK;
}

void GAN_Shutdown(void) {
    if (g_clips) {
        for (uint32_t i = 0; i < g_clipCap; i++) free(g_clips[i].tracks);
    }
    free(g_bones);
    free(g_clips);
    free(g_samp);
    free(g_arena);
    g_bones = NULL;
    g_clips = NULL;
    g_samp = NULL;
    g_arena = NULL;
    g_boneCap = g_boneCount = 0;
    g_clipCap = g_clipCount = 0;
    g_sampCap = g_sampCount = 0;
    g_arenaCap = g_arenaUsed = 0;
    g_quality = GAN_Q_FULL;
    memset(&g_stats, 0, sizeof g_stats);
    g_lastError = GAN_OK;
}

/* ---------------- esqueleto ---------------------------------------------- */

static bool name_ok(const char* n) {
    return n && n[0] != '\0' && strlen(n) <= GAN_MAX_NAME;
}

int GAN_DefineBone(const char* nombre, int32_t parent,
                   GANHumanoid humanoid) {
    g_lastError = GAN_OK;
    if (!name_ok(nombre) || parent >= (int32_t)g_boneCount) {
        g_lastError = GAN_ERR_ARG;
        return -1;
    }
    if (g_boneCount >= g_boneCap) {
        g_lastError = GAN_ERR_FULL;
        return -1;
    }
    for (uint32_t i = 0; i < g_boneCount; i++) {
        if (strcmp(g_bones[i].nombre, nombre) == 0) {
            g_lastError = GAN_ERR_ARG;
            return -1;
        }
    }
    GanBone* b = &g_bones[g_boneCount];
    memset(b, 0, sizeof *b);
    strcpy(b->nombre, nombre);
    b->parent = parent;
    b->humanoid = humanoid;
    tr_identity(&b->rest);
    tr_identity(&b->local);
    b->finger = humanoid == GAN_H_LEFT_INDEX || humanoid == GAN_H_RIGHT_INDEX;
    return (int)g_boneCount++;
}

int GAN_BoneId(const char* nombre) {
    if (!nombre) return -1;
    for (uint32_t i = 0; i < g_boneCount; i++)
        if (strcmp(g_bones[i].nombre, nombre) == 0) return (int)i;
    return -1;
}

const char* GAN_BoneName(int id) {
    if (id < 0 || (uint32_t)id >= g_boneCount) return NULL;
    return g_bones[id].nombre;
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

int GAN_ClipBegin(const char* nombre, float durSec) {
    g_lastError = GAN_OK;
    if (!name_ok(nombre) || durSec <= 0) {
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
        if (strcmp(g_clips[i].nombre, nombre) == 0) {
            g_lastError = GAN_ERR_ARG;
            return -1;
        }
    }
    GanClip* c = &g_clips[g_clipCount];
    {
        /* conserva el buffer de pistas preasignado en Init: el memset lo
         * borraba y el apagado lo liberaba dos veces (cazado por el
         * oráculo con ASAN del sandbox) */
        GanTrack* tracks = c->tracks;
        int cap = c->trackCap;
        memset(c, 0, sizeof *c);
        c->tracks = tracks;
        c->trackCap = cap;
    }
    strcpy(c->nombre, nombre);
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

int GAN_ClipId(const char* nombre) {
    if (!nombre) return -1;
    for (uint32_t i = 0; i < g_clipCount; i++)
        if (g_clips[i].confirmed && strcmp(g_clips[i].nombre, nombre) == 0)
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
    int nuevo = GAN_Play(clipId, loop, speed);
    if (nuevo < 0) return g_lastError;
    g_samp[samplerId].fadeDir = -1;
    g_samp[samplerId].fadeT = 0;
    g_samp[samplerId].fadeDur = durSec;
    g_samp[nuevo].weight = 0.0f;
    g_samp[nuevo].fadeDir = 1;
    g_samp[nuevo].fadeT = 0;
    g_samp[nuevo].fadeDur = durSec;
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

/* ---------------- Tick: muestrear + mezclar + componer -------------------- */

void GAN_Tick(float dt) {
    /* 1) samplers: avance + fades */
    for (uint32_t i = 0; i < g_sampCount; i++) {
        GanSampler* s = &g_samp[i];
        if (!s->active) continue;
        const GanClip* c = &g_clips[s->clip];
        s->t += dt * s->speed;
        if (s->loop) {
            if (s->t >= c->dur) s->t = fmodf(s->t, c->dur);
        } else if (s->t >= c->dur) {
            s->t = c->dur;
            if (s->fadeDir == 0) s->ended = true; /* muere tras muestrear */
        }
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

    /* 2) pose local = reposo + suma ponderada de samplers (solo huesos con
     * calidad; los excluidos conservan su última pose — LOD de la era) */
    for (uint32_t bi = 0; bi < g_boneCount; bi++) {
        GanBone* b = &g_bones[bi];
        if (g_quality == GAN_Q_NO_FINGERS && b->finger) continue;
        if (g_quality == GAN_Q_CORE && b->humanoid == GAN_H_NONE) continue;
        b->local = b->rest;
        float pesoTotal = 0;
        for (uint32_t si = 0; si < g_sampCount; si++) {
            const GanSampler* s = &g_samp[si];
            if (!s->active || s->weight <= 0) continue;
            /* ¿tiene este clip pista para este hueso? (una por canal) */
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
            if (toco) pesoTotal += s->weight;
        }
        (void)pesoTotal;
    }

    /* 3) pose mundial: una pasada, padres primero (orden de declaración) */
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

GANResult GAN_GetError(void) {
    return g_lastError;
}

const GANStats* GAN_GetStats(void) {
    g_stats.bones = g_boneCount;
    g_stats.clips = g_clipCount;
    uint32_t activos = 0;
    for (uint32_t i = 0; i < g_sampCount; i++)
        if (g_samp[i].active) activos++;
    g_stats.samplersActive = activos;
    return &g_stats;
}
