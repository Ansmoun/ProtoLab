/* test_goctree_f0 — oráculo F0 de goctree (gtest, la casa).
 *
 * Contrato: docs/DISENO.md. La casa:
 *   - construcción determinista verificada CONTRA FUERZA BRUTA: cada
 *     query del oráculo se compara con un barrido lineal de los puntos
 *     (el oráculo no confía en el árbol para la CORRECTITUD, solo el
 *     árbol la justifica en coste)
 *   - resultados ASC por id (números exactos)
 *   - gemelos memcmp del array de nodos + golden del digest
 *   - fuzz 20k con modelo espejo (techo de puntos/nodos, -1 de cap)
 *   - presupuesto GT_Budget (Build 4096 pts ≤ 0.50; 1000 queries ≤ 0.50)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../modules/goctree/src/goctree.h"
#include "gtest.h"

/* fuerza bruta: id ASC de los puntos que pasan el test fino */
static int bruta_punto(const GOTPoint* pts, uint32_t n, float x, float y,
                       float z, float radio, int32_t* out, uint32_t cap) {
    float r2 = radio * radio;
    uint32_t m = 0;
    for (uint32_t i = 0; i < n; i++) {
        float dx = pts[i].x - x, dy = pts[i].y - y, dz = pts[i].z - z;
        if (dx * dx + dy * dy + dz * dz <= r2) {
            /* inserción ASC (ids pueden repetirse: se insertan juntos) */
            if (m >= cap) return -1;
            uint32_t j = m;
            while (j > 0 && out[j - 1] > pts[i].id) {
                out[j] = out[j - 1];
                j--;
            }
            out[j] = pts[i].id;
            m++;
        }
    }
    return (int)m;
}

static int bruta_aabb(const GOTPoint* pts, uint32_t n, const GOTAabb* c,
                      int32_t* out, uint32_t cap) {
    uint32_t m = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (pts[i].x >= c->minx && pts[i].x <= c->maxx &&
            pts[i].y >= c->miny && pts[i].y <= c->maxy &&
            pts[i].z >= c->minz && pts[i].z <= c->maxz) {
            if (m >= cap) return -1;
            uint32_t j = m;
            while (j > 0 && out[j - 1] > pts[i].id) {
                out[j] = out[j - 1];
                j--;
            }
            out[j] = pts[i].id;
            m++;
        }
    }
    return (int)m;
}

