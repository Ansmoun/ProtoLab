/* ganchos — ProtoLab módulo 20: Motor de Puntos de Enganche (2D/3D)
 *
 * Anclas con nombre (sockets/hardpoints) sobre hospedadores: transformada
 * local + composición mundial en UNA pasada por frame, acoplamientos
 * rígidos o con retardo (damp exponencial + nlerp), slots múltiples por
 * ancla y compensación de escala del padre parametrizable. 2D y 3D: mismo
 * núcleo (vec3/quat), dos salidas. Presupuestos fijos, cero malloc tras
 * Init. Diseño: docs/MOTOR.md.
 */
#ifndef GANCHOS_H
#define GANCHOS_H

#include <stdbool.h>
#include <stdint.h>

#define GANCHOS_VERSION "ganchos v0.1.0"
#define GA_MAX_NAME 31

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GAResult {
    GA_OK = 0,
    GA_ERR_ARG = -1,      /* argumento inválido o padre no declarado antes */
    GA_ERR_FULL = -2,     /* presupuesto de anclas o acoplamientos agotado */
    GA_ERR_NOT_FOUND = -3,/* nombre/id inexistente */
    GA_ERR_TYPE = -4      /* opción de modo desconocida */
} GAResult;

typedef enum GASmooth {
    GA_RIGID = 0,  /* rígido: sigue la ancla exacta (rueda, alerón) */
    GA_SMOOTH = 1  /* con retardo: damp exponencial (prendas ligeras) */
} GASmooth;

typedef enum GAScale {
    GA_SCALE_INHERIT = 0,   /* hereda la escala del padre (defecto) */
    GA_SCALE_COMPENSATE = 1 /* el hijo ignora la escala del padre en sus
                             * ejes; la posición sigue escalada (anti-skew) */
} GAScale;

typedef struct GAConfig {
    uint32_t maxAnchors;      /* 0 = 128 */
    uint32_t maxAttachments;  /* 0 = 128 */
    float smoothDefaultRate;  /* tasa de damp por segundo; 0 = 12.0 */
} GAConfig;

typedef struct GAVec3 {
    float x, y, z;
} GAVec3;

typedef struct GAQuat {   /* x, y, z, w — rotación unitaria */
    float x, y, z, w;
} GAQuat;

typedef struct GATransform {  /* transformada: pos + rot + escala */
    GAVec3 pos;
    GAQuat rot;
    GAVec3 scale;
} GATransform;

/* Declaración de ancla (tabla de datos: la tabla viaja con el modelo). */
typedef struct GADef {
    const char* nombre;   /* único; ≤ 31 chars */
    int32_t parent;       /* id del padre (ancla u hospedador) o -1 = raíz
                           * (hospedador: el motor le pone transformada) */
    GAVec3 pos;           /* local respecto del padre */
    GAQuat rot;           /* local respecto del padre */
    GAVec3 scale;         /* local respecto del padre */
} GADef;

/* ------------------------------------------------------------------ */

GAResult GA_Init(const GAConfig* cfg);
void GA_Shutdown(void);

/* Schema: declarar es crear. Los PADRES se declaran antes que los hijos;
 * el orden de declaración ES el orden de resolución (una pasada). */
int GA_Define(const GADef* def);            /* id o -1 (GA_GetError) */
int GA_DefineAll(const GADef* defs, int n); /* primer id o -1; define n */

int GA_Id(const char* nombre);              /* -1 si no declarado */
const char* GA_Name(int id);
int GA_Parent(int id);                      /* -1 si raíz */
int GA_Count(void);

/* Transformada LOCAL de un ancla (lectura y ajuste en caliente). */
const GATransform* GA_GetLocal(int id);
GAResult GA_SetLocal(int id, const GATransform* t);

/* Hospedadores (anclas raíz): el motor alimenta esto CADA FRAME, antes de
 * GA_Resolve. Sin llamada, el hospedador queda en identidad. */
GAResult GA_SetHostTransform(int hostId, const GATransform* world);

/* Acoplamientos: algo (un mesh, una cámara, un emisor) montado en un
 * ancla con SU transformada local encima. Varios por ancla (slots). */
typedef struct GAAttachDef {
    const char* nombre;   /* único; ≤ 31 chars */
    int32_t anchor;       /* id del ancla */
    GAVec3 pos;           /* local respecto del ancla */
    GAQuat rot;
    GAVec3 scale;
    GASmooth smooth;      /* GA_RIGID o GA_SMOOTH */
    float rate;           /* tasa de damp (solo SMOOTH); 0 = defecto */
    GAScale scaleMode;    /* heredar o compensar la escala del padre */
} GAAttachDef;

int GA_Attach(const GAAttachDef* def);      /* id o -1 (GA_GetError) */
GAResult GA_Detach(int attachId);
int GA_AttachmentsOf(int anchorId, int* outIds, int cap); /* cuántos */

/* UNA pasada por frame: anclas en orden de declaración (padres primero),
 * luego acoplamientos (rígido exacto; smooth damp hacia su objetivo).
 * Llamar DESPUÉS de alimentar los hospedadores. Coste O(n+m). */
void GA_Resolve(float deltaSeconds);

/* Consulta O(1) del resultado cacheado de la última Resolve. */
const GATransform* GA_GetWorld(int anchorId);       /* ancla */
const GATransform* GA_GetAttachWorld(int attachId); /* acoplamiento */

/* Salida 2D del mismo núcleo: proyección plana (z ignorado, rotación Z,
 * escala XY). outPos/outRot/outScale pueden ser NULL. */
void GA_Get2D(int anchorId, float* outX, float* outY, float* outRot,
              float* outScaleXY);

/* Matemáticas públicas (por si otra capa las reutiliza). */
GAQuat GA_QuatFromAxisAngle(GAVec3 eje, float rad);
GAQuat GA_QuatMul(GAQuat a, GAQuat b);
GAVec3 GA_QuatRotate(GAQuat q, GAVec3 v);
GAQuat GA_QuatFromZRot(float rad);
float GA_QuatToZRot(GAQuat q);          /* componente Z en radianes */
GAResult GA_GetError(void);             /* último error (para id -1) */

typedef struct GAStats {
    uint32_t anchors;
    uint32_t attachments;
    uint32_t resolves;     /* llamadas a GA_Resolve */
    float lastResolveMs;   /* coste de la última pasada */
} GAStats;
const GAStats* GA_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GANCHOS_H */
