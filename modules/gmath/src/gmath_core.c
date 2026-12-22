/* gmath_core.c — implementación escalar (fallback canónico). Todo IEEE-754
 * single, sin estado global, sin malloc: funciones puras de sus argumentos.
 * Las rutas SSE2 (-DGM_SIMD=1) viven aquí también y DEBEN producir salidas
 * bit a bit idénticas a estas; el oráculo lo verifica.
 */
#include "gmath.h"

#ifndef GM_DISABLED

#include <math.h>
#if defined(GM_SIMD) && (defined(__x86_64__) || defined(__SSE2__))
#include <emmintrin.h>
#endif

/* helpers internos */
static float gm_minf(float a, float b) { return a < b ? a : b; }
static float gm_maxf(float a, float b) { return a > b ? a : b; }

/* ---------- vec2 ---------- */
GM_Vec2 GM_Vec2Add(GM_Vec2 a, GM_Vec2 b) { return (GM_Vec2){ a.x + b.x, a.y + b.y }; }
GM_Vec2 GM_Vec2Sub(GM_Vec2 a, GM_Vec2 b) { return (GM_Vec2){ a.x - b.x, a.y - b.y }; }
GM_Vec2 GM_Vec2Scale(GM_Vec2 a, float s) { return (GM_Vec2){ a.x * s, a.y * s }; }
float GM_Vec2Dot(GM_Vec2 a, GM_Vec2 b) { return a.x * b.x + a.y * b.y; }
float GM_Vec2LenSq(GM_Vec2 a) { return a.x * a.x + a.y * a.y; }
float GM_Vec2Len(GM_Vec2 a) { return sqrtf(GM_Vec2LenSq(a)); }
GM_Vec2 GM_Vec2Norm(GM_Vec2 a, bool* ok) {
    float l = GM_Vec2Len(a);
    if (ok) *ok = l > 0.0f;
    if (l <= 0.0f) return (GM_Vec2){ 0, 0 };
    return (GM_Vec2){ a.x / l, a.y / l };
}
GM_Vec2 GM_Vec2Lerp(GM_Vec2 a, GM_Vec2 b, float t) {
    return (GM_Vec2){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
}
GM_Vec2 GM_Vec2Perp(GM_Vec2 a) { return (GM_Vec2){ -a.y, a.x }; }

/* ---------- vec3 ---------- */
GM_Vec3 GM_Vec3Add(GM_Vec3 a, GM_Vec3 b) { return (GM_Vec3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
GM_Vec3 GM_Vec3Sub(GM_Vec3 a, GM_Vec3 b) { return (GM_Vec3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
GM_Vec3 GM_Vec3Scale(GM_Vec3 a, float s) { return (GM_Vec3){ a.x * s, a.y * s, a.z * s }; }
GM_Vec3 GM_Vec3Mul(GM_Vec3 a, GM_Vec3 b) { return (GM_Vec3){ a.x * b.x, a.y * b.y, a.z * b.z }; }
float GM_Vec3Dot(GM_Vec3 a, GM_Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
GM_Vec3 GM_Vec3Cross(GM_Vec3 a, GM_Vec3 b) {
    return (GM_Vec3){ a.y * b.z - a.z * b.y,
                      a.z * b.x - a.x * b.z,
                      a.x * b.y - a.y * b.x };
}
float GM_Vec3LenSq(GM_Vec3 a) { return a.x * a.x + a.y * a.y + a.z * a.z; }
float GM_Vec3Len(GM_Vec3 a) { return sqrtf(GM_Vec3LenSq(a)); }
GM_Vec3 GM_Vec3Norm(GM_Vec3 v, bool* ok) {
    float l = GM_Vec3Len(v);
    if (ok) *ok = l > 0.0f;
    if (l <= 0.0f) return (GM_Vec3){ 0, 0, 0 };
    return (GM_Vec3){ v.x / l, v.y / l, v.z / l };
}
GM_Vec3 GM_Vec3Lerp(GM_Vec3 a, GM_Vec3 b, float t) {
    return (GM_Vec3){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                      a.z + (b.z - a.z) * t };
}
GM_Vec3 GM_Vec3Min(GM_Vec3 a, GM_Vec3 b) {
    return (GM_Vec3){ gm_minf(a.x, b.x), gm_minf(a.y, b.y), gm_minf(a.z, b.z) };
}
GM_Vec3 GM_Vec3Max(GM_Vec3 a, GM_Vec3 b) {
    return (GM_Vec3){ gm_maxf(a.x, b.x), gm_maxf(a.y, b.y), gm_maxf(a.z, b.z) };
}

/* ---------- vec4 ---------- */
GM_Vec4 GM_Vec4Add(GM_Vec4 a, GM_Vec4 b) { return (GM_Vec4){ a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }
GM_Vec4 GM_Vec4Sub(GM_Vec4 a, GM_Vec4 b) { return (GM_Vec4){ a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w }; }
GM_Vec4 GM_Vec4Scale(GM_Vec4 a, float s) { return (GM_Vec4){ a.x * s, a.y * s, a.z * s, a.w * s }; }
float GM_Vec4Dot(GM_Vec4 a, GM_Vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

/* ---------- mat4 ---------- */
GM_Mat4 GM_Mat4Identity(void) {
    GM_Mat4 r;
    for (int i = 0; i < 16; i++) r.m[i] = 0.0f;
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}
GM_Mat4 GM_Mat4Mul(const GM_Mat4* a, const GM_Mat4* b) {
#if defined(GM_SIMD) && (defined(__x86_64__) || defined(__SSE2__))
    /* r_col_c = sum_k splat(b[c*4+k]) * acol_k, k=0..3 EN ESE ORDEN:
       mismo orden de sumas que el escalar => bit a bit idéntico */
    GM_Mat4 r;
    __m128 ac0 = _mm_loadu_ps(a->m + 0);
    __m128 ac1 = _mm_loadu_ps(a->m + 4);
    __m128 ac2 = _mm_loadu_ps(a->m + 8);
    __m128 ac3 = _mm_loadu_ps(a->m + 12);
    for (int c = 0; c < 4; c++) {
        const float* bc = b->m + c * 4;
        __m128 acc = _mm_mul_ps(_mm_set1_ps(bc[0]), ac0);
        acc = _mm_add_ps(acc, _mm_mul_ps(_mm_set1_ps(bc[1]), ac1));
        acc = _mm_add_ps(acc, _mm_mul_ps(_mm_set1_ps(bc[2]), ac2));
        acc = _mm_add_ps(acc, _mm_mul_ps(_mm_set1_ps(bc[3]), ac3));
        _mm_storeu_ps(r.m + c * 4, acc);
    }
    return r;
#else
    GM_Mat4 r;
    for (int c = 0; c < 4; c++)
        for (int rw = 0; rw < 4; rw++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++)
                s += a->m[k * 4 + rw] * b->m[c * 4 + k];
            r.m[c * 4 + rw] = s;
        }
    return r;
#endif
}
GM_Mat4 GM_Mat4Translate(GM_Vec3 t) {
    GM_Mat4 r = GM_Mat4Identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}
GM_Mat4 GM_Mat4Scale(GM_Vec3 s) {
    GM_Mat4 r = GM_Mat4Identity();
    r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
    return r;
}
GM_Mat4 GM_Mat4RotX(float rad) {
    GM_Mat4 r = GM_Mat4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c;
    return r;
}
GM_Mat4 GM_Mat4RotY(float rad) {
    GM_Mat4 r = GM_Mat4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c;
    return r;
}
GM_Mat4 GM_Mat4RotZ(float rad) {
    GM_Mat4 r = GM_Mat4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c;
    return r;
}
GM_Mat4 GM_Mat4RotQuat(const GM_Quat* q) { return GM_QuatToMat4(q); }
GM_Mat4 GM_Mat4Persp(float fovYRad, float aspect, float zn, float zf) {
    GM_Mat4 r;
    for (int i = 0; i < 16; i++) r.m[i] = 0.0f;
    float f = 1.0f / tanf(fovYRad * 0.5f);
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zf + zn) / (zn - zf);
    r.m[11] = -1.0f;
    r.m[14] = 2.0f * zf * zn / (zn - zf);
    return r;
}
GM_Mat4 GM_Mat4Ortho(float l, float r_, float b, float t, float zn, float zf) {
    GM_Mat4 m = GM_Mat4Identity();
    m.m[0] = 2.0f / (r_ - l);
    m.m[5] = 2.0f / (t - b);
    m.m[10] = 1.0f / (zn - zf);
    m.m[12] = (l + r_) / (l - r_);
    m.m[13] = (t + b) / (b - t);
    m.m[14] = zn / (zn - zf);
    return m;
}
GM_Mat4 GM_Mat4LookAt(GM_Vec3 eye, GM_Vec3 at, GM_Vec3 up) {
    GM_Vec3 f = GM_Vec3Norm(GM_Vec3Sub(at, eye), NULL); /* forward: hacia at */
    GM_Vec3 s = GM_Vec3Norm(GM_Vec3Cross(f, up), NULL); /* right */
    GM_Vec3 u = GM_Vec3Cross(s, f);                     /* up real */
    GM_Mat4 r = GM_Mat4Identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8] = s.z;
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -GM_Vec3Dot(s, eye);
    r.m[13] = -GM_Vec3Dot(u, eye);
    r.m[14] = GM_Vec3Dot(f, eye);
    return r;
}
GM_Vec3 GM_Mat4TransformPoint(const GM_Mat4* m, GM_Vec3 p) {
    GM_Vec4 v = GM_Mat4TransformVec4(
        m, (GM_Vec4){ p.x, p.y, p.z, 1.0f });
    float iw = 1.0f / v.w;
    return (GM_Vec3){ v.x * iw, v.y * iw, v.z * iw };
}
GM_Vec3 GM_Mat4TransformDir(const GM_Mat4* m, GM_Vec3 d) {
    GM_Vec4 v = GM_Mat4TransformVec4(
        m, (GM_Vec4){ d.x, d.y, d.z, 0.0f });
    return (GM_Vec3){ v.x, v.y, v.z };
}
GM_Vec4 GM_Mat4TransformVec4(const GM_Mat4* m, GM_Vec4 v) {
    GM_Vec4 r;
    r.x = m->m[0] * v.x + m->m[4] * v.y + m->m[8] * v.z + m->m[12] * v.w;
    r.y = m->m[1] * v.x + m->m[5] * v.y + m->m[9] * v.z + m->m[13] * v.w;
    r.z = m->m[2] * v.x + m->m[6] * v.y + m->m[10] * v.z + m->m[14] * v.w;
    r.w = m->m[3] * v.x + m->m[7] * v.y + m->m[11] * v.z + m->m[15] * v.w;
    return r;
}
GM_Mat4 GM_Mat4Transpose(const GM_Mat4* m) {
    GM_Mat4 r;
    for (int c = 0; c < 4; c++)
        for (int rw = 0; rw < 4; rw++)
            r.m[rw * 4 + c] = m->m[c * 4 + rw];
    return r;
}
bool GM_Mat4Invert(const GM_Mat4* m, GM_Mat4* out) {
    const float* a = m->m;
    float c00 = a[0] * a[5] - a[1] * a[4];
    float c01 = a[0] * a[6] - a[2] * a[4];
    float c02 = a[0] * a[7] - a[3] * a[4];
    float c03 = a[1] * a[6] - a[2] * a[5];
    float c04 = a[1] * a[7] - a[3] * a[5];
    float c05 = a[2] * a[7] - a[3] * a[6];
    float c06 = a[8] * a[13] - a[9] * a[12];
    float c07 = a[8] * a[14] - a[10] * a[12];
    float c08 = a[8] * a[15] - a[11] * a[12];
    float c09 = a[9] * a[14] - a[10] * a[13];
    float c10 = a[9] * a[15] - a[11] * a[13];
    float c11 = a[10] * a[15] - a[11] * a[14];
    float detail = c00 * c11 - c01 * c10 + c02 * c09 + c03 * c08
              - c04 * c07 + c05 * c06;
    if (detail == 0.0f || !isfinite(detail)) {
        if (out) *out = GM_Mat4Identity();
        return false;
    }
    float inv = 1.0f / detail;
    GM_Mat4 r;
    r.m[0] = (a[5] * c11 - a[6] * c10 + a[7] * c09) * inv;
    r.m[1] = (a[2] * c10 - a[1] * c11 - a[3] * c09) * inv;
    r.m[2] = (a[13] * c05 - a[14] * c04 + a[15] * c03) * inv;
    r.m[3] = (a[10] * c04 - a[9] * c05 - a[11] * c03) * inv;
    r.m[4] = (a[6] * c08 - a[4] * c11 - a[7] * c07) * inv;
    r.m[5] = (a[0] * c11 - a[2] * c08 + a[3] * c07) * inv;
    r.m[6] = (a[14] * c02 - a[12] * c05 - a[15] * c01) * inv;
    r.m[7] = (a[8] * c05 - a[10] * c02 + a[11] * c01) * inv;
    r.m[8] = (a[4] * c10 - a[5] * c08 + a[7] * c06) * inv;
    r.m[9] = (a[1] * c08 - a[0] * c10 - a[3] * c06) * inv;
    r.m[10] = (a[12] * c04 - a[13] * c02 + a[15] * c00) * inv;
    r.m[11] = (a[9] * c02 - a[8] * c04 - a[11] * c00) * inv;
    r.m[12] = (a[5] * c07 - a[4] * c09 - a[6] * c06) * inv;
    r.m[13] = (a[0] * c09 - a[1] * c07 + a[2] * c06) * inv;
    r.m[14] = (a[13] * c01 - a[12] * c03 - a[14] * c00) * inv;
    r.m[15] = (a[8] * c03 - a[9] * c01 + a[10] * c00) * inv;
    if (out) *out = r;
    return true;
}
bool GM_Mat4InvertRigid(const GM_Mat4* m, GM_Mat4* out) {
    /* rotación pura (ortonormal, sin escala) + traslación:
       inv = [ Rᵀ  -Rᵀ·t ]  (bloque 3x3 traspuesto, traslación negada).
       Rígida = última fila (0,0,0,1) Y columnas del bloque 3x3 unitarias
       (una escala rompe la ortonormalidad y se rechaza). */
    bool rigid = m->m[3] == 0.0f && m->m[7] == 0.0f && m->m[11] == 0.0f
              && m->m[15] == 1.0f;
    if (rigid) {
        float c0 = m->m[0] * m->m[0] + m->m[1] * m->m[1] + m->m[2] * m->m[2];
        float c1 = m->m[4] * m->m[4] + m->m[5] * m->m[5] + m->m[6] * m->m[6];
        float c2 = m->m[8] * m->m[8] + m->m[9] * m->m[9] + m->m[10] * m->m[10];
        if (fabsf(c0 - 1.0f) > 1e-4f || fabsf(c1 - 1.0f) > 1e-4f
            || fabsf(c2 - 1.0f) > 1e-4f) rigid = false;
    }
    if (!rigid) {
        if (out) *out = GM_Mat4Identity();
        return false;
    }
    GM_Mat4 r = GM_Mat4Identity();
    /* Rᵀ: r.m[c*4+rw] = m.m[rw*4+c] para el bloque 3x3 */
    for (int c = 0; c < 3; c++)
        for (int rw = 0; rw < 3; rw++)
            r.m[c * 4 + rw] = m->m[rw * 4 + c];
    GM_Vec3 t = { m->m[12], m->m[13], m->m[14] };
    r.m[12] = -(r.m[0] * t.x + r.m[4] * t.y + r.m[8] * t.z);
    r.m[13] = -(r.m[1] * t.x + r.m[5] * t.y + r.m[9] * t.z);
    r.m[14] = -(r.m[2] * t.x + r.m[6] * t.y + r.m[10] * t.z);
    if (out) *out = r;
    return true;
}

/* ---------- quat ---------- */
GM_Quat GM_QuatIdentity(void) { return (GM_Quat){ 0, 0, 0, 1.0f }; }
GM_Quat GM_QuatFromAxisAngle(GM_Vec3 axis, float rad) {
    float h = rad * 0.5f;
    float s = sinf(h);
    return (GM_Quat){ axis.x * s, axis.y * s, axis.z * s, cosf(h) };
}
GM_Quat GM_QuatMul(const GM_Quat* a, const GM_Quat* b) {
    return (GM_Quat){
        a->w * b->x + a->x * b->w + a->y * b->z - a->z * b->y,
        a->w * b->y - a->x * b->z + a->y * b->w + a->z * b->x,
        a->w * b->z + a->x * b->y - a->y * b->x + a->z * b->w,
        a->w * b->w - a->x * b->x - a->y * b->y - a->z * b->z
    };
}
GM_Quat GM_QuatConj(const GM_Quat* q) { return (GM_Quat){ -q->x, -q->y, -q->z, q->w }; }
bool GM_QuatNorm(const GM_Quat* q, GM_Quat* out) {
    float l = sqrtf(q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w);
    if (l <= 0.0f) {
        if (out) *out = GM_QuatIdentity();
        return false;
    }
    if (out) *out = (GM_Quat){ q->x / l, q->y / l, q->z / l, q->w / l };
    return true;
}
bool GM_QuatSlerp(const GM_Quat* a, const GM_Quat* b, float t, GM_Quat* out) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float la = sqrtf(a->x * a->x + a->y * a->y + a->z * a->z + a->w * a->w);
    float lb = sqrtf(b->x * b->x + b->y * b->y + b->z * b->z + b->w * b->w);
    if (la <= 0.0f || lb <= 0.0f) {
        if (out) *out = GM_QuatIdentity();
        return false;
    }
    GM_Quat bb = { b->x / lb, b->y / lb, b->z / lb, b->w / lb };
    float d = (a->x / la) * bb.x + (a->y / la) * bb.y
            + (a->z / la) * bb.z + (a->w / la) * bb.w;
    if (d < 0.0f) { /* camino corto: invierte b */
        bb.x = -bb.x; bb.y = -bb.y; bb.z = -bb.z; bb.w = -bb.w;
        d = -d;
    }
    if (d > 1.0f) d = 1.0f;
    float theta = acosf(d);
    GM_Quat r;
    if (theta < 1e-5f) { /* casi idénticos: nlerp estable */
        r.x = a->x / la + (bb.x - a->x / la) * t;
        r.y = a->y / la + (bb.y - a->y / la) * t;
        r.z = a->z / la + (bb.z - a->z / la) * t;
        r.w = a->w / la + (bb.w - a->w / la) * t;
    } else {
        float s = sinf(theta);
        float wa = sinf((1.0f - t) * theta) / s;
        float wb = sinf(t * theta) / s;
        r.x = (a->x / la) * wa + bb.x * wb;
        r.y = (a->y / la) * wa + bb.y * wb;
        r.z = (a->z / la) * wa + bb.z * wb;
        r.w = (a->w / la) * wa + bb.w * wb;
    }
    float ln = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (ln <= 0.0f) {
        if (out) *out = GM_QuatIdentity();
        return false;
    }
    if (out) *out = (GM_Quat){ r.x / ln, r.y / ln, r.z / ln, r.w / ln };
    return true;
}
GM_Vec3 GM_QuatRotVec3(const GM_Quat* q, GM_Vec3 v) {
    /* t = 2 q_v × v; v' = v + q_w t + q_v × t  (3 muls de quat-equivalentes) */
    GM_Vec3 qv = { q->x, q->y, q->z };
    GM_Vec3 t = GM_Vec3Scale(GM_Vec3Cross(qv, v), 2.0f);
    return GM_Vec3Add(GM_Vec3Add(v, GM_Vec3Scale(t, q->w)),
                      GM_Vec3Cross(qv, t));
}
GM_Mat4 GM_QuatToMat4(const GM_Quat* q) {
    float xx = q->x * q->x, yy = q->y * q->y, zz = q->z * q->z;
    float xy = q->x * q->y, xz = q->x * q->z, yz = q->y * q->z;
    float wx = q->w * q->x, wy = q->w * q->y, wz = q->w * q->z;
    GM_Mat4 r = GM_Mat4Identity();
    r.m[0] = 1.0f - 2.0f * (yy + zz);
    r.m[1] = 2.0f * (xy + wz);
    r.m[2] = 2.0f * (xz - wy);
    r.m[4] = 2.0f * (xy - wz);
    r.m[5] = 1.0f - 2.0f * (xx + zz);
    r.m[6] = 2.0f * (yz + wx);
    r.m[8] = 2.0f * (xz + wy);
    r.m[9] = 2.0f * (yz - wx);
    r.m[10] = 1.0f - 2.0f * (xx + yy);
    return r;
}

/* ---------- AABB ---------- */
GM_AABB GM_AABBFromCenterExtents(GM_Vec3 c, GM_Vec3 he) {
    return (GM_AABB){ GM_Vec3Sub(c, he), GM_Vec3Add(c, he) };
}
GM_Vec3 GM_AABBCenter(const GM_AABB* b) {
    return GM_Vec3Scale(GM_Vec3Add(b->min, b->max), 0.5f);
}
GM_Vec3 GM_AABBExtents(const GM_AABB* b) {
    return GM_Vec3Scale(GM_Vec3Sub(b->max, b->min), 0.5f);
}
GM_AABB GM_AABBUnion(const GM_AABB* a, const GM_AABB* b) {
    GM_AABB r = { GM_Vec3Min(a->min, b->min), GM_Vec3Max(a->max, b->max) };
    return r;
}
bool GM_AABBContainsPoint(const GM_AABB* b, GM_Vec3 p) {
    return p.x >= b->min.x && p.x <= b->max.x
        && p.y >= b->min.y && p.y <= b->max.y
        && p.z >= b->min.z && p.z <= b->max.z;
}
bool GM_AABBIntersectsAabb(const GM_AABB* a, const GM_AABB* b) {
    return a->min.x <= b->max.x && a->max.x >= b->min.x
        && a->min.y <= b->max.y && a->max.y >= b->min.y
        && a->min.z <= b->max.z && a->max.z >= b->min.z;
}
GM_AABB GM_AABBExpand(const GM_AABB* b, float pad) {
    GM_Vec3 e = { pad, pad, pad };
    return (GM_AABB){ GM_Vec3Sub(b->min, e), GM_Vec3Add(b->max, e) };
}
GM_AABB GM_AABBRotated(const GM_AABB* b, const GM_Quat* q) {
    /* envolvente AABB de la caja rotada: ext'_j = sum_k |R[j][k]| * he_k,
       con R[j][k] = (rotación de e_k)_j — cada eje k aporta he_k ESCALAR */
    GM_Vec3 c = GM_AABBCenter(b), he = GM_AABBExtents(b);
    GM_Vec3 nc = GM_QuatRotVec3(q, c);
    GM_Vec3 axis[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    float hek[3] = { he.x, he.y, he.z };
    GM_Vec3 ext = { 0, 0, 0 };
    for (int k = 0; k < 3; k++) {
        GM_Vec3 r = GM_QuatRotVec3(q, axis[k]); /* columna k de R */
        ext.x += fabsf(r.x) * hek[k];
        ext.y += fabsf(r.y) * hek[k];
        ext.z += fabsf(r.z) * hek[k];
    }
    GM_AABB box = { GM_Vec3Sub(nc, ext), GM_Vec3Add(nc, ext) };
    return box;
}

/* ---------- OBB ---------- */
void GM_OBBCorners(const GM_OBB* o, GM_Vec3 out[8]) {
    GM_Vec3 ax = GM_QuatRotVec3(&o->q, (GM_Vec3){ o->he.x, 0, 0 });
    GM_Vec3 ay = GM_QuatRotVec3(&o->q, (GM_Vec3){ 0, o->he.y, 0 });
    GM_Vec3 az = GM_QuatRotVec3(&o->q, (GM_Vec3){ 0, 0, o->he.z });
    int i = 0;
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2)
            for (int sz = -1; sz <= 1; sz += 2) {
                out[i++] = (GM_Vec3){
                    o->c.x + sx * ax.x + sy * ay.x + sz * az.x,
                    o->c.y + sx * ax.y + sy * ay.y + sz * az.y,
                    o->c.z + sx * ax.z + sy * ay.z + sz * az.z
                };
            }
}
bool GM_OBBRayIntersect(const GM_OBB* o, const GM_Ray* r, float* tOut) {
    /* slab en el espacio LOCAL del OBB */
    GM_Quat iq = GM_QuatConj(&o->q);
    GM_Vec3 lo = GM_QuatRotVec3(&iq, GM_Vec3Sub(r->o, o->c));
    GM_Vec3 ld = GM_QuatRotVec3(&iq, r->d);
    float tmin = 0.0f, tmax = HUGE_VALF;
    const float p[3] = { lo.x, lo.y, lo.z };
    const float d[3] = { ld.x, ld.y, ld.z };
    const float h[3] = { o->he.x, o->he.y, o->he.z };
    for (int i = 0; i < 3; i++) {
        if (d[i] == 0.0f) {
            if (fabsf(p[i]) > h[i]) return false;
        } else {
            float inv = 1.0f / d[i];
            float t1 = (-h[i] - p[i]) * inv;
            float t2 = (h[i] - p[i]) * inv;
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            tmin = gm_maxf(tmin, t1);
            tmax = gm_minf(tmax, t2);
            if (tmin > tmax) return false;
        }
    }
    if (tOut) *tOut = tmin;
    return tmax >= 0.0f;
}

/* ---------- plano ---------- */
GM_Plane GM_PlaneFromPointNormal(GM_Vec3 p, GM_Vec3 n) {
    bool ok;
    GM_Vec3 nn = GM_Vec3Norm(n, &ok);
    if (!ok) nn = (GM_Vec3){ 0, 1, 0 }; /* plano degenerado: Y-up seguro */
    return (GM_Plane){ nn, -GM_Vec3Dot(nn, p) };
}
GM_Plane GM_PlaneFrom3Points(GM_Vec3 a, GM_Vec3 b, GM_Vec3 c) {
    return GM_PlaneFromPointNormal(a, GM_Vec3Cross(GM_Vec3Sub(b, a),
                                                   GM_Vec3Sub(c, a)));
}
float GM_PlaneDistToPoint(const GM_Plane* pl, GM_Vec3 p) {
    return GM_Vec3Dot(pl->n, p) + pl->d;
}
bool GM_PlaneRayIntersect(const GM_Plane* pl, const GM_Ray* r, float* tOut) {
    float dn = GM_Vec3Dot(pl->n, r->d);
    if (dn == 0.0f) return false;
    float t = -(GM_Vec3Dot(pl->n, r->o) + pl->d) / dn;
    if (t < 0.0f) return false;
    if (tOut) *tOut = t;
    return true;
}

/* ---------- rayo ---------- */
GM_Vec3 GM_RayAt(const GM_Ray* r, float t) {
    return GM_Vec3Add(r->o, GM_Vec3Scale(r->d, t));
}
bool GM_RayAABB(const GM_Ray* r, const GM_AABB* b, float* tOut) {
    float tmin = 0.0f, tmax = HUGE_VALF;
    const float p[3] = { r->o.x, r->o.y, r->o.z };
    const float d[3] = { r->d.x, r->d.y, r->d.z };
    const float mn[3] = { b->min.x, b->min.y, b->min.z };
    const float mx[3] = { b->max.x, b->max.y, b->max.z };
    for (int i = 0; i < 3; i++) {
        if (d[i] == 0.0f) {
            if (p[i] < mn[i] || p[i] > mx[i]) return false;
        } else {
            float inv = 1.0f / d[i];
            float t1 = (mn[i] - p[i]) * inv;
            float t2 = (mx[i] - p[i]) * inv;
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            tmin = gm_maxf(tmin, t1);
            tmax = gm_minf(tmax, t2);
            if (tmin > tmax) return false;
        }
    }
    if (tOut) *tOut = tmin;
    return tmax >= 0.0f;
}
bool GM_RayOBB(const GM_Ray* r, const GM_OBB* o, float* tOut) {
    return GM_OBBRayIntersect(o, r, tOut);
}
bool GM_RaySphere(const GM_Ray* r, const GM_Sphere* s, float* tOut) {
    GM_Vec3 m = GM_Vec3Sub(r->o, s->c);
    float b = GM_Vec3Dot(m, r->d);
    float c = GM_Vec3Dot(m, m) - s->r * s->r;
    float disc = b * b - c;
    if (disc < 0.0f) return false;
    float sq = sqrtf(disc);
    float t = -b - sq;
    if (t < 0.0f) t = -b + sq; /* origen dentro: salida */
    if (t < 0.0f) return false;
    if (tOut) *tOut = t;
    return true;
}

#endif /* !GM_DISABLED */