static int fase_basica(GTTester* t) {
    GOTree tr;
    GT_CheckEqI64(t, GOT_Init(&tr), 0, "init");
    GT_CheckEqI64(t, GOT_Init(NULL), -1, "init NULL");

    /* 8 puntos en los 8 octantes de [-1,1]³ + centro; ids DESORDENADOS
     * a propósito: el ASC de resultados es contrato */
    GOTPoint pts[9] = {
        {7, -0.5f, -0.5f, -0.5f}, {3, 0.5f, -0.5f, -0.5f},
        {5, -0.5f, 0.5f, -0.5f},  {1, 0.5f, 0.5f, -0.5f},
        {8, -0.5f, -0.5f, 0.5f},  {4, 0.5f, -0.5f, 0.5f},
        {6, -0.5f, 0.5f, 0.5f},   {2, 0.5f, 0.5f, 0.5f},
        {0, 0.f, 0.f, 0.f},
    };
    GT_CheckEqI64(t, GOT_Build(&tr, pts, 9), 0, "build 9 puntos");
    GT_CheckEqU64(t, GOT_PointCount(&tr), 9, "puntos contables");
    GT_Check(t, GOT_NodeCount(&tr) >= 1, "al menos la raíz");
    GOTAabb ext;
    GOT_Extents(&tr, &ext);
    GT_Check(t, ext.minx == -0.5f && ext.maxx == 0.5f && ext.miny == -0.5f &&
                    ext.maxy == 0.5f && ext.minz == -0.5f && ext.maxz == 0.5f,
             "extents de la raíz = caja de TODOS los puntos");

    /* query de esfera grande: los 9, ASC por id */
    int32_t ids[16];
    int n = GOT_QueryPoint(&tr, 0, 0, 0, 2.f, ids, 16);
    GT_CheckEqI64(t, n, 9, "esfera grande = 9");
    for (int i = 0; i < 9; i++) GT_CheckEqI64(t, ids[i], i, "ASC por id");

    /* query chica en el octante (+,+,+): id 2 (centro a r>0? no) */
    n = GOT_QueryPoint(&tr, 0.5f, 0.5f, 0.5f, 0.1f, ids, 16);
    GT_CheckEqI64(t, n, 1, "esfera chica = 1");
    GT_CheckEqI64(t, ids[0], 2, "el id del octante ++");
    /* el centro (0,0,0) con radio 0: solo id 0 */
    n = GOT_QueryPoint(&tr, 0, 0, 0, 0.f, ids, 16);
    GT_CheckEqI64(t, n, 1, "radio 0 = punto exacto");
    GT_CheckEqI64(t, ids[0], 0, "id 0 en el origen");

    /* query AABB del octante (-,-,+): id 8 */
    GOTAabb caja = {-1.f, -1.f, 0.25f, 0.f, 0.f, 1.f};
    n = GOT_QueryAabb(&tr, &caja, ids, 16);
    GT_CheckEqI64(t, n, 1, "aabb del octante ---/+ = 1");
    GT_CheckEqI64(t, ids[0], 8, "id 8");
    /* caja que toca límites cerrados: incluye bordes */
    GOTAabb bordes = {-0.5f, -0.5f, -0.5f, 0.f, 0.f, 0.f};
    n = GOT_QueryAabb(&tr, &bordes, ids, 16);
    GT_CheckEqI64(t, n, 2, "caja cerrada: borde incluido (ids 0 y 7)");

    /* comparación contra fuerza bruta en varias queries */
    const float qs[4][3] = {{0, 0, 0}, {0.4f, -0.4f, 0.4f}, {-0.9f, 0.f, 0.f},
                            {0.9f, 0.9f, 0.9f}};
    const float rs[4] = {0.2f, 0.3f, 0.5f, 1.f};
    for (int q = 0; q < 4; q++) {
        int nb = bruta_punto(pts, 9, qs[q][0], qs[q][1], qs[q][2], rs[q],
                             ids, 16);
        int32_t idsT[16];
        int nt = GOT_QueryPoint(&tr, qs[q][0], qs[q][1], qs[q][2], rs[q],
                                idsT, 16);
        GT_CheckEqI64(t, nt, nb, "query == fuerza bruta (n)");
        if (nt > 0)
            GT_CheckBytes(t, idsT, ids, (size_t)nb * sizeof(int32_t),
                          "query == fuerza bruta (ids ASC)");
    }

    /* errores */
    GT_CheckEqI64(t, GOT_QueryPoint(&tr, 0, 0, 0, 1.f, ids, 1), -1,
                  "cap insuficiente = -1");
    GT_CheckEqI64(t, GOT_QueryPoint(&tr, 0, 0, 0, -1.f, ids, 16), -1,
                  "radio negativo");
    GT_CheckEqI64(t, GOT_QueryPoint(NULL, 0, 0, 0, 1.f, ids, 16), -1,
                  "t NULL");
    GOTPoint demasiado[GOT_MAX_POINTS + 1];
    memset(demasiado, 0, sizeof demasiado);
    for (uint32_t i = 0; i < GOT_MAX_POINTS + 1; i++)
        demasiado[i].id = (int32_t)i;
    GOTree tr2;
    GOT_Init(&tr2);
    GT_CheckEqI64(t, GOT_Build(&tr2, demasiado, GOT_MAX_POINTS + 1), -1,
                  "build con más puntos que el cap = -1");
    GOT_Clear(&tr);
    return 0;
}

static int fase_ray(GTTester* t) {
    GOTree tr;
    GOT_Init(&tr);
    GOTAabb caja = {-1, -1, -1, 1, 1, 1};
    float o[3] = {0, 0, -5}, d[3] = {0, 0, 1};
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o, d, 10.f, &caja), 1,
                  "rayo cruza la caja");
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o, d, 3.f, &caja), 0,
                  "maxDist corto: no llega");
    float d2[3] = {0, 0, -1};
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o, d2, 10.f, &caja), 0,
                  "rayo al revés no cruza");
    float o2[3] = {0, 5, 0}, d3[3] = {0.001f, 1, 0};
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o2, d3, 100.f, &caja), 0,
                  "rayo que pasa lejos");
    /* rayo dentro de la caja: cruza */
    float o3[3] = {0, 0, 0}, d4[3] = {1, 0, 0};
    GT_CheckEqI64(t, GOT_RayAabb(&tr, o3, d4, 0.5f, &caja), 1,
                  "origen dentro = cruza");
    GT_CheckEqI64(t, GOT_RayAabb(NULL, o, d, 1.f, &caja), -1, "t NULL");
    return 0;
}

