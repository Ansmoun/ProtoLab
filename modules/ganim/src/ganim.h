/* ganim — ProtoLab módulo 2: Runtime de Animaciones (VRM/VRMA)
 *
 * Esqueleto humanoide declarado por huesos (tabla canónica VRM), clips de
 * keyframes por canal (T/R/S), muestreo con nlerp/lerp y clamp a extremos,
 * cross-fade con pesos normalizados entre 2 samplers, composición de la
 * pose mundial en una pasada y LOD de esqueleto parametrizable. C99 puro,
 * presupuestos fijos, cero malloc tras Init. Diseño: docs/ENGINE.md.
 */
#ifndef GANIM_H
#define GANIM_H

#include <stdbool.h>
#include <stdint.h>

#define GANIM_VERSION "ganim v0.2.0"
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
    uint32_t maxLayers;   /* F0: capas sobre la pose base; 0 = 4 */
    uint32_t maxIK;       /* F0: cadenas IK 2-bone; 0 = 4 */
    uint32_t maxEvents;   /* F0: cola de eventos por Tick; 0 = 32 */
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
int GAN_DefineBone(const char* name, int32_t parent, GANHumanoid humanoid);
int GAN_BoneId(const char* name);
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
int GAN_ClipBegin(const char* name, float durSec); /* clipId o -1 */
GANResult GAN_Track(int clipId, int boneId, GANChannel ch,
                    const float* times, const void* values, int count);
int GAN_ClipEnd(void); /* confirma y devuelve el id definitivo */
int GAN_ClipId(const char* name);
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

/* Captura de pose para ragdoll/backend: buffers del caller, sin malloc
 * nuevo. Devuelve huesos escritos (0 si max=0 o ambas salidas NULL). */
uint32_t GAN_PoseCapture(GANTransform *localOut, GANTransform *worldOut,
                         uint32_t max);
/* Restaura pose local completa y recompone mundo padres→hijos. No altera
 * rest/samplers/capas/IK; count debe ser GAN_BoneCount(). */
GANResult GAN_PoseRestore(const GANTransform *local, uint32_t count);

/* ---------------- F0: skinning CPU matricial (DISENO-F0 §1) ------------ */

/* Pose mundial como mat4 COLUMN-MAJOR T·R·S del motor (16 floats). */
bool GAN_GetMatrix(int boneId, float out16[16]);

/* Paleta COMPLETA en orden de hueso (16 floats por hueso): el ÚNICO
 * acoplamiento con el renderer (dato plano para GPU o skinning CPU).
 * Devuelve las matrices escritas (min(huesos, maxBones)) o -1 si !out. */
int GAN_SkinPalette(float* out, uint32_t maxBones);

/* ---------------- F0: blending por capas (DISENO-F0 §2) ---------------- */

/* Capa sobre la pose base: muestrea SU clip con su propio tiempo y mezcla
 * lerp(localBase, localCapa, peso) SOLO en huesos enmascarados (bit i =
 * hueso i; mask 0 = capa sin efecto). Aplicadas en orden de layerId ASC
 * (cada una mezcla sobre el resultado de la anterior). layerId o -1. */
int GAN_LayerAdd(int clipId, bool loop, float speed, uint64_t mask,
                 float weight);
GANResult GAN_LayerWeight(int layerId, float weight); /* clamp 0..1, en vivo */
GANResult GAN_LayerRemove(int layerId);           /* lápida: id estable */
bool GAN_LayerActive(int layerId);
int GAN_LayerCount(void); /* capas activas */

/* ---------------- F0: IK 2-bone analítico (DISENO-F0 §3) --------------- */

/* Cadena upper->lower resuelta en el Tick (tras capas, antes de componer
 * mundo): ley de cosenos con longitudes REPOSO; poleHint decide el lado
 * del doblez. target y poleHint en ESPACIO MUNDO de la raíz. Sin
 * iteraciones: solución cerrada, determinista. ikId o -1. */
int GAN_IKAdd(int boneUpper, int boneLower, const float target[3],
              const float poleHint[3]);
GANResult GAN_IKTarget(int ikId, float x, float y, float z);
GANResult GAN_IKWeight(int ikId, float weight); /* mezcla la corrección, 0..1 */
GANResult GAN_IKRemove(int ikId);
bool GAN_IKActive(int ikId);

/* ---------------- F0: eventos de animación (DISENO-F0 §4) -------------- */

typedef struct GANEvent {
    int clipId;
    float tSec;
    uint32_t id;
    int samplerId; /* -1 si el emisor fue una capa */
} GANEvent;

/* Declara un evento EN el clip (orden interno t ASC, id ASC; duplicados
 * válidos). Durante GAN_Tick se emiten los de la ventana
 * [tAnterior, tActual) (con wrap en loops) a la cola fija. */
GANResult GAN_EventAdd(int clipId, float tSec, uint32_t id);
int GAN_EventCount(void);
bool GAN_EventAt(int i, GANEvent* out);
void GAN_EventsClear(void); /* la cola también se limpia sola al iniciar
                             * el siguiente Tick (consume de la casa) */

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
    uint32_t layersActive; /* F0 */
    uint32_t ikActive;     /* F0 */
    uint32_t eventsEmitted; /* F0: acumulado histórico */
} GANStats;
const GANStats* GAN_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GANIM_H */
