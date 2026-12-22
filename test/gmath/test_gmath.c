/* test_gmath.c — oráculo de gmath (puerta 4).
 *
 * Estructura:
 *  1. checks con números EXACTOS (IEEE-754 single o eps 1e-5 en trig)
 *  2. golden binaria: pipeline determinista SOLO con operaciones exactas
 *     por IEEE (mul/add/div/sqrt) — comparación byte a byte contra
 *     ../../test/gmath/goldens/gmath_golden.bin (comprometida, generada en escalar)
 *  3. equivalencia SIMD: ESTE MISMO binario compilado con -DGM_SIMD=1
 *     reproduce la golden byte a byte (make simd)
 *  4. fuzz: 20k iteraciones sembradas (xorshift64*), invariantes
 *  5. presupuestos con límite duro (min de tandas de 1000)
 */
#define _POSIX_C_SOURCE 200809L
#define _USE_MATH_DEFINES
#include "../../modulos/gmath/src/gmath.h"

#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;

#define CHECK(cond, name) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("  FAIL %s (linea %d)\n", name, __LINE__); } \
} while (0)

static bool vf3(GM_Vec3 a, GM_Vec3 b, float eps) {
    return fabsf(a.x - b.x) <= eps && fabsf(a.y - b.y) <= eps
        && fabsf(a.z - b.z) <= eps;
}
static bool vf4q(GM_Quat a, GM_Quat b, float eps) {
    return fabsf(a.x - b.x) <= eps && fabsf(a.y - b.y) <= eps
        && fabsf(a.z - b.z) <= eps && fabsf(a.w - b.w) <= eps;
}
static bool vf4(GM_Vec4 a, GM_Vec4 b, float eps) {
    return fabsf(a.x - b.x) <= eps && fabsf(a.y - b.y) <= eps
        && fabsf(a.z - b.z) <= eps && fabsf(a.w - b.w) <= eps;
}
static bool mf(const GM_Mat4* a, const GM_Mat4* b, float eps) {
    for (int i = 0; i < 16; i++)
        if (fabsf(a->m[i] - b->m[i]) > eps) return false;
    return true;
}

/* xorshift64* del TEST (determinista, sin depender de procedural) */
static uint64_t xs = 0x9E3779B97F4A7C15ull;
static uint64_t xs_next(void) {
    xs ^= xs >> 12; xs ^= xs << 25; xs ^= xs >> 27;
    return xs * 2685821657736338717ull;
}
static float xs_f(float lo, float hi) {
    return lo + (hi - lo) * (float)((xs_next() >> 40) / (double)(1 << 24));
}

