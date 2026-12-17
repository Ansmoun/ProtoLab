/* gmath — álgebra lineal determinista unificada de ProtoLab (núcleo, F0).
 *
 * Contrato (docs/DISENO.md): column-major, v' = M·v, mano derecha,
 * cámara mira -Z, quat (x,y,z,w) unitario, plano n·p + d = 0, rayo con
 * dir normalizado. Funciones PURAS de sus argumentos: mismo input =>
 * mismo output byte a byte (contrato Handmade Hero H2). Prohibido
 * compilar el motor con -ffast-math. Cero malloc en el módulo entero.
 *
 * Compile-out: -DGM_DISABLED deja este header vacío y compilable.
 */
#ifndef GMATH_H
#define GMATH_H

#include <stdbool.h>
#include <stdint.h>

#ifdef GM_DISABLED
#define GM_DISABLED_BODY typedef int gm_disabled_t_;
#else
#include <stddef.h>
#define GM_DISABLED_BODY typedef int gm_disabled_t_
#endif

typedef struct { float x, y; } GM_Vec2;
typedef struct { float x, y, z; } GM_Vec3;
typedef struct { float x, y, z, w; } GM_Vec4;
typedef struct { float m[16]; } GM_Mat4;          /* m[col*4 + row] */
typedef struct { float x, y, z, w; } GM_Quat;     /* unitario */
typedef struct { GM_Vec3 n; float d; } GM_Plane;  /* n·p + d = 0, |n| = 1 */
typedef struct { GM_Vec3 o, d; } GM_Ray;          /* |d| = 1 */
typedef struct { GM_Vec3 min, max; } GM_AABB;
typedef struct { GM_Vec3 c, he; GM_Quat q; } GM_OBB;
typedef struct { GM_Vec3 c; float r; } GM_Sphere;

#ifndef GM_DISABLED

/* --- vec2 --- */
GM_Vec2 GM_Vec2Add(GM_Vec2 a, GM_Vec2 b);
GM_Vec2 GM_Vec2Sub(GM_Vec2 a, GM_Vec2 b);
GM_Vec2 GM_Vec2Scale(GM_Vec2 a, float s);
float   GM_Vec2Dot(GM_Vec2 a, GM_Vec2 b);
float   GM_Vec2LenSq(GM_Vec2 a);
float   GM_Vec2Len(GM_Vec2 a);
GM_Vec2 GM_Vec2Norm(GM_Vec2 a, bool* ok);   /* cero => ok=false, (0,0) */
GM_Vec2 GM_Vec2Lerp(GM_Vec2 a, GM_Vec2 b, float t);
GM_Vec2 GM_Vec2Perp(GM_Vec2 a);             /* rotado +90°: (-y, x) */

/* --- vec3 --- */
GM_Vec3 GM_Vec3Add(GM_Vec3 a, GM_Vec3 b);
GM_Vec3 GM_Vec3Sub(GM_Vec3 a, GM_Vec3 b);
GM_Vec3 GM_Vec3Scale(GM_Vec3 a, float s);
GM_Vec3 GM_Vec3Mul(GM_Vec3 a, GM_Vec3 b);   /* componente a componente */
float   GM_Vec3Dot(GM_Vec3 a, GM_Vec3 b);
GM_Vec3 GM_Vec3Cross(GM_Vec3 a, GM_Vec3 b);
float   GM_Vec3LenSq(GM_Vec3 a);
float   GM_Vec3Len(GM_Vec3 a);
GM_Vec3 GM_Vec3Norm(GM_Vec3 v, bool* ok);   /* cero => ok=false, (0,0,0) */
GM_Vec3 GM_Vec3Lerp(GM_Vec3 a, GM_Vec3 b, float t);
GM_Vec3 GM_Vec3Min(GM_Vec3 a, GM_Vec3 b);
GM_Vec3 GM_Vec3Max(GM_Vec3 a, GM_Vec3 b);

/* --- vec4 --- */
GM_Vec4 GM_Vec4Add(GM_Vec4 a, GM_Vec4 b);
GM_Vec4 GM_Vec4Sub(GM_Vec4 a, GM_Vec4 b);
GM_Vec4 GM_Vec4Scale(GM_Vec4 a, float s);
float   GM_Vec4Dot(GM_Vec4 a, GM_Vec4 b);

