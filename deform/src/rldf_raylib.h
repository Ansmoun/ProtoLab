/* rldf_raylib.h — capa fina de DIBUJO de Deformacion (19).
 * El nucleo (rldf_core.c) deforma los vertices; esto solo los pinta.
 * Para mallas en rejilla (w*h, orden fila-por-fila): dibuja las lineas
 * de la malla siguiendo la altura deformada (modo "wireframe tecnico").
 */
#ifndef RLDF_RAYLIB_H
#define RLDF_RAYLIB_H

#include "rldf.h"
#include "raylib.h"

/* Dibuja una malla-rejilla (gridW x gridH, creada fila por fila) como
 * lineas 3D siguiendo los vertices deformados. */
static inline void RLDF_DrawGridLines3D(int meshId, int gridW, int gridH,
                                        Color col) {
    int count = 0;
    const float *v = RLDF_GetVertices(meshId, &count);
    if (!v) return;
    for (int y = 0; y < gridH; y++)
        for (int x = 0; x < gridW - 1; x++) {
            int i = y*gridW + x, j = i + 1;
            DrawLine3D((Vector3){v[i*3],v[i*3+1],v[i*3+2]},
                       (Vector3){v[j*3],v[j*3+1],v[j*3+2]}, col);
        }
    for (int x = 0; x < gridW; x++)
        for (int y = 0; y < gridH - 1; y++) {
            int i = y*gridW + x, j = i + gridW;
            DrawLine3D((Vector3){v[i*3],v[i*3+1],v[i*3+2]},
                       (Vector3){v[j*3],v[j*3+1],v[j*3+2]}, col);
        }
}

/* Marca de impacto: anillo en el punto (feedback del golpe). */
static inline void RLDF_DrawImpactMark(const float point[3], float radius,
                                       Color col) {
    Vector3 c = { point[0], point[1] + 0.01f, point[2] };
    DrawCircle3D(c, radius, (Vector3){1,0,0}, 90.0f, col);
}

#endif /* RLDF_RAYLIB_H */