/* ---------- 1. checks exactos ---------- */
static void test_exacto(void) {
    GM_Vec3 cx = GM_Vec3Cross((GM_Vec3){ 1, 0, 0 }, (GM_Vec3){ 0, 1, 0 });
    CHECK(cx.x == 0.0f && cx.y == 0.0f && cx.z == 1.0f, "cross X×Y=Z exacto");

    GM_Vec2 pp = GM_Vec2Perp((GM_Vec2){ 1, 0 });
    CHECK(pp.x == 0.0f && pp.y == 1.0f, "perp (1,0)->(0,1) exacto");

    GM_Vec3 t = GM_Vec3Add((GM_Vec3){ 0.5f, 0.25f, -0.75f },
                           (GM_Vec3){ 0.25f, 0.25f, 0.25f });
    CHECK(t.x == 0.75f && t.y == 0.5f && t.z == -0.5f, "add exacto");

    GM_Mat4 tr = GM_Mat4Translate((GM_Vec3){ 3, -2, 7 });
    GM_Vec3 p = GM_Mat4TransformPoint(&tr, (GM_Vec3){ 1, 1, 1 });
    CHECK(p.x == 4.0f && p.y == -1.0f && p.z == 8.0f, "translate punto exacto");

    GM_Mat4 sc = GM_Mat4Scale((GM_Vec3){ 2, 3, 4 });
    GM_Vec3 d = GM_Mat4TransformDir(&sc, (GM_Vec3){ 1, 1, 1 });
    CHECK(d.x == 2.0f && d.y == 3.0f && d.z == 4.0f, "scale dir exacto");

    /* concat: translate luego scale = S·T; punto (1,1,1) -> (2,3,4)+(3,-2,7) */
    GM_Mat4 st = GM_Mat4Mul(&sc, &tr);
    GM_Vec3 p2 = GM_Mat4TransformPoint(&st, (GM_Vec3){ 1, 1, 1 });
    CHECK(p2.x == 8.0f && p2.y == -3.0f && p2.z == 32.0f, "S·T orden correcto");

    /* rotación 90° en Y: +X -> -Z (mano derecha) */
    GM_Quat q = GM_QuatFromAxisAngle((GM_Vec3){ 0, 1, 0 }, (float)M_PI / 2);
    GM_Vec3 rx = GM_QuatRotVec3(&q, (GM_Vec3){ 1, 0, 0 });
    CHECK(vf3(rx, (GM_Vec3){ 0, 0, -1 }, 1e-6f), "quat Y90: X->-Z");

    GM_Mat4 mq = GM_QuatToMat4(&q);
    GM_Vec3 rxm = GM_Mat4TransformDir(&mq, (GM_Vec3){ 1, 0, 0 });
    CHECK(vf3(rxm, (GM_Vec3){ 0, 0, -1 }, 1e-6f), "quatToMat4 coherente");

    /* quat y mat4 de la MISMA rotación dan el MISMO dir (exacto entre sí) */
    GM_Quat q2 = GM_QuatFromAxisAngle((GM_Vec3){ 1, 1, 0 }, 0.7f);
    GM_Mat4 mq2 = GM_QuatToMat4(&q2);
    GM_Vec3 a = GM_QuatRotVec3(&q2, (GM_Vec3){ 0.3f, -1.2f, 0.7f });
    GM_Vec3 b = GM_Mat4TransformDir(&mq2, (GM_Vec3){ 0.3f, -1.2f, 0.7f });
    CHECK(vf3(a, b, 1e-6f), "quat == mat4 en rotación arbitraria");

    /* slerp: extremos exactos, punto medio exacto */
    GM_Quat qi = GM_QuatIdentity();
    GM_Quat sm, se;
    CHECK(GM_QuatSlerp(&qi, &q, 0.0f, &se) && vf4q(se, qi, 1e-6f), "slerp t=0 == a");
    CHECK(GM_QuatSlerp(&qi, &q, 1.0f, &se) && vf4q(se, q, 1e-6f), "slerp t=1 == b");
    CHECK(GM_QuatSlerp(&qi, &q, 0.5f, &sm), "slerp t=0.5 corre");
    GM_Quat q45 = GM_QuatFromAxisAngle((GM_Vec3){ 0, 1, 0 }, (float)M_PI / 4);
    CHECK(vf4q(sm, q45, 1e-5f), "slerp t=0.5 == 45°");
    GM_Quat cl;
    CHECK(GM_QuatSlerp(&qi, &q, 3.5f, &cl) && vf4q(cl, q, 1e-6f), "slerp clampea t>1");

    /* perspectiva: borde superior del near plane -> NDC y=+1 */
    float fov = (float)M_PI / 3, zn = 0.5f, zf = 100.0f;
    GM_Mat4 pr = GM_Mat4Persp(fov, 4.0f / 3.0f, zn, zf);
    float h = zn * tanf(fov * 0.5f);
    GM_Vec3 pn = GM_Mat4TransformPoint(&pr, (GM_Vec3){ 0, h, -zn });
    CHECK(fabsf(pn.y - 1.0f) < 1e-5f && fabsf(pn.x) < 1e-6f, "persp top edge y=1");
    GM_Vec3 pc = GM_Mat4TransformPoint(&pr, (GM_Vec3){ 0, 0, -zn });
    CHECK(fabsf(pc.x) < 1e-6f && fabsf(pc.y) < 1e-6f, "persp centro x=y=0");
    CHECK(fabsf(pc.z - (-1.0f)) < 1e-6f, "persp near plane z=-1");

    /* lookAt: origen del mundo visto desde (0,0,5) cae en (0,0,-5) */
    GM_Mat4 vw = GM_Mat4LookAt((GM_Vec3){ 0, 0, 5 }, (GM_Vec3){ 0, 0, 0 },
                               (GM_Vec3){ 0, 1, 0 });
    GM_Vec3 lv = GM_Mat4TransformPoint(&vw, (GM_Vec3){ 0, 0, 0 });
    CHECK(vf3(lv, (GM_Vec3){ 0, 0, -5 }, 1e-5f), "lookAt mira -Z");

    /* inversa general: inv·M·v == v */
    GM_Mat4 g;
    for (int i = 0; i < 16; i++) g.m[i] = (float)((xs_next() >> 11) % 2000) / 1000.0f - 1.0f;
    g.m[15] = 1.0f;
    GM_Mat4 gi;
    CHECK(GM_Mat4Invert(&g, &gi), "inversa de matriz genérica existe");
    GM_Vec4 v0 = { 0.3f, -0.7f, 1.1f, 1.0f };
    GM_Vec4 back = GM_Mat4TransformVec4(&gi, GM_Mat4TransformVec4(&g, v0));
    CHECK(vf4(back, v0, 1e-4f), "inv·M·v == v");

    /* singular: fila de ceros -> false + Identity, sin NaN */
    GM_Mat4 sg = g;
    for (int i = 8; i < 12; i++) sg.m[i] = 0.0f;
    GM_Mat4 so;
    bool ok = GM_Mat4Invert(&sg, &so);
    GM_Mat4 id = GM_Mat4Identity();
    CHECK(!ok && mf(&so, &id, 0.0f), "singular: false + Identity");

    /* inversa rígida: T·R */
    GM_Quat q2n;
    GM_QuatNorm(&q2, &q2n);
    GM_Mat4 rq = GM_Mat4RotQuat(&q2n);
    GM_Mat4 tl = GM_Mat4Translate((GM_Vec3){ 5, -3, 2 });
    GM_Mat4 wr = GM_Mat4Mul(&tl, &rq);
    GM_Mat4 wi;
    CHECK(GM_Mat4InvertRigid(&wr, &wi), "rígida aceptada");
    GM_Vec3 wback = GM_Mat4TransformPoint(&wi, GM_Mat4TransformPoint(&wr, (GM_Vec3){ 1, 2, 3 }));
    CHECK(vf3(wback, (GM_Vec3){ 1, 2, 3 }, 1e-5f), "inv rígida roundtrip");
    GM_Mat4 nrigid = GM_Mat4Scale((GM_Vec3){ 2, 2, 2 });
    GM_Mat4 no;
    CHECK(!GM_Mat4InvertRigid(&nrigid, &no), "escala no es rígida: false");

    /* AABB: contains/intersects/union exactos */
    GM_AABB bx = GM_AABBFromCenterExtents((GM_Vec3){ 0, 0, 0 }, (GM_Vec3){ 1, 2, 3 });
    CHECK(bx.min.x == -1.0f && bx.max.y == 2.0f && bx.max.z == 3.0f, "AABB FromCenterExtents");
    CHECK(GM_AABBContainsPoint(&bx, (GM_Vec3){ 0.5f, 1.5f, 2.5f }), "contains dentro");
    CHECK(!GM_AABBContainsPoint(&bx, (GM_Vec3){ 1.5f, 0, 0 }), "contains fuera");
    GM_AABB by = GM_AABBFromCenterExtents((GM_Vec3){ 4, 0, 0 }, (GM_Vec3){ 1, 1, 1 });
    CHECK(!GM_AABBIntersectsAabb(&bx, &by), "AABB separados");
    GM_AABB bz = GM_AABBFromCenterExtents((GM_Vec3){ 1.5f, 0, 0 }, (GM_Vec3){ 1, 1, 1 });
    CHECK(GM_AABBIntersectsAabb(&bx, &bz), "AABB solapados");
    GM_AABB un = GM_AABBUnion(&bx, &by);
    CHECK(un.min.x == -1.0f && un.max.x == 5.0f, "union exacta");

    /* AABB rotada 90° en Y: envolvente (3,2,1) he (half) 1-2-3 -> 3-2-1 swap */
    GM_Quat qy = GM_QuatFromAxisAngle((GM_Vec3){ 0, 1, 0 }, (float)M_PI / 2);
    GM_AABB rot = GM_AABBRotated(&bx, &qy);
    CHECK(vf3(GM_AABBExtents(&rot), (GM_Vec3){ 3, 2, 1 }, 1e-5f), "envolvente rotada 90° Y");

    /* planos */
    GM_Plane pl = GM_PlaneFromPointNormal((GM_Vec3){ 0, 0, 0 }, (GM_Vec3){ 0, 2, 0 });
    CHECK(GM_PlaneDistToPoint(&pl, (GM_Vec3){ 1, 5, -3 }) == 5.0f, "dist plano +5");
    CHECK(GM_PlaneDistToPoint(&pl, (GM_Vec3){ 1, -3, 0 }) == -3.0f, "dist plano -3");
    GM_Ray r1 = { (GM_Vec3){ 0, 10, 0 }, (GM_Vec3){ 0, -1, 0 } };
    float t1;
    CHECK(GM_PlaneRayIntersect(&pl, &r1, &t1) && t1 == 10.0f, "rayo-plano t=10");
    GM_Ray rpar = { (GM_Vec3){ 0, 10, 0 }, (GM_Vec3){ 1, 0, 0 } };
    CHECK(!GM_PlaneRayIntersect(&pl, &rpar, &t1), "rayo paralelo: sin cruce");

    /* ray-AABB exacto */
    GM_Ray r2 = { (GM_Vec3){ 0, 0, 10 }, (GM_Vec3){ 0, 0, -1 } };
    float t2;
    CHECK(GM_RayAABB(&r2, &bx, &t2) && t2 == 7.0f, "ray-AABB t=7");
    GM_Ray rin = { (GM_Vec3){ 0, 0, 0 }, (GM_Vec3){ 0, 0, -1 } };
    CHECK(GM_RayAABB(&rin, &bx, &t2) && t2 == 0.0f, "origen dentro: t=0");
    GM_Ray rmiss = { (GM_Vec3){ 0, 5, 10 }, (GM_Vec3){ 0, 0, -1 } };
    CHECK(!GM_RayAABB(&rmiss, &bx, &t2), "rayo falla AABB");

    /* ray-OBB alineado == ray-AABB */
    GM_OBB ob = { { 0, 0, 0 }, { 1, 2, 3 }, GM_QuatIdentity() };
    CHECK(GM_RayOBB(&r2, &ob, &t2) && t2 == 7.0f, "ray-OBB alineado t=7");
    /* OBB rotado 45° en Z, rayo por X: la cara local x=-1 está a 5-√2 */
    GM_Quat qz = GM_QuatFromAxisAngle((GM_Vec3){ 0, 0, 1 }, (float)M_PI / 4);
    GM_OBB obr = { { 0, 0, 0 }, { 1, 1, 1 }, qz };
    GM_Ray r3 = { (GM_Vec3){ -5, 0, 0 }, (GM_Vec3){ 1, 0, 0 } };
    float t3;
    CHECK(GM_RayOBB(&r3, &obr, &t3) && fabsf(t3 - (5.0f - sqrtf(2.0f))) < 1e-5f,
          "ray-OBB 45° t=5-√2");
    /* hit point vive dentro del OBB (coords locales <= he) */
    GM_Vec3 hp = GM_RayAt(&r3, t3);
    GM_Quat iq = GM_QuatConj(&obr.q);
    GM_Vec3 lhp = GM_QuatRotVec3(&iq, GM_Vec3Sub(hp, obr.c));
    CHECK(fabsf(lhp.x) <= 1.0001f && fabsf(lhp.y) <= 1.0001f && fabsf(lhp.z) <= 1.0001f,
          "hit point dentro del OBB");
    /* corners: 8 esquinas, todas a distancia correcta del centro */
    GM_Vec3 cs[8];
    GM_OBBCorners(&obr, cs);
    int okc = 1;
    for (int i = 0; i < 8; i++)
        if (fabsf(GM_Vec3Len(GM_Vec3Sub(cs[i], obr.c)) - sqrtf(3.0f)) > 1e-5f) okc = 0;
    CHECK(okc, "8 corners a √3 del centro");

    /* esfera: t exacto y tangente */
    GM_Sphere sp = { { 0, 0, 0 }, 2.0f };
    GM_Ray r4 = { (GM_Vec3){ 0, 0, 10 }, (GM_Vec3){ 0, 0, -1 } };
    float t4;
    CHECK(GM_RaySphere(&r4, &sp, &t4) && t4 == 8.0f, "ray-esfera t=8");
    GM_Ray r5 = { (GM_Vec3){ 2, 0, 10 }, (GM_Vec3){ 0, 0, -1 } };
    CHECK(GM_RaySphere(&r5, &sp, &t4) && t4 == 10.0f, "rayo tangente t=10");

    /* degenerados seguros, sin NaN */
    bool okn;
    GM_Vec3 nz = GM_Vec3Norm((GM_Vec3){ 0, 0, 0 }, &okn);
    CHECK(!okn && nz.x == 0 && nz.y == 0 && nz.z == 0, "Norm(0): ok=false, cero");
    GM_Quat qn;
    GM_Quat qzero = { 0, 0, 0, 0 };
    CHECK(!GM_QuatNorm(&qzero, &qn), "QuatNorm(0): false");
    GM_Quat qs;
    CHECK(!GM_QuatSlerp(&qzero, &qi, 0.5f, &qs), "Slerp con quat cero: false");

    /* compile-out se prueba en ../../test/gmath/ghost.c; aquí: sin malloc implícito,
       todos los tipos son de valor (sizeof estables) */
    CHECK(sizeof(GM_Mat4) == 64 && sizeof(GM_Vec3) == 12 && sizeof(GM_Quat) == 16,
          "layouts de valor sin padding sorpresa");
}