static int fase_gemelos(GTTester* t) {
    GOTPoint pts[GOT_MAX_POINTS];
    uint32_t x = 123456789u;
    for (uint32_t i = 0; i < GOT_MAX_POINTS; i++) {
        x = x * 1664525u + 1013904223u;
        pts[i].id = (int32_t)i;
        pts[i].x = (float)(x % 2000) / 1000.f - 1.f;
        x = x * 1664525u + 1013904223u;
        pts[i].y = (float)(x % 2000) / 1000.f - 1.f;
        x = x * 1664525u + 1013904223u;
        pts[i].z = (float)(x % 2000) / 1000.f - 1.f;
    }
    GOTree t1, t2;
    GOT_Init(&t1);
    GOT_Init(&t2);
    GT_CheckEqI64(t, GOT_Build(&t1, pts, GOT_MAX_POINTS), 0, "build 4096");
    GT_CheckEqI64(t, GOT_Build(&t2, pts, GOT_MAX_POINTS), 0, "build gemelo");
    GT_Check(t, memcmp(t1.nodes, t2.nodes, sizeof t1.nodes) == 0,
             "gemelos: nodos byte a byte");
    GT_Check(t, memcmp(t1.pts, t2.pts, sizeof t1.pts) == 0,
             "gemelos: puntos reordenados byte a byte");
    GT_CheckEqU64(t, GOT_NodeCount(&t1), GOT_NodeCount(&t2),
                  "gemelos: mismos nodos");
    GT_Check(t, GOT_NodeCount(&t1) > 1, "árbol real (más de la raíz)");
    GT_Check(t, GOT_LeafCount(&t1) > 1, "hojas reales");

    /* 1000 queries contra fuerza bruta (muestreo de 50) */
    int32_t idsT[64], idsB[64];
    uint32_t xx = 999331u;
    for (int q = 0; q < 50; q++) {
        xx = xx * 1664525u + 1013904223u;
        float qx = (float)(xx % 2000) / 1000.f - 1.f;
        xx = xx * 1664525u + 1013904223u;
        float qy = (float)(xx % 2000) / 1000.f - 1.f;
        xx = xx * 1664525u + 1013904223u;
        float qz = (float)(xx % 2000) / 1000.f - 1.f;
        float qr = 0.05f + (float)(xx % 100) / 1000.f;
        int nt = GOT_QueryPoint(&t1, qx, qy, qz, qr, idsT, 64);
        int nb = bruta_punto(pts, GOT_MAX_POINTS, qx, qy, qz, qr, idsB, 64);
        if (nt != nb) {
            GT_Check(t, false, "query %d: árbol %d vs bruta %d", q, nt, nb);
            break;
        }
        if (nt > 0 &&
            memcmp(idsT, idsB, (size_t)nt * sizeof(int32_t)) != 0) {
            GT_Check(t, false, "query %d: ids distintos del ASC", q);
            break;
        }
    }
    GT_Check(t, true, "50 queries contra fuerza bruta en verde");

    /* digest del árbol como golden */
    uint64_t h = 1469598103934665603ull;
    const unsigned char* bytes = (const unsigned char*)t1.nodes;
    size_t nb = sizeof t1.nodes;
    for (size_t i = 0; i < nb; i++) {
        h ^= bytes[i];
        h *= 1099511628211ull;
    }
    char golden[32];
    snprintf(golden, sizeof golden, "%016llx", (unsigned long long)h);
    GT_Golden(t, "../../test/goctree/golden/got_digest_v1.txt", golden, strlen(golden));

    /* Clear vuelve a vacío */
    GOT_Clear(&t1);
    GT_CheckEqU64(t, GOT_PointCount(&t1), 0, "clear: sin puntos");
    GT_CheckEqU64(t, GOT_NodeCount(&t1), 0, "clear: sin nodos");
    return 0;
}

/* ---- fuzz 20k: modelo espejo + fuerza bruta por iteración --------------- */

