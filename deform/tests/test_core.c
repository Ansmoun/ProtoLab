/* test_core.c — oraculo de Deformacion (19): determinista, con numeros. */
#define _POSIX_C_SOURCE 199309L
#include "../src/rldf.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-48s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-48s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

#define GRID 32
static int makeGrid(float *out) {
    int n = 0;
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++) {
            out[n*3+0] = (x - GRID/2) * 0.1f;
            out[n*3+1] = (y - GRID/2) * 0.1f;
            out[n*3+2] = 0.0f;
            n++;
        }
    return n;
}

int main(void) {
    printf("== Deformacion (19): oraculo del nucleo ==\n");
    float grid[RLDF_MAX_VERTS][3];
    int n = makeGrid(&grid[0][0]);

    /* ---------- 1. metal: el impacto hunde ---------- */
    int idMetal;
    {
        RLDF_Init(1);
        RLDF_Material metal = RLDF_Metal();
        idMetal = RLDF_AddMesh(&grid[0][0], n, &metal);
        CHECK(idMetal >= 0, "add malla 1024 verts", "id=%d", idMetal);
        float p[3] = {0,0,0}, dir[3] = {0,0,-1};
        RLDF_Impact(idMetal, p, dir, 1.0f, 0.5f);
        float d0 = RLDF_MaxDisplacement(idMetal);
        CHECK(d0 > 0.15f && d0 < 0.6f, "metal: impacto hunde (stiffness 0.35)",
              "d=%.3f", d0);
    }

    /* ---------- 2. metal queda abollado / goma vuelve ---------- */
    {
        RLDF_Init(1);
        RLDF_Material metal = RLDF_Metal(), rubber = RLDF_Rubber();
        int im = RLDF_AddMesh(&grid[0][0], n, &metal);
        int ir = RLDF_AddMesh(&grid[0][0], n, &rubber);
        float p[3] = {0,0,0}, dir[3] = {0,0,-1};
        RLDF_Impact(im, p, dir, 1.0f, 0.5f);
        RLDF_Impact(ir, p, dir, 1.0f, 0.5f);
        float d0m = RLDF_MaxDisplacement(im);
        float d0r = RLDF_MaxDisplacement(ir);
        CHECK(d0r > d0m * 1.5f, "stiffness escala: goma se hunde mas que metal",
              "goma=%.3f metal=%.3f", d0r, d0m);
        for (int i = 0; i < 600; i++) RLDF_Tick(1.0f/60.0f);  /* 10 s */
        float d1m = RLDF_MaxDisplacement(im);
        float d1r = RLDF_MaxDisplacement(ir);
        CHECK(d1m > d0m * 0.5f, "metal: la abolladura QUEDA (plasticidad)",
              "d0=%.3f -> d10s=%.3f", d0m, d1m);
        CHECK(d1r < d0r * 0.1f, "goma: VUELVE (recuperacion elastica)",
              "d0=%.3f -> d10s=%.4f", d0r, d1r);
    }

    /* ---------- 3. falloff local: lejos, intacto ---------- */
    {
        RLDF_Init(1);
        RLDF_Material clay = RLDF_Clay();
        int id = RLDF_AddMesh(&grid[0][0], n, &clay);
        float p[3] = {0,0,0}, dir[3] = {0,0,-1};
        RLDF_Impact(id, p, dir, 1.0f, 0.5f);
        int cnt = 0;
        const float *v = RLDF_GetVertices(id, &cnt);
        /* vertice en la esquina (x=1.55,y=1.55): a >2 del impacto */
        int far = (GRID-1)*GRID + (GRID-1);
        CHECK(fabsf(v[far*3+2]) < 1e-6f, "falloff: vertice lejano intacto",
              "z=%.6f", v[far*3+2]);
        CHECK(fabsf(v[((GRID/2+2)*GRID + GRID/2)*3+2]) > 0.05f,
              "falloff: vertice cercano hundido",
              "z=%.3f", v[((GRID/2+2)*GRID + GRID/2)*3+2]);
        (void)cnt;
    }

    /* ---------- 4. determinismo ---------- */
    {
        float snapA[4], snapB[4];
        for (int run = 0; run < 2; run++) {
            RLDF_Init(7);
            RLDF_Material metal = RLDF_Metal();
            int id = RLDF_AddMesh(&grid[0][0], n, &metal);
            float p[3] = {0.1f,0.05f,0}, dir[3] = {0.1f,0.0f,-1};
            RLDF_Impact(id, p, dir, 0.7f, 0.6f);
            for (int i = 0; i < 120; i++) RLDF_Tick(1.0f/60.0f);
            float *dst = run ? snapB : snapA;
            int cnt = 0;
            const float *v = RLDF_GetVertices(id, &cnt);
            memcpy(dst, &v[100*3], 3*sizeof(float));
            memcpy(dst+3, &v[500*3], 1*sizeof(float));
            (void)cnt;
        }
        CHECK(memcmp(snapA, snapB, sizeof(snapA)) == 0,
              "determinismo: mismo impacto = mismos vertices", "");
    }

    /* ---------- 5. squash: conservacion de volumen ---------- */
    {
        RLDF_Init(1);
        RLDF_Material metal = RLDF_Metal();
        int id = RLDF_AddMesh(&grid[0][0], n, &metal);
        RLDF_Squash(id, 1, 0.5f);
        int cnt = 0;
        const float *v = RLDF_GetVertices(id, &cnt);
        /* vertice base (0.1, 0.1, 0): y*0.5, x*sqrt(2) */
        int idx = (GRID/2+1)*GRID + (GRID/2+1);
        float y = v[idx*3+1], x = v[idx*3+0];
        CHECK(fabsf(y - 0.05f) < 1e-5f, "squash Y 0.5: y se reduce a la mitad",
              "y=%.4f", y);
        CHECK(fabsf(x - 0.1f*1.41421356f) < 1e-4f, "squash: x se estira sqrt(2)",
              "x=%.4f", x);
        (void)cnt;
    }

    /* ---------- 6. presupuesto: impacto+tick 1024 verts <= 0.05 ms ---- */
    {
        RLDF_Init(1);
        RLDF_Material metal = RLDF_Metal();
        int id = RLDF_AddMesh(&grid[0][0], n, &metal);
        float p[3] = {0,0,0}, dir[3] = {0,0,-1};
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 2000; i++) {
            float px = ((i % 20) - 10) * 0.05f;
            p[0] = px;
            RLDF_Impact(id, p, dir, 0.5f, 0.4f);
            RLDF_Tick(1.0f/60.0f);
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = (t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6;
        double per = ms / 2000.0;
        CHECK(per <= 0.05, "presupuesto: impacto+Tick 1024 verts <= 0.05 ms",
              "%.5f ms", per);
        RLDF_SetQuality(0);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 2000; i++) {
            float px = ((i % 20) - 10) * 0.05f;
            p[0] = px;
            RLDF_Impact(id, p, dir, 0.5f, 0.4f);
            RLDF_Tick(1.0f/60.0f);
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms0 = (t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6;
        printf("  INFO calidad 0: %.5f ms\n", ms0/2000.0);
        CHECK(ms0 <= ms * 1.2f, "calidad 0 no cuesta mas que calidad 3",
              "q0=%.5f q3=%.5f", ms0/2000.0, per);
    }

    /* ---------- 7. independencia de framerate (recuperacion) ---------- */
    {
        float endFast, endSlow;
        for (int mode = 0; mode < 2; mode++) {
            RLDF_Init(1);
            RLDF_Material rubber = RLDF_Rubber();
            int id = RLDF_AddMesh(&grid[0][0], n, &rubber);
            float p[3] = {0,0,0}, dir[3] = {0,0,-1};
            RLDF_Impact(id, p, dir, 1.0f, 0.5f);
            if (mode == 0) { for (int i = 0; i < 60; i++) RLDF_Tick(1.0f/60.0f); }
            else           { for (int i = 0; i < 6; i++)  RLDF_Tick(10.0f/60.0f); }
            int cnt = 0;
            const float *v = RLDF_GetVertices(id, &cnt);
            float d = fabsf(v[510*3+2]);
            if (mode == 0) endFast = d; else endSlow = d;
            (void)cnt;
        }
        CHECK(fabsf(endFast - endSlow) < 0.02f,
              "recuperacion independiente del framerate",
              "60xdt=1/60: %.4f vs 6xdt=10/60: %.4f", endFast, endSlow);
    }

    /* ---------- 8. limites ---------- */
    {
        RLDF_Init(1);
        RLDF_Material metal = RLDF_Metal();
        float big[RLDF_MAX_VERTS+8][3];
        CHECK(RLDF_AddMesh(&big[0][0], RLDF_MAX_VERTS + 1, &metal) == -1,
              "rechaza malla > MAX_VERTS", "");
        int ids[RLDF_MAX_MESHES];
        int last = 0;
        for (int i = 0; i < RLDF_MAX_MESHES; i++)
            ids[i] = RLDF_AddMesh(&grid[0][0], 4, &metal);
        last = RLDF_AddMesh(&grid[0][0], 4, &metal);
        CHECK(last == -1 && ids[RLDF_MAX_MESHES-1] == RLDF_MAX_MESHES-1,
              "sin malloc: rechaza malla extra", "");
        CHECK(RLDF_GetVertices(RLDF_MAX_MESHES+3, 0) == 0,
              "GetVertices id fuera de rango seguro", "");
        RLDF_Impact(RLDF_MAX_MESHES+3, (float[3]){0,0,0}, (float[3]){0,0,-1}, 1, 1);
        RLDF_Squash(RLDF_MAX_MESHES+3, 0, 0.5f);
        RLDF_Tick(1.0f/60.0f);
        CHECK(1, "impacto/squash/tick fuera de rango no crashean", "");
        RLDF_Shutdown();
        RLDF_Tick(1.0f/60.0f);
        RLDF_MaxDisplacement(0);
        CHECK(1, "shutdown: Tick/consulta post-shutdown no crashean", "");
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