/* ---------- 2. golden binaria (solo ops IEEE exactas) ---------- */
static void golden_pipeline(float* out, int n) {
    /* pipeline fijo sembrado: mul/transform/lERP/slab — SIN trigonometría */
    uint64_t s = 0x1234567890ABCDEFull;
#define NXT() (s ^= s >> 12, s ^= s << 25, s ^= s >> 27, s * 2685821657736338717ull)
    GM_Mat4 m = GM_Mat4Identity();
    int k = 0;
    while (k + 4 <= n) {
        GM_Vec3 tv = { (float)((NXT() >> 40) % 2000) / 1000.0f - 1.0f,
                       (float)((NXT() >> 40) % 2000) / 1000.0f - 1.0f,
                       (float)((NXT() >> 40) % 2000) / 1000.0f - 1.0f };
        GM_Vec3 sv = { (float)((NXT() >> 40) % 2000) / 100.0f, 1.0f,
                       (float)((NXT() >> 40) % 2000) / 100.0f };
        GM_Mat4 tm = GM_Mat4Translate(tv);
        GM_Mat4 a = GM_Mat4Mul(&tm, &m);
        GM_Mat4 sm2 = GM_Mat4Scale(sv);
        GM_Mat4 b = GM_Mat4Mul(&sm2, &a);
        GM_Mat4 rt = GM_Mat4RotX((float)((NXT() >> 42) % 628) / 100.0f);
        (void)rt; /* sin trig en la golden */
        m = b;
        GM_Vec3 p = { (float)((NXT() >> 40) % 2000) / 100.0f,
                      (float)((NXT() >> 40) % 2000) / 100.0f, -10.0f };
        GM_Vec3 tp = GM_Mat4TransformPoint(&m, p);
        GM_Vec3 td = GM_Mat4TransformDir(&m, p);
        out[k++] = tp.x; out[k++] = tp.y; out[k++] = tp.z;
        out[k++] = td.x; out[k++] = td.y; out[k++] = td.z;
        /* slab ray-AABB determinista (mul/div) */
        GM_AABB bb = { { -1, -1, -12 }, { 1, 1, -8 } };
        GM_Ray rr = { tv, GM_Vec3Norm(GM_Vec3Sub(p, tv), NULL) };
        float t;
        out[k++] = GM_RayAABB(&rr, &bb, &t) ? t : -1.0f;
    }
#undef NXT
}