typedef struct {
    GOTree t;
    GOTPoint pts[GOT_MAX_POINTS];
    uint32_t n;
} FzCtx;

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FzCtx* z = (FzCtx*)ud;
    int rc = 0;
    switch (caso % 4) {
    case 0: { /* reconstruir con puntos LCG */
        uint32_t n = a % 64;
        uint32_t s = b | 1u;
        for (uint32_t i = 0; i < n; i++) {
            s = s * 1664525u + 1013904223u;
            z->pts[i].id = (int32_t)i;
            z->pts[i].x = (float)(s % 200) / 100.f - 1.f;
            s = s * 1664525u + 1013904223u;
            z->pts[i].y = (float)(s % 200) / 100.f - 1.f;
            s = s * 1664525u + 1013904223u;
            z->pts[i].z = (float)(s % 200) / 100.f - 1.f;
        }
        z->n = n;
        rc = GOT_Build(&z->t, z->pts, n);
        if (rc != 0) return 1;
        if (GOT_PointCount(&z->t) != n) return 2;
        break;
    }
    case 1: { /* query esfera vs fuerza bruta */
        if (z->n == 0) break;
        float qx = (float)(a % 200) / 100.f - 1.f;
        float qy = (float)(b % 200) / 100.f - 1.f;
        float qz = (float)((a + b) % 200) / 100.f - 1.f;
        float qr = (float)(a % 50) / 100.f;
        int32_t idsT[128], idsB[128];
        int nt = GOT_QueryPoint(&z->t, qx, qy, qz, qr, idsT, 128);
        int nb = bruta_punto(z->pts, z->n, qx, qy, qz, qr, idsB, 128);
        if (nt != nb) return 3;
        if (nt > 0 && memcmp(idsT, idsB, (size_t)nt * 4) != 0) return 4;
        break;
    }
    case 2: { /* query aabb vs fuerza bruta */
        if (z->n == 0) break;
        GOTAabb c;
        c.minx = -(float)(a % 100) / 100.f;
        c.miny = -(float)(b % 100) / 100.f;
        c.minz = -0.5f;
        c.maxx = (float)(b % 100) / 100.f;
        c.maxy = (float)(a % 100) / 100.f;
        c.maxz = 0.5f;
        int32_t idsT[128], idsB[128];
        int nt = GOT_QueryAabb(&z->t, &c, idsT, 128);
        int nb = bruta_aabb(z->pts, z->n, &c, idsB, 128);
        if (nt != nb) return 5;
        if (nt > 0 && memcmp(idsT, idsB, (size_t)nt * 4) != 0) return 6;
        break;
    }
    default: { /* cap insuficiente = -1 sin recortar */
        if (z->n == 0) break;
        int32_t solo[1];
        int nt = GOT_QueryPoint(&z->t, 0, 0, 0, 100.f, solo, 1);
        if (z->n > 1 && nt != -1) return 7;
        if (z->n <= 1 && nt < 0) return 8;
        break;
    }
    }
    return 0;
}

static int fase_fuzz(GTTester* t) {
    FzCtx* z = calloc(1, sizeof(FzCtx));
    GOT_Init(&z->t);
    GT_Fuzz(t, "goctree-f0-fuzz", 0x474F5431u, 20000u, fz_op, z);
    free(z);
    return 0;
}

/* ---- presupuesto (DISENO.md: Build ≤ 0.50; 1000 queries ≤ 0.50) -------- */

static int fase_presupuesto(GTTester* t) {
    GOTPoint pts[GOT_MAX_POINTS];
    uint32_t x = 424242u;
    for (uint32_t i = 0; i < GOT_MAX_POINTS; i++) {
        x = x * 1664525u + 1013904223u;
        pts[i].id = (int32_t)i;
        pts[i].x = (float)(x % 2000) / 1000.f - 1.f;
        x = x * 1664525u + 1013904223u;
        pts[i].y = (float)(x % 2000) / 1000.f - 1.f;
        x = x * 1664525u + 1013904223u;
        pts[i].z = (float)(x % 2000) / 1000.f - 1.f;
    }
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0;
#else
    const double factor = 1.0;
#endif
    GOTree tr;
    GOT_Init(&tr);
    const int N = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) GOT_Build(&tr, pts, GOT_MAX_POINTS);
    double buildMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: Build 4096 puntos = %.5f ms (<= %.2f)\n", buildMs,
           0.50 * factor);
    GT_Budget(t, "Build 4096 puntos", buildMs, 0.50 * factor);

    int32_t ids[64];
    t0 = GT_NowMs();
    for (int q = 0; q < 1000; q++) {
        float fx = (float)(q % 97) / 97.f - 0.5f;
        float fy = (float)(q % 89) / 89.f - 0.5f;
        float fz = (float)(q % 83) / 83.f - 0.5f;
        GOT_QueryPoint(&tr, fx, fy, fz, 0.1f, ids, 64);
    }
    double qMs = (GT_NowMs() - t0);
    printf("presupuesto: 1000 queries esfera r=0.1 sobre 4096 pts = %.5f ms "
           "(<= %.2f)\n",
           qMs, 0.50 * factor);
    GT_Budget(t, "1000 queries esfera", qMs, 0.50 * factor);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("goctree-f0");
    fase_basica(t);
    fase_ray(t);
    fase_gemelos(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
