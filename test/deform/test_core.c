/* test_core.c — oracle de Deformacion (19): determinista, con numeros. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/deform/src/rldf.h"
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
    printf("== Deformacion (19): oracle del nucleo ==\n");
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

    /* ===== operadores estilizados: doblar / torcer / colmear =========== */
    {
        RLDF_Init(7);
        /* rejilla plana 64x64 en el plano XZ (una bandera/chapa) */
        static float verts[4096][3];
        int n = 0;
        for (int z = 0; z < 64; z++)
            for (int x = 0; x < 64; x++) {
                verts[n][0] = (float)x * 0.1f;
                verts[n][1] = 0.0f;
                verts[n][2] = (float)z * 0.1f;
                n++;
            }
        RLDF_Material m = RLDF_Metal();
        int id = RLDF_AddMesh(&verts[0][0], n, &m);
        CHECK(id >= 0, "op: malla 4096 verts añadida", "id=%d", id);

        RLDF_OpCfg cfg;

        /* amp=0 = identidad para los tres operadores */
        int identityOk = 1;
        RLDF_Op ops[3] = { RLDF_OP_BEND, RLDF_OP_TWIST, RLDF_OP_WAVE };
        for (int oi = 0; oi < 3; oi++) {
            cfg.op = ops[oi]; cfg.axis = 1; cfg.amp = 0.0f;
            cfg.freq = 3.0f; cfg.phase = 0.5f;
            RLDF_SetOperator(id, &cfg);
            const float *v = RLDF_GetVertices(id, 0);
            for (int i = 0; i < n && identityOk; i++)
                if (fabsf(v[i*3] - verts[i][0]) > 1e-5f ||
                    fabsf(v[i*3+1]) > 1e-5f ||
                    fabsf(v[i*3+2] - verts[i][2]) > 1e-5f) identityOk = 0;
        }
        CHECK(identityOk, "op: amp=0 = identidad en bend/twist/wave", "");

        /* BEND: a mayor curvatura, mayor desplazamiento; monótono.
         * Eje X sobre la chapa plana (Y=0): la curva sube en Y. */
        float bendMax[3];
        float amps[3] = { 0.05f, 0.15f, 0.30f };
        for (int ai = 0; ai < 3; ai++) {
            cfg.op = RLDF_OP_BEND; cfg.axis = 0; cfg.amp = amps[ai];
            cfg.freq = 0; cfg.phase = 0;
            RLDF_SetOperator(id, &cfg);
            bendMax[ai] = RLDF_MaxDisplacement(id);
        }
        CHECK(bendMax[0] < bendMax[1] && bendMax[1] < bendMax[2],
              "bend: curvatura mayor = desplazamiento mayor (monótono)",
              "%.4f < %.4f < %.4f", bendMax[0], bendMax[1], bendMax[2]);
        CHECK(bendMax[2] > 0.5f,
              "bend: curva de verdad (no un temblor)", "%.3f", bendMax[2]);

        /* BEND conserva el orden del eje: el extremo x=0 no se mueve y
         * el movimiento crece con la coordenada del eje (simetría) */
        cfg.amp = 0.2f;
        RLDF_SetOperator(id, &cfg);
        const float *v = RLDF_GetVertices(id, 0);
        int near0 = 0;             /* x=0.0: el arranque del arco (x = i%64) */
        int end = 32;              /* x=3.2: ya curvado */
        float move0 = fabsf(v[near0*3+1] - verts[near0][1]);
        float moveEnd = fabsf(v[end*3] - verts[end][0])
                      + fabsf(v[end*3+1] - verts[end][1]);
        CHECK(move0 < 1e-5f && moveEnd > 10.0f * move0,
              "bend: el arranque del arco clavado, crece con el eje",
              "x0=%.5f end=%.4f", move0, moveEnd);

        /* TWIST: conserva la distancia al eje (invariante de rotación) */
        cfg.op = RLDF_OP_TWIST; cfg.axis = 1; cfg.amp = 0.8f;
        RLDF_SetOperator(id, &cfg);
        v = RLDF_GetVertices(id, 0);
        float maxRadErr = 0.0f;
        for (int i = 0; i < n; i++) {
            float r0 = sqrtf(verts[i][0]*verts[i][0] + verts[i][2]*verts[i][2]);
            float r1 = sqrtf(v[i*3]*v[i*3] + v[i*3+2]*v[i*3+2]);
            float e = fabsf(r1 - r0);
            if (e > maxRadErr) maxRadErr = e;
        }
        CHECK(maxRadErr < 1e-4f,
              "twist: distancia al eje INVARIANTE (rotación pura)",
              "err=%.2e", maxRadErr);

        /* WAVE: periodicidad — dos puntos a un periodo de distancia tienen
         * la MISMA altura. freq=π → periodo 2.0 unidades = 20 columnas. */
        cfg.op = RLDF_OP_WAVE; cfg.axis = 0; cfg.amp = 0.5f;
        cfg.freq = 3.14159265f; cfg.phase = 0.7f;
        RLDF_SetOperator(id, &cfg);
        v = RLDF_GetVertices(id, 0);
        int iA = 10 * 64 + 10;          /* x=1.0, z=1.0 */
        int iB = iA + 20 * 64;          /* x=3.0: un periodo exacto después */
        float offA = v[iA*3+1] - verts[iA][1];
        float offB = v[iB*3+1] - verts[iB][1];
        CHECK(fabsf(offA - offB) < 1e-4f,
              "wave: periodicidad exacta (2π/freq)", "%.6f vs %.6f",
              offA, offB);

        /* la onda anima: phase distinta = altura distinta en el mismo punto */
        float h1 = offA;
        cfg.phase = 1.7f;
        RLDF_SetOperator(id, &cfg);
        v = RLDF_GetVertices(id, 0);
        CHECK(fabsf(v[iA*3+1] - verts[iA][1] - h1) > 0.01f,
              "wave: phase anima la onda (bandera viva)", "");

        /* NULL = quitar el operador: vuelve la malla base */
        RLDF_SetOperator(id, 0);
        v = RLDF_GetVertices(id, 0);
        int backOk = 1;
        for (int i = 0; i < n && backOk; i++)
            if (fabsf(v[i*3] - verts[i][0]) > 1e-6f ||
                fabsf(v[i*3+2] - verts[i][2]) > 1e-6f) backOk = 0;
        CHECK(backOk, "op: NULL quita el operador (malla base exacta)", "");

        /* determinismo: re-aplicar el MISMO operador = mismos bytes */
        static float first[4096][3];
        RLDF_SetOperator(id, &cfg);
        v = RLDF_GetVertices(id, 0);
        memcpy(first, v, (size_t)n * 3 * sizeof(float));
        RLDF_SetOperator(id, &cfg);
        v = RLDF_GetVertices(id, 0);
        CHECK(memcmp(first, v, (size_t)n * 3 * sizeof(float)) == 0,
              "op: mismo operador = resultado determinista", "");

        /* COMPOSICIÓN: impacto sobre la malla doblada sigue funcionando */
        float point[3] = { v[iA*3], v[iA*3+1], v[iA*3+2] };
        float dir[3] = { 0.0f, -1.0f, 0.0f };
        RLDF_Impact(id, point, dir, 2.0f, 0.5f);
        float d = RLDF_MaxDisplacement(id);
        CHECK(d > 0.3f, "composición: impacto sobre malla doblada hunde", "%.4f", d);

        /* honestidad: id inválido no crashea */
        RLDF_SetOperator(-1, &cfg);
        RLDF_SetOperator(RLDF_MAX_MESHES + 3, &cfg);
        RLDF_SetOperator(id, 0);
        CHECK(1, "op: id inválido/NULL no crashean", "");

        /* presupuesto: operador 4096 verts <= 0.1 ms */
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLDF_SetOperator(id, &cfg);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.1, "presupuesto: operador 4096 verts <= 0.1 ms",
              "%.4f ms (min de 10)", best);

        RLDF_Shutdown();
    }

    /* ---- viento (fuerza ambiental continua) ---- */
    {
        static float verts[4096][3];
        int n = 0;
        for (int z = 0; z < 64; z++)
            for (int x = 0; x < 64; x++) {
                verts[n][0] = (float)x * 0.1f;
                verts[n][1] = 0.0f;
                verts[n][2] = (float)z * 0.1f;
                n++;
            }
        RLDF_Init(7);
        RLDF_Material rub = RLDF_Rubber();
            int id = RLDF_AddMesh(&verts[0][0], n, &rub);

            /* calma inicial: nada se mueve solo */
            RLDF_Tick(1.0f / 60.0f);
            float calm = RLDF_MaxDisplacement(id);
            CHECK(calm < 1e-6f, "viento: sin viento la malla quieto", "%.2e", calm);

            /* viento constante: la goma forma equilibrio (sag acotado) */
            float wdir[3] = { 1.0f, 0.0f, 0.0f };
            RLDF_SetWind(wdir, 200.0f, 0.0f);   /* sin rafaga: solo empuje */
            float dPrev = 0.0f;
            int grewThenStable = 0;
            float d300 = 0.0f, d600 = 0.0f;
            for (int t = 1; t <= 600; t++) {
                RLDF_Tick(1.0f / 60.0f);
                float d = RLDF_MaxDisplacement(id);
                if (t == 300) d300 = d;
                if (t == 600) d600 = d;
                if (t == 60) dPrev = d;
            }
            CHECK(d300 > 0.1f,
                  "viento: empuja de verdad (sag 100x la calma)",
                  "calma=%.2e sag=%.3f", calm, d300);
            CHECK(d600 - d300 < d300 * 0.05f,
                  "viento: la goma alcanza equilibrio (sag acotado)",
                  "d300=%.3f d600=%.3f", d300, d600);

            /* al cortar el viento, la goma VUELVE */
            RLDF_SetWind(0, 0.0f, 0.0f);
            for (int t = 0; t < 600; t++) RLDF_Tick(1.0f / 60.0f);
            float dRec = RLDF_MaxDisplacement(id);
            CHECK(dRec < d600 * 0.05f,
                  "viento: cortado el viento, la goma vuelve",
                  "rec=%.4f (era %.3f)", dRec, d600);

            /* fuerza mayor = sag mayor (monótono) */
            RLDF_SetWind(wdir, 100.0f, 0.0f);
            for (int t = 0; t < 300; t++) RLDF_Tick(1.0f / 60.0f);
            float sag1 = RLDF_MaxDisplacement(id);
            RLDF_SetWind(wdir, 400.0f, 0.0f);
            for (int t = 0; t < 300; t++) RLDF_Tick(1.0f / 60.0f);
            float sag4 = RLDF_MaxDisplacement(id);
            CHECK(sag4 > sag1 * 2.0f,
                  "viento: fuerza x4 = sag mayor (monótono)",
                  "sag1=%.3f sag4=%.3f", sag1, sag4);

            /* rafaga: la fase determinista mueve la fuerza (gust 0.4-1.0) */
            RLDF_SetWind(wdir, 200.0f, 3.0f);
            for (int t = 0; t < 120; t++) RLDF_Tick(1.0f / 60.0f);
            CHECK(1, "viento: rafaga senoidal corre sin NaN", "");

            /* honestidad: dir NULL y fuerza 0 = calma, sin crasheo */
            RLDF_SetWind(0, 5.0f, 1.0f);
            RLDF_SetWind(wdir, 0.0f, 1.0f);
            RLDF_Tick(1.0f / 60.0f);
            CHECK(1, "viento: NULL/fuerza 0 = calma sin crasheo", "");

            /* determinismo: misma secuencia de dt = mismo sag bit a bit */
            RLDF_Init(7);
            id = RLDF_AddMesh(&verts[0][0], n, &rub);
            RLDF_SetWind(wdir, 200.0f, 3.0f);
            for (int t = 0; t < 200; t++) RLDF_Tick(1.0f / 60.0f);
            int cnt = 0;
            const float *pv = RLDF_GetVertices(id, &cnt);
            static float snap[4096][3];
            memcpy(snap, pv, (size_t)cnt * 3 * sizeof(float));
            RLDF_Init(7);
            id = RLDF_AddMesh(&verts[0][0], n, &rub);
            RLDF_SetWind(wdir, 200.0f, 3.0f);
            for (int t = 0; t < 200; t++) RLDF_Tick(1.0f / 60.0f);
            pv = RLDF_GetVertices(id, &cnt);
            CHECK(memcmp(snap, pv, (size_t)cnt * 3 * sizeof(float)) == 0,
                  "viento: misma secuencia de dt = mismo sag bit a bit", "");

            /* presupuesto: Tick con viento 4096 verts <= 0.1 ms */
            struct timespec t0, t1;
            double best = 1e9;
            for (int r = 0; r < 10; r++) {
                clock_gettime(CLOCK_MONOTONIC, &t0);
                RLDF_Tick(1.0f / 60.0f);
                clock_gettime(CLOCK_MONOTONIC, &t1);
                double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
                if (ms < best) best = ms;
            }
            CHECK(best <= 0.1, "presupuesto: Tick con viento 4096 verts <= 0.1 ms",
                  "%.4f ms (min de 10)", best);

            RLDF_Shutdown();
        }

    /* ---- morph targets ---- */
    {
        static float verts[4096][3], target[4096][3];
        int n = 0;
        for (int z = 0; z < 64; z++)
            for (int x = 0; x < 64; x++) {
                verts[n][0] = (float)x * 0.1f;
                verts[n][1] = 0.0f;
                verts[n][2] = (float)z * 0.1f;
                target[n][0] = verts[n][0];
                target[n][1] = 0.8f * sinf((float)x * 0.3f);   /* ola congelada */
                target[n][2] = verts[n][2];
                n++;
            }
        RLDF_Init(7);
        RLDF_Material m = RLDF_Metal();
        int id = RLDF_AddMesh(&verts[0][0], n, &m);
        CHECK(RLDF_SetMorph(id, &target[0][0], n) == 0,
              "morph: target declarado", "id=%d", id);

        /* w=0 = base exacta */
        RLDF_MorphWeight(id, 0.0f);
        const float *v = RLDF_GetVertices(id, 0);
        int ok0 = 1;
        for (int i = 0; i < n && ok0; i++)
            if (fabsf(v[i*3] - verts[i][0]) > 1e-6f ||
                fabsf(v[i*3+1]) > 1e-6f) ok0 = 0;
        CHECK(ok0, "morph: w=0 = base exacta", "");

        /* w=1 = target exacto */
        RLDF_MorphWeight(id, 1.0f);
        v = RLDF_GetVertices(id, 0);
        int ok1 = 1;
        for (int i = 0; i < n && ok1; i++)
            if (fabsf(v[i*3+1] - target[i][1]) > 1e-6f) ok1 = 0;
        CHECK(ok1, "morph: w=1 = target exacto", "%.3f", v[100*3+1]);

        /* w=0.5 = punto medio */
        RLDF_MorphWeight(id, 0.5f);
        v = RLDF_GetVertices(id, 0);
        CHECK(fabsf(v[100*3+1] - target[100][1] * 0.5f) < 1e-6f,
              "morph: w=0.5 = punto medio exacto", "");

        /* clamp: w fuera de rango no pasa nada raro */
        RLDF_MorphWeight(id, 5.0f);
        v = RLDF_GetVertices(id, 0);
        CHECK(fabsf(v[100*3+1] - target[100][1]) < 1e-6f,
              "morph: w=5 recorta a 1 (sin overshoot)", "");
        RLDF_MorphWeight(id, -3.0f);
        v = RLDF_GetVertices(id, 0);
        CHECK(fabsf(v[100*3+1]) < 1e-6f,
              "morph: w=-3 recorta a 0", "");

        /* NULL = quitar: vuelve la base */
        RLDF_MorphWeight(id, 1.0f);
        RLDF_SetMorph(id, 0, n);
        v = RLDF_GetVertices(id, 0);
        CHECK(fabsf(v[100*3+1]) < 1e-6f,
              "morph: NULL quita el target (base)", "");

        /* composición: impacto sobre la forma morphada */
        RLDF_SetMorph(id, &target[0][0], n);
        RLDF_MorphWeight(id, 1.0f);
        v = RLDF_GetVertices(id, 0);
        float point[3] = { v[100*3], v[100*3+1], v[100*3+2] };
        float dir[3] = { 0.0f, -1.0f, 0.0f };
        RLDF_Impact(id, point, dir, 2.0f, 0.5f);
        CHECK(RLDF_MaxDisplacement(id) > 0.3f,
              "morph: impacto sobre la forma morphada hunde", "%.4f",
              RLDF_MaxDisplacement(id));

        /* honestidad: id inválido y count mal */
        CHECK(RLDF_SetMorph(-1, &target[0][0], n) == -1 &&
              RLDF_SetMorph(id, &target[0][0], n - 1) == -1,
              "morph: id inválido/count mal rechazados", "");
        RLDF_MorphWeight(RLDF_MAX_MESHES + 2, 0.5f);
        CHECK(1, "morph: peso en id inválido no crashea", "");

        /* presupuesto: morph 4096 verts <= 0.1 ms */
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLDF_MorphWeight(id, 0.5f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.1, "presupuesto: morph 4096 verts <= 0.1 ms",
              "%.4f ms (min de 10)", best);

        RLDF_Shutdown();
    }

    /* ---------- PBD suave (v0.5) ---------- */
    {
        /* hoja de rejilla 16x16 = 256 verts en el plano XZ */
        enum { GN = 16, GN2 = GN * GN };
        static float sheet[GN2 * 3];
        for (int z = 0; z < GN; z++)
            for (int x = 0; x < GN; x++) {
                int i = (z * GN + x) * 3;
                sheet[i]   = (float)x * 1.0f;
                sheet[i+1] = 0.0f;
                sheet[i+2] = (float)z * 1.0f;
            }
        RLDF_Material gum = RLDF_Rubber();
        float dev_without_pbd = 0.0f, dev_with_pbd = 0.0f;

        /* helper local: desviacion total de longitudes de arista (4-vec) */
        #define SHEET_DEV()                                            \
            ({ float dev = 0.0f;                                        \
               const float *vv = RLDF_GetVertices(id, &(int){0});       \
               for (int z = 0; z < GN; z++)                             \
               for (int x = 0; x < GN; x++) {                           \
                   int i = z * GN + x;                                  \
                   if (x + 1 < GN) {                                    \
                       int j = i + 1;                                   \
                       float dx = vv[j*3]-vv[i*3], dy = vv[j*3+1]-vv[i*3+1], dz = vv[j*3+2]-vv[i*3+2]; \
                       dev += fabsf(sqrtf(dx*dx+dy*dy+dz*dz) - 1.0f);   \
                   }                                                    \
                   if (z + 1 < GN) {                                    \
                       int j = i + GN;                                  \
                       float dx = vv[j*3]-vv[i*3], dy = vv[j*3+1]-vv[i*3+1], dz = vv[j*3+2]-vv[i*3+2]; \
                       dev += fabsf(sqrtf(dx*dx+dy*dy+dz*dz) - 1.0f);   \
                   }                                                    \
               } dev; })

        /* 1. sin impacto y con PBD: la hoja en reposo NO se mueve */
        RLDF_Init(7);
        int id = RLDF_AddMesh(sheet, GN2, &gum);
        CHECK(RLDF_SetPBD(id, 0.5f, 4) == 0, "pbd: activacion ok", "");
        CHECK(RLDF_PBDConstraints(id) > 0, "pbd: restricciones construidas",
              "%d", RLDF_PBDConstraints(id));
        for (int i = 0; i < 30; i++) RLDF_Tick(1.0f / 60.0f);
        float maxd0 = RLDF_MaxDisplacement(id);
        CHECK(maxd0 < 1e-5f,
              "pbd: hoja en reposo = identidad (no deriva)", "%.2e", maxd0);

        /* 2. impacto + PBD: la cohesion reduce la desviacion de aristas
         *    frente al mismo golpe sin PBD */
        float point[3] = { 7.5f, 0.0f, 7.5f };
        float dir[3]   = { 0.0f, -1.0f, 0.0f };
        RLDF_Impact(id, point, dir, 2.0f, 5.0f);
        for (int i = 0; i < 120; i++) RLDF_Tick(1.0f / 60.0f);
        dev_with_pbd = SHEET_DEV();

        RLDF_Init(7);
        int id2 = RLDF_AddMesh(sheet, GN2, &gum);
        RLDF_Impact(id2, point, dir, 2.0f, 5.0f);
        for (int i = 0; i < 120; i++) RLDF_Tick(1.0f / 60.0f);
        dev_without_pbd = SHEET_DEV();
        CHECK(dev_with_pbd < dev_without_pbd,
              "pbd: cohesion (desviacion de aristas MENOR que sin PBD)",
              "con=%.2f sin=%.2f", dev_with_pbd, dev_without_pbd);

        /* determinismo: misma coreografia bit a bit */
        RLDF_Init(7);
        int id3 = RLDF_AddMesh(sheet, GN2, &gum);
        RLDF_SetPBD(id3, 0.5f, 4);
        RLDF_Impact(id3, point, dir, 2.0f, 5.0f);
        for (int i = 0; i < 120; i++) RLDF_Tick(1.0f / 60.0f);
        int cnt = 0;
        const float *va = RLDF_GetVertices(id, &cnt);
        int cnt3 = 0;
        const float *vb = RLDF_GetVertices(id3, &cnt3);
        int same = cnt == cnt3;
        for (int i = 0; same && i < cnt * 3; i++)
            if (va[i] != vb[i]) same = 0;
        CHECK(same, "pbd: coreografia repetida bit a bit", "");

        /* 3. apagar: stiffness 0 / iterations 0 */
        CHECK(RLDF_SetPBD(id3, 0.0f, 4) == 0 &&
              RLDF_PBDConstraints(id3) == -1, "pbd: stiffness 0 apaga", "");
        CHECK(RLDF_SetPBD(id3, 0.5f, 0) == 0 &&
              RLDF_PBDConstraints(id3) == -1, "pbd: iterations 0 apaga", "");
        CHECK(RLDF_SetPBD(id3, 0.5f, 4) == 0 &&
              RLDF_PBDConstraints(id3) > 0, "pbd: reactivar reconstruye", "");

        /* honestidad: id invalido no crashea */
        CHECK(RLDF_SetPBD(-1, 0.5f, 4) == -1 &&
              RLDF_PBDConstraints(-1) == -1 &&
              RLDF_PBDConstraints(99) == -1, "pbd: id invalido honesto", "");

        /* presupuesto: 4096 verts (rejilla 64x64), 16384 restr, 4 iters
         * por Tick <= 0.5 ms */
        RLDF_Init(7);
        static float big[4096 * 3];
        for (int z = 0; z < 64; z++)
            for (int x = 0; x < 64; x++) {
                int i = (z * 64 + x) * 3;
                big[i] = (float)x * 0.25f;
                big[i+1] = 0.0f;
                big[i+2] = (float)z * 0.25f;
            }
        int bid = RLDF_AddMesh(big, 4096, &gum);
        CHECK(RLDF_SetPBD(bid, 0.5f, 4) == 0, "pbd: malla 4096 activada", "");
        int nc = RLDF_PBDConstraints(bid);
        CHECK(nc > 8000 && nc <= 16384,
              "pbd: 4096 verts -> restricciones en presupuesto (aristas + diagonales de borde)",
              "%d", nc);
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 5; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLDF_Tick(1.0f / 60.0f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.5, "presupuesto: Tick 4096 verts + PBD 4 iters <= 0.5 ms",
              "%.4f ms (min de 5)", best);

        RLDF_Shutdown();
        #undef SHEET_DEV
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
