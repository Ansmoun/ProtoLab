/* hooks — ProtoLab módulo 20: Motor de Puntos de Enganche (2D/3D)
 *
 * Anclas con nombre (sockets/hardpoints) sobre hospedadores: transformada
 * local + composición mundial en UNA pasada por frame, acoplamientos
 * rígidos o con retardo (damp exponencial + nlerp), slots múltiples por
 * ancla y compensación de escala del padre parametrizable. 2D y 3D: mismo
 * núcleo (vec3/quat), dos salidas. Presupuestos fijos, cero malloc tras
 * Init. Diseño: docs/ENGINE.md.
 */
#ifndef HOOKS_H
#define HOOKS_H

#include <stdbool.h>
#include <stdint.h>

#define HOOKS_VERSION "hooks v0.1.0"
#define GH_MAX_NAME 31

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GHResult {
    GH_OK = 0,
    GH_ERR_ARG = -1,      /* argumento inválido o padre no declarado antes */
    GH_ERR_FULL = -2,     /* presupuesto de anclas o acoplamientos agotado */
    GH_ERR_NOT_FOUND = -3,/* nombre/id inexistente */
    GH_ERR_TYPE = -4      /* opción de modo desconocida */
} GHResult;

typedef enum GHSmooth {
    GH_RIGID = 0,  /* rígido: sigue la ancla exacta (rueda, alerón) */
    GH_SMOOTH = 1  /* con retardo: damp exponencial (prendas ligeras) */
} GHSmooth;

typedef enum GHScale {
    GH_SCALE_INHERIT = 0,   /* hereda la escala del padre (defecto) */
    GH_SCALE_COMPENSATE = 1 /* el hijo ignora la escala del padre en sus
                             * ejes; la posición sigue escalada (anti-skew) */
} GHScale;

typedef struct GHConfig {
    uint32_t maxAnchors;      /* 0 = 128 */
    uint32_t maxAttachments;  /* 0 = 128 */
    float smoothDefaultRate;  /* tasa de damp por segundo; 0 = 12.0 */
} GHConfig;

typedef struct GHVec3 {
    float x, y, z;
} GHVec3;

typedef struct GHQuat {   /* x, y, z, w — rotación unitaria */
    float x, y, z, w;
} GHQuat;

typedef struct GHTransform {  /* transformada: pos + rot + escala */
    GHVec3 pos;
    GHQuat rot;
    GHVec3 scale;
} GHTransform;

/* Declaración de ancla (tabla de datos: la tabla viaja con el modelo). */
typedef struct GHDef {
    const char* name;   /* único; ≤ 31 chars */
    int32_t parent;       /* id del padre (ancla u hospedador) o -1 = raíz
                           * (hospedador: el motor le pone transformada) */
    GHVec3 pos;           /* local respecto del padre */
    GHQuat rot;           /* local respecto del padre */
    GHVec3 scale;         /* local respecto del padre */
} GHDef;

/* ------------------------------------------------------------------ */

GHResult GH_Init(const GHConfig* cfg);
void GH_Shutdown(void);

/* Schema: declarar es crear. Los PADRES se declaran antes que los hijos;
 * el orden de declaración ES el orden de resolución (una pasada). */
int GH_Define(const GHDef* def);            /* id o -1 (GA_GetError) */
int GH_DefineAll(const GHDef* defs, int n); /* primer id o -1; define n */

int GH_Id(const char* name);              /* -1 si no declarado */
const char* GH_Name(int id);
int GH_Parent(int id);                      /* -1 si raíz */
int GH_Count(void);

/* Transformada LOCAL de un ancla (lectura y ajuste en caliente). */
const GHTransform* GH_GetLocal(int id);
GHResult GH_SetLocal(int id, const GHTransform* t);

/* Hospedadores (anclas raíz): el motor alimenta esto CADA FRAME, antes de
 * GA_Resolve. Sin llamada, el hospedador queda en identidad. */
GHResult GH_SetHostTransform(int hostId, const GHTransform* world);

/* Acoplamientos: algo (un mesh, una cámara, un emisor) montado en un
 * ancla con SU transformada local encima. Varios por ancla (slots). */
typedef struct GHAttachDef {
    const char* name;   /* único; ≤ 31 chars */
    int32_t anchor;       /* id del ancla */
    GHVec3 pos;           /* local respecto del ancla */
    GHQuat rot;
    GHVec3 scale;
    GHSmooth smooth;      /* GA_RIGID o GA_SMOOTH */
    float rate;           /* tasa de damp (solo SMOOTH); 0 = defecto */
    GHScale scaleMode;    /* heredar o compensar la escala del padre */
} GHAttachDef;

int GH_Attach(const GHAttachDef* def);      /* id o -1 (GA_GetError) */
GHResult GH_Detach(int attachId);
int GH_AttachmentsOf(int anchorId, int* outIds, int cap); /* cuántos */

/* UNA pasada por frame: anclas en orden de declaración (padres primero),
 * luego acoplamientos (rígido exacto; smooth damp hacia su objetivo).
 * Llamar DESPUÉS de alimentar los hospedadores. Coste O(n+m). */
void GH_Resolve(float deltaSeconds);

/* Consulta O(1) del resultado cacheado de la última Resolve. */
const GHTransform* GH_GetWorld(int anchorId);       /* ancla */
const GHTransform* GH_GetAttachWorld(int attachId); /* acoplamiento */

/* Salida 2D del mismo núcleo: proyección plana (z ignorado, rotación Z,
 * escala XY). outPos/outRot/outScale pueden ser NULL. */
void GH_Get2D(int anchorId, float* outX, float* outY, float* outRot,
              float* outScaleXY);

/* Matemáticas públicas (por si otra capa las reutiliza). */
GHQuat GH_QuatFromAxisAngle(GHVec3 axis, float rad);
GHQuat GH_QuatMul(GHQuat a, GHQuat b);
GHVec3 GH_QuatRotate(GHQuat q, GHVec3 v);
GHQuat GH_QuatFromZRot(float rad);
float GH_QuatToZRot(GHQuat q);          /* componente Z en radianes */
GHResult GH_GetError(void);             /* último error (para id -1) */

typedef struct GHStats {
    uint32_t anchors;
    uint32_t attachments;
    uint32_t resolves;     /* llamadas a GA_Resolve */
    float lastResolveMs;   /* coste de la última pasada */
} GHStats;
const GHStats* GH_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* HOOKS_H */