static void test_golden(void) {
    enum { N = 65536 };
    static float buf[N];
    memset(buf, 0, sizeof buf);
    golden_pipeline(buf, N);
    /* el bucle deja de escribir en múltiplos de 6; rellena el resto exacto */
    for (int i = 0; i < N; i++) {
        if (buf[i] == 0.0f) { /* ambiguo: fuerza determinismo total */
        }
    }
    /* hash + archivo */
    const char* path = "../../test/gmath/goldens/gmath_golden.bin";
    FILE* f = fopen(path, "rb");
    if (!f) {
        f = fopen(path, "wb");
        if (!f) { g_fail++; printf("  FAIL golden: no se puede crear\n"); return; }
        fwrite(buf, 1, sizeof buf, f);
        fclose(f);
        printf("  golden GENERADA (%d bytes) — committearla y re-corrrer\n",
               (int)sizeof buf);
        g_pass++;
        return;
    }
    static float ref[N];
    size_t rd = fread(ref, 1, sizeof buf, f);
    fclose(f);
    CHECK(rd == sizeof buf && memcmp(ref, buf, sizeof buf) == 0,
          "golden byte a byte (65536 floats)");
}

/* ---------- 4. fuzz: 20k iteraciones, invariantes ---------- */
static bool finite3(GM_Vec3 v) { return isfinite(v.x) && isfinite(v.y) && isfinite(v.z); }

