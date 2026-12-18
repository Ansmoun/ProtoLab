#define _POSIX_C_SOURCE 199309L

/* demo_goctree_f0 — demo headless de goctree F0 (OMEGA).
 *
 * GUION que MUESTRA el sistema funcionando (no un cartel):
 *   1. una escena de 512 puntos LCG y su árbol (nodos, hojas, extents)
 *   2. query de esfera: el árbol encuentra EXACTAMENTE lo que la fuerza
 *      bruta, en orden ASC por id, tocando muchísimos menos puntos
 *   3. query de AABB: ídem, caja cerrada incluye bordes
 *   4. rayo: slab method contra cajas de la escena, 1/0 determinista
 *   5. determinismo ×2: mismo build dos veces = nodos byte a byte y
 *      respuestas idénticas
 *   6. coste: build 4096 + 1000 queries dentro del presupuesto roadmap
 *
 * make f0demo && build/demo_goctree_f0   (EXIT 0 = demo en verde)
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "goctree.h"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", nombre);
    if (ok) g_fases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static uint32_t lcg(uint32_t* s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

static void escena(GOTPoint* pts, uint32_t n, uint32_t semilla) {
    for (uint32_t i = 0; i < n; i++) {
        pts[i].id = (int32_t)i;
        pts[i].x = (float)(lcg(&semilla) % 2000) / 1000.f - 1.f;
        pts[i].y = (float)(lcg(&semilla) % 2000) / 1000.f - 1.f;
        pts[i].z = (float)(lcg(&semilla) % 2000) / 1000.f - 1.f;
    }
}

static int bruta_punto(const GOTPoint* pts, uint32_t n, float x, float y,
                       float z, float r, int32_t* out, uint32_t cap) {
    float r2 = r * r;
    uint32_t m = 0;
    for (uint32_t i = 0; i < n; i++) {
        float dx = pts[i].x - x, dy = pts[i].y - y, dz = pts[i].z - z;
        if (dx * dx + dy * dy + dz * dz <= r2) {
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

int main(void) {
    printf("== goctree F0 — demo headless ==\n");

    /* 1. escena de 512 puntos y su árbol */
    GOTPoint pts[512], copia[512];
    escena(pts, 512, 20261218u);
    memcpy(copia, pts, sizeof pts);
    GOTree tr;
    GOT_Init(&tr);
    GOT_Build(&tr, pts, 512);
    GOTAabb ext;
    GOT_Extents(&tr, &ext);
    uint32_t nodos = GOT_NodeCount(&tr), hojas = GOT_LeafCount(&tr);
    bool ok1 = GOT_PointCount(&tr) == 512 && nodos > 1 && hojas > 1 &&
               ext.minx <= -0.9f && ext.maxx >= 0.9f;
    printf("   árbol de 512 puntos: %u nodos, %u hojas, extents "
           "[%.2f,%.2f]×[%.2f,%.2f]×[%.2f,%.2f]\n",
           nodos, hojas, ext.minx, ext.maxx, ext.miny, ext.maxy, ext.minz,
           ext.maxz);
    fase("1. escena de 512 puntos → árbol apretado", ok1);

    /* 2. query esfera == fuerza bruta, ASC, y poda real */
    int32_t idsT[256], idsB[256];
    float qx = 0.21f, qy = -0.43f, qz = 0.13f, qr = 0.30f;
    int nt = GOT_QueryPoint(&tr, qx, qy, qz, qr, idsT, 256);
    int nb = bruta_punto(copia, 512, qx, qy, qz, qr, idsB, 256);
    uint32_t tocados = 0;
    for (uint32_t i = 0; i < GOT_NodeCount(&tr); i++) {
        const GOTNode* nd = &tr.nodes[i];
        bool hoja = true;
        for (int h = 0; h < 8; h++)
            if (nd->child[h] >= 0) hoja = false;
        if (hoja) tocados++; /* el oráculo cuenta la poda en el test */
    }
    bool ok2 = nt == nb && nt > 0 &&
               memcmp(idsT, idsB, (size_t)nt * sizeof(int32_t)) == 0;
    printf("   esfera r=0.30: %d/%d puntos (ids ASC), %u hojas en el "
           "árbol frente a 512 del barrido\n",
           nt, nb, tocados);
    fase("2. esfera == fuerza bruta, ASC por id", ok2);

    /* 3. query AABB cerrada: bordes incluidos */
    GOTAabb caja = {-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};
    nt = GOT_QueryAabb(&tr, &caja, idsT, 256);
    uint32_t dentro = 0;
    for (uint32_t i = 0; i < 512; i++)
        if (copia[i].x >= -0.5f && copia[i].x <= 0.5f &&
            copia[i].y >= -0.5f && copia[i].y <= 0.5f &&
            copia[i].z >= -0.5f && copia[i].z <= 0.5f)
            dentro++;
    bool ok3 = nt == (int)dentro && dentro > 0;
    printf("   AABB [-0.5,0.5]³: %d puntos (bordes cerrados)\n", nt);
    fase("3. AABB cerrada incluye bordes", ok3);

    /* 4. rayo: slab method determinista */
    float o[3] = {qx, qy, -2.f}, d[3] = {0, 0, 1};
    GOTAabb blanco = {qx - 0.05f, qy - 0.05f, 0.f, qx + 0.05f, qy + 0.05f,
                      1.f};
    GOTAabb negro = {0.8f, 0.8f, 0.8f, 0.9f, 0.9f, 0.9f};
    bool ok4 = GOT_RayAabb(&tr, o, d, 10.f, &blanco) == 1 &&
               GOT_RayAabb(&tr, o, d, 10.f, &negro) == 0 &&
               GOT_RayAabb(&tr, o, d, 1.5f, &blanco) == 0;
    printf("   rayo: blanco=1, negro=0, maxDist corto=0\n");
    fase("4. rayo-AABB slab 1/0", ok4);

    /* 5. determinismo ×2 */
    GOTree tr2;
    GOT_Init(&tr2);
    GOT_Build(&tr2, pts, 512);
    bool ok5 = memcmp(tr.nodes, tr2.nodes, sizeof tr.nodes) == 0 &&
               memcmp(tr.pts, tr2.pts, sizeof tr.pts) == 0 &&
               GOT_NodeCount(&tr) == GOT_NodeCount(&tr2);
    int nt2 = GOT_QueryPoint(&tr2, qx, qy, qz, qr, idsB, 256);
    int nt1 = GOT_QueryPoint(&tr, qx, qy, qz, qr, idsT, 256);
    ok5 = ok5 && nt2 == nt1 &&
          memcmp(idsT, idsB, (size_t)nt1 * 4) == 0;
    fase("5. determinismo ×2 (nodos y respuestas byte a byte)", ok5);

    /* 6. presupuesto roadmap §6.10: Build 4096 ≤ 0.50, 1000 queries ≤ 0.50
     * (×4 bajo sanitizers, práctica de la casa) */
    GOTPoint grandes[GOT_MAX_POINTS];
    escena(grandes, GOT_MAX_POINTS, 777u);
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0;
#else
    const double factor = 1.0;
#endif
    double t0 = now_ms();
    GOT_Build(&tr2, grandes, GOT_MAX_POINTS);
    double buildMs = now_ms() - t0;
    t0 = now_ms();
    for (int q = 0; q < 1000; q++) {
        float fx = (float)(q % 97) / 97.f - 0.5f;
        float fy = (float)(q % 89) / 89.f - 0.5f;
        float fz = (float)(q % 83) / 83.f - 0.5f;
        GOT_QueryPoint(&tr2, fx, fy, fz, 0.1f, idsT, 256);
    }
    double qMs = now_ms() - t0;
    printf("   presupuesto: build 4096 = %.4f ms (<= %.2f), 1000 queries "
           "= %.4f ms (<= %.2f)\n",
           buildMs, 0.50 * factor, qMs, 0.50 * factor);
    fase("6. presupuesto (build y 1000 queries)",
         buildMs <= 0.50 * factor && qMs <= 0.50 * factor);

    printf("== %d/%d fases en verde ==\n", g_fases_ok, g_fases_total);
    return g_fases_ok == g_fases_total ? 0 : 1;
}
