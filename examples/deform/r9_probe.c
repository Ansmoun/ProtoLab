/* probe R9: sprite (plano) wobble determinista — WAVE con fase por frame,
 * misma secuencia de dt -> mismos vertices x2 (memcmp). API publica. */
#include "../../modules/deform/src/rldf.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
int main(void) {
    enum { N = 8 };                 /* 8x8 verts */
    float base[N * N * 3];
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            int i = (y * N + x) * 3;
            base[i] = (float)x; base[i + 1] = (float)y; base[i + 2] = 0.0f;
        }
    RLDF_Material mat = RLDF_Rubber();
    float outA[N * N * 3], outB[N * N * 3];
    for (int rep = 0; rep < 2; rep++) {
        RLDF_Init(7u);
        int m = RLDF_AddMesh(base, N * N, &mat);
        if (m < 0) { printf("R9 FALLO: sin malla\n"); return 1; }
        RLDF_OpCfg wave = { RLDF_OP_WAVE, 0, 0.35f, 1.3f, 0.0f };
        RLDF_SetOperator(m, &wave);
        const float DT = 1.0f / 60.0f;
        for (int f = 0; f < 120; f++) {
            wave.phase = 2.0f * f * DT;        /* fase determinista */
            RLDF_SetOperator(m, &wave);
            const float *v = RLDF_GetVertices(m, &(int){0});
            float *out = rep ? outB : outA;
            memcpy(out, v, sizeof outA);       /* vertices vivos */
        }
        RLDF_Shutdown();
    }
    if (memcmp(outA, outB, sizeof outA) == 0) {
        /* wobble visible: la onda despeja vertices del reposo */
        /* (tras el Shutdown de la rep 2 el mesh ya no vive: medimos en rep A
         * re-levantando una tercera corrida idéntica y consultando el módulo) */
        RLDF_Init(7u);
        int m = RLDF_AddMesh(base, N * N, &mat);
        RLDF_OpCfg wave = { RLDF_OP_WAVE, 0, 0.35f, 1.3f, 0.0f };
        const float DT = 1.0f / 60.0f;
        for (int f = 0; f < 120; f++) {
            wave.phase = 2.0f * f * DT;
            RLDF_SetOperator(m, &wave);
        }
        float disp = RLDF_MaxDisplacement(m);
        printf("R9 %s: wobble ×2 memcmp 0, desplazamiento máximo %.4f\n",
               disp > 0.05f ? "OK" : "DUDOSO", disp);
        return disp > 0.05f ? 0 : 1;
    }
    printf("R9 FALLO: corridas difieren\n");
    return 1;
}