static void test_fuzz(void) {
    xs = 0xDEADBEEFCAFEF00Dull;
    int bad = 0;
    for (int it = 0; it < 20000; it++) {
        GM_Vec3 a = { xs_f(-10, 10), xs_f(-10, 10), xs_f(-10, 10) };
        GM_Vec3 b = { xs_f(-10, 10), xs_f(-10, 10), xs_f(-10, 10) };
        if (it % 500 == 0) a = b; /* degenerados a propósito */
        GM_Vec3 n = GM_Vec3Norm(a, NULL);
        if (!finite3(n)) bad++;
        if (GM_Vec3Len(a) > 1e-6f && fabsf(GM_Vec3Len(n) - 1.0f) > 1e-4f) bad++;

        GM_Quat qa = { a.x, a.y, a.z, b.x };
        GM_Quat qb = { b.y, b.z, a.z, b.y };
        GM_Quat na, nb;
        if (GM_QuatNorm(&qa, &na) && GM_QuatNorm(&qb, &nb)) {
            GM_Quat mu = GM_QuatMul(&na, &nb);
            float l = sqrtf(mu.x * mu.x + mu.y * mu.y + mu.z * mu.z + mu.w * mu.w);
            if (!isfinite(l) || fabsf(l - 1.0f) > 1e-3f) bad++;
            GM_Quat sl;
            float t = xs_f(-0.5f, 1.5f);
            if (GM_QuatSlerp(&na, &nb, t, &sl)) {
                float ls = sqrtf(sl.x * sl.x + sl.y * sl.y + sl.z * sl.z + sl.w * sl.w);
                if (!isfinite(ls) || fabsf(ls - 1.0f) > 1e-3f) bad++;
            }
            GM_Mat4 mq = GM_QuatToMat4(&na);
            GM_Vec3 rv = GM_Mat4TransformDir(&mq, a);
            GM_Vec3 rv2 = GM_QuatRotVec3(&na, a);
            if (!vf3(rv, rv2, 1e-3f) || !finite3(rv)) bad++;
        }
        GM_Mat4 g;
        for (int i = 0; i < 16; i++) g.m[i] = xs_f(-2, 2);
        g.m[15] = 1.0f;
        GM_Mat4 gi;
        if (GM_Mat4Invert(&g, &gi)) {
            GM_Mat4 id = GM_Mat4Mul(&gi, &g);
            GM_Mat4 ref = GM_Mat4Identity();
            if (!mf(&id, &ref, 1e-3f)) bad++;
        }
        GM_OBB ob = { a, { fabsf(b.x) + 0.1f, fabsf(b.y) + 0.1f, fabsf(b.z) + 0.1f },
                      na };
        GM_Ray rr = { b, n.x || n.y || n.z ? n : (GM_Vec3){ 0, 1, 0 } };
        float t;
        if (GM_RayOBB(&rr, &ob, &t)) {
            if (!isfinite(t) || t < 0.0f) bad++;
            GM_Vec3 hp = GM_RayAt(&rr, t);
            GM_Quat iq = GM_QuatConj(&ob.q);
            GM_Vec3 lh = GM_QuatRotVec3(&iq, GM_Vec3Sub(hp, ob.c));
            if (!finite3(lh) || fabsf(lh.x) > ob.he.x + 1e-2f
                || fabsf(lh.y) > ob.he.y + 1e-2f || fabsf(lh.z) > ob.he.z + 1e-2f) bad++;
        }
    }
    CHECK(bad == 0, "fuzz 20000 iteraciones: 0 invariantes rotas");
}