/* --- mat4 (column-major, v' = M·v) --- */
GM_Mat4 GM_Mat4Identity(void);
GM_Mat4 GM_Mat4Mul(const GM_Mat4* a, const GM_Mat4* b); /* a·b: b actúa primero */
GM_Mat4 GM_Mat4Translate(GM_Vec3 t);
GM_Mat4 GM_Mat4Scale(GM_Vec3 s);
GM_Mat4 GM_Mat4RotX(float rad);
GM_Mat4 GM_Mat4RotY(float rad);
GM_Mat4 GM_Mat4RotZ(float rad);
GM_Mat4 GM_Mat4RotQuat(const GM_Quat* q);
GM_Mat4 GM_Mat4Persp(float fovYRad, float aspect, float zn, float zf);
GM_Mat4 GM_Mat4Ortho(float l, float r, float b, float t, float zn, float zf);
GM_Mat4 GM_Mat4LookAt(GM_Vec3 eye, GM_Vec3 at, GM_Vec3 up);
GM_Vec3 GM_Mat4TransformPoint(const GM_Mat4* m, GM_Vec3 p);      /* w=1, /w */
GM_Vec3 GM_Mat4TransformDir(const GM_Mat4* m, GM_Vec3 d);        /* w=0 */
GM_Vec4 GM_Mat4TransformVec4(const GM_Mat4* m, GM_Vec4 v);
GM_Mat4 GM_Mat4Transpose(const GM_Mat4* m);
bool    GM_Mat4Invert(const GM_Mat4* m, GM_Mat4* out); /* singular => false + Identity */
bool    GM_Mat4InvertRigid(const GM_Mat4* m, GM_Mat4* out); /* rot+trans pura */

/* --- quat --- */
GM_Quat GM_QuatIdentity(void);
GM_Quat GM_QuatFromAxisAngle(GM_Vec3 axis, float rad); /* axis unitario */
GM_Quat GM_QuatMul(const GM_Quat* a, const GM_Quat* b); /* b actúa primero */
GM_Quat GM_QuatConj(const GM_Quat* q);
bool    GM_QuatNorm(const GM_Quat* q, GM_Quat* out); /* cero => false + Identity */
bool    GM_QuatSlerp(const GM_Quat* a, const GM_Quat* b, float t, GM_Quat* out);
GM_Vec3 GM_QuatRotVec3(const GM_Quat* q, GM_Vec3 v); /* rotación por quat */
GM_Mat4 GM_QuatToMat4(const GM_Quat* q);

/* --- AABB --- */
GM_AABB GM_AABBFromCenterExtents(GM_Vec3 c, GM_Vec3 he);
GM_Vec3 GM_AABBCenter(const GM_AABB* b);
GM_Vec3 GM_AABBExtents(const GM_AABB* b);   /* semi-extensión */
GM_AABB GM_AABBUnion(const GM_AABB* a, const GM_AABB* b);
bool    GM_AABBContainsPoint(const GM_AABB* b, GM_Vec3 p);
bool    GM_AABBIntersectsAabb(const GM_AABB* a, const GM_AABB* b);
GM_AABB GM_AABBExpand(const GM_AABB* b, float pad);
GM_AABB GM_AABBRotated(const GM_AABB* b, const GM_Quat* q); /* envolvente de la rotada */

/* --- OBB --- */
void  GM_OBBCorners(const GM_OBB* o, GM_Vec3 out[8]);
bool  GM_OBBRayIntersect(const GM_OBB* o, const GM_Ray* r, float* tOut);

/* --- plano --- */
GM_Plane GM_PlaneFromPointNormal(GM_Vec3 p, GM_Vec3 n); /* normaliza n */
GM_Plane GM_PlaneFrom3Points(GM_Vec3 a, GM_Vec3 b, GM_Vec3 c);
float    GM_PlaneDistToPoint(const GM_Plane* pl, GM_Vec3 p);
bool     GM_PlaneRayIntersect(const GM_Plane* pl, const GM_Ray* r, float* tOut);

/* --- rayo --- */
GM_Vec3 GM_RayAt(const GM_Ray* r, float t);
bool    GM_RayAABB(const GM_Ray* r, const GM_AABB* b, float* tOut);   /* slab */
bool    GM_RayOBB(const GM_Ray* r, const GM_OBB* o, float* tOut);
bool    GM_RaySphere(const GM_Ray* r, const GM_Sphere* s, float* tOut);

#endif /* !GM_DISABLED */

#endif /* GMATH_H */
