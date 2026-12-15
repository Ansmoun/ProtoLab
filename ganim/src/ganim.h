/* ganim — ProtoLab módulo 2: Runtime de Animaciones (VRM/VRMA)
 *
 * Esqueleto humanoide declarado por huesos (tabla canónica VRM), clips de
 * keyframes por canal (T/R/S), muestreo con nlerp/lerp y clamp a extremos,
 * cross-fade con pesos normalizados entre 2 samplers, composición de la
 * pose mundial en una pasada y LOD de esqueleto parametrizable. C99 puro,
 * presupuestos fijos, cero malloc tras Init. Diseño: docs/MOTOR.md.
 */
#ifndef GANIM_H
#define GANIM_H

#include <stdbool.h>
#include <stdint.h>

#define GANIM_VERSION "ganim v0.1.1"
#define GAN_MAX_NAME 31

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GANResult {
    GAN_OK = 0,
    GAN_ERR_ARG = -1,
    GAN_ERR_FULL = -2,     /* presupuesto agotado */
    GAN_ERR_NOT_FOUND = -3 /* hueso/clip/sampler inexistente */
} GANResult;

/* Rol humanoide canónico (tabla VRM; -1 = no humanoide / personalizado). */
typedef enum GANHumanoid {
    GAN_H_NONE = -1,
    GAN_H_HIPS = 0,
    GAN_H_SPINE,
    GAN_H_CHEST,
    GAN_H_UPPER_CHEST,
    GAN_H_NECK,
    GAN_H_HEAD,
    GAN_H_LEFT_SHOULDER,
    GAN_H_LEFT_UPPER_ARM,
    GAN_H_LEFT_LOWER_ARM,
    GAN_H_LEFT_HAND,
    GAN_H_RIGHT_SHOULDER,
    GAN_H_RIGHT_UPPER_ARM,
    GAN_H_RIGHT_LOWER_ARM,
    GAN_H_RIGHT_HAND,
    GAN_H_LEFT_UPPER_LEG,
    GAN_H_LEFT_LOWER_LEG,
    GAN_H_LEFT_FOOT,
    GAN_H_LEFT_TOES,
    GAN_H_RIGHT_UPPER_LEG,
    GAN_H_RIGHT_LOWER_LEG,
    GAN_H_RIGHT_FOOT,
    GAN_H_RIGHT_TOES,
    GAN_H_LEFT_INDEX, /* dedos: se saltan con calidad 1 (LOD de la era) */
    GAN_H_RIGHT_INDEX,
    GAN_H_COUNT
} GANHumanoid;

typedef struct GANConfig {
    uint32_t maxBones;    /* 0 = 64 */
    uint32_t maxClips;    /* 0 = 16 */
    uint32_t maxSamplers; /* 0 = 4 (recomendado: 2 activos para cross-fade) */
    uint32_t clipArenaKB; /* arena de keyframes; 0 = 256 KB */
} GANConfig;

typedef struct GANVec3 { float x, y, z; } GANVec3;
typedef struct GANQuat { float x, y, z, w; } GANQuat;

typedef struct GANTransform {
    GANVec3 pos;
    GANQuat rot;
    GANVec3 scale;
} GANTransform;

typedef enum GANChannel {
    GAN_CH_ROT = 0,   /* quat por keyframe */
    GAN_CH_POS = 1,   /* vec3 por keyframe */
    GAN_CH_SCALE = 2  /* vec3 por keyframe */
} GANChannel;

typedef enum GANQuality {
    GAN_Q_FULL = 0,     /* todos los huesos */
    GAN_Q_NO_FINGERS,   /* sin dedos (LOD 1 de la era) */
    GAN_Q_CORE          /* solo núcleo humanoid (LOD 2) */
} GANQuality;

/* ------------------------------------------------------------------ */

GANResult GAN_Init(const GANConfig* cfg);
void GAN_Shutdown(void);

/* Esqueleto: los padres se declaran antes (orden = pasada de composición).
 * humanoid: rol de la tabla VRM o GAN_H_NONE. */
int GAN_DefineBone(const char* nombre, int32_t parent, GANHumanoid humanoid);
int GAN_BoneId(const char* nombre);
const char* GAN_BoneName(int boneId);
int GAN_BoneParent(int boneId);
GANHumanoid GAN_Humanoid(int boneId);
int GAN_BoneCount(void);
GANResult GAN_SetRest(int boneId, const GANTransform* local);

/* Calidad (LOD de esqueleto): filtra qué huesos se actualizan por frame. */
void GAN_SetQuality(GANQuality q);
GANQuality GAN_Quality(void);

/* Clips: canales con keyframes ordenados por tiempo (segundos).
 * Los arrays se COPIAN a la arena del motor (cero punteros externos). */
int GAN_ClipBegin(const char* nombre, float durSec); /* clipId o -1 */
GANResult GAN_Track(int clipId, int boneId, GANChannel ch,
                    const float* times, const void* values, int count);
int GAN_ClipEnd(void); /* confirma y devuelve el id definitivo */
int GAN_ClipId(const char* nombre);
float GAN_ClipDuration(int clipId);

/* Reproducción: máx. samplers del presupuesto; cross-fade usa 2. */
int GAN_Play(int clipId, bool loop, float speed); /* samplerId o -1 */
GANResult GAN_CrossFade(int samplerId, int clipId, float durSec, bool loop,
                        float speed);
GANResult GAN_Stop(int samplerId, float fadeSec);
bool GAN_SamplerActive(int samplerId);
float GAN_SamplerTime(int samplerId);
GANResult GAN_SetTime(int samplerId, float t);

/* UNA pasada por frame: avanza samplers, muestrea, mezcla por pesos y
 * compone la pose mundial (padres primero). Coste O(huesos). */
void GAN_Tick(float dt);

/* Consulta O(1) de la última pose. */
const GANTransform* GAN_GetLocal(int boneId);  /* pose mezclada local */
const GANTransform* GAN_GetWorld(int boneId);  /* pose compuesta */

/* Matemáticas públicas (por si otra capa las reutiliza). */
GANQuat GAN_QuatNlerp(GANQuat a, GANQuat b, float t);
GANQuat GAN_QuatMul(GANQuat a, GANQuat b);
GANVec3 GAN_QuatRotate(GANQuat q, GANVec3 v);

GANResult GAN_GetError(void);

typedef struct GANStats {
    uint32_t bones;
    uint32_t clips;
    uint32_t samplersActive;
    uint32_t ticks;
    float lastTickMs;
} GANStats;
const GANStats* GAN_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GANIM_H */