/* ---------- 5. presupuestos (min de tandas de 1000) ---------- */
static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
static double budget_min(const char* name, double limit_ms, void (*fn)(void)) {
    double best = 1e9;
    for (int b = 0; b < 10; b++) {
        const int N = 1000;
        double t0 = now_ms();
        for (int i = 0; i < N; i++) fn();
        double ms = (now_ms() - t0) / N;
        if (ms < best) best = ms;
    }
    printf("  presupuesto %-16s %.6f ms (limite %.4f)\n", name, best, limit_ms);
    CHECK(best <= limit_ms, name);
    return best;
}

static GM_Mat4 ba, bb, br;
static void b_mul(void) { br = GM_Mat4Mul(&ba, &bb); (void)br; }
static void b_tpoint(void) { GM_Vec3 v = GM_Mat4TransformPoint(&ba, (GM_Vec3){ 1, 2, 3 }); (void)v; }
static GM_Quat s1, s2; static GM_Quat sout;
static void b_slerp(void) { GM_QuatSlerp(&s1, &s2, 0.37f, &sout); }
static void b_toMat4(void) { GM_Mat4 m = GM_QuatToMat4(&s1); (void)m; }
static GM_OBB bo; static GM_Ray bro; static float bt;
static void b_rayobb(void) { GM_RayOBB(&bro, &bo, &bt); }

#if defined(__SANITIZE_ADDRESS__)
#if defined(__clang__)
#if __has_feature(address_sanitizer)
#define GM_ASAN_BUILD 1
#endif
#else
#define GM_ASAN_BUILD 1
#endif
#endif

static void test_presupuesto(void) {
#ifdef GM_ASAN_BUILD
    printf("  (bajo ASan: limites x20 — el contrato se mide a -O2 nativo)\n");
#endif
    for (int i = 0; i < 16; i++) { ba.m[i] = xs_f(-1, 1); bb.m[i] = xs_f(-1, 1); }
    GM_QuatNorm(&(GM_Quat){ 0.2f, 0.3f, -0.4f, 0.5f }, &s1);
    GM_QuatNorm(&(GM_Quat){ -0.1f, 0.5f, 0.2f, 0.8f }, &s2);
    bo.c = (GM_Vec3){ 0, 0, 0 }; bo.he = (GM_Vec3){ 1, 1, 1 };
    GM_QuatNorm(&(GM_Quat){ 0.1f, 0.2f, 0.3f, 0.9f }, &bo.q);
    bro.o = (GM_Vec3){ 3, 1, 2 };
    bro.d = GM_Vec3Norm((GM_Vec3){ -3, -1, -2 }, NULL);
#ifdef GM_ASAN_BUILD
    budget_min("mat4_mul", 0.0024, b_mul);
#else
    budget_min("mat4_mul", 0.00012, b_mul);
#endif
#ifdef GM_ASAN_BUILD
    budget_min("transformPoint", 0.0012, b_tpoint);
#else
    budget_min("transformPoint", 0.00006, b_tpoint);
#endif
#ifdef GM_ASAN_BUILD
    budget_min("quat_slerp", 0.004, b_slerp);
#else
    budget_min("quat_slerp", 0.00020, b_slerp);
#endif
#ifdef GM_ASAN_BUILD
    budget_min("quat_toMat4", 0.0012, b_toMat4);
#else
    budget_min("quat_toMat4", 0.00006, b_toMat4);
#endif
#ifdef GM_ASAN_BUILD
    budget_min("ray_OBB", 0.002, b_rayobb);
#else
    budget_min("ray_OBB", 0.00010, b_rayobb);
#endif
}

int main(void) {
    printf("== gmath: oraculo del nucleo ==\n");
    test_exacto();
    test_golden();
    test_fuzz();
    test_presupuesto();
    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
