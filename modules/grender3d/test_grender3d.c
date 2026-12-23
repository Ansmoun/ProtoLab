/* test_grender3d.c — Test unitario: init + mesh create + shutdown sin crash.
 *
 * Requiere DISPLAY válido (Xvfb :99 en sandbox) y entorno GL software.
 * Exit 0 = OK, exit 1 = fallo.
 *
 * Compilar (desde modules/grender3d/):
 *   make test
 * Ejecutar:
 *   make run_test
 */
#include <stdio.h>
#include <string.h>
#include "grender3d.h"

/* Cube mínimo: 8 verts + 36 indices (para test de mesh_create) */
static const float TEST_VERTS[] = {
    /* pos(3) + color(3) por vértice — 8 esquinas del cubo */
    -1,-1, 1,  1,0,0,   1,-1, 1,  1,0,0,   1, 1, 1,  1,0,0,  -1, 1, 1,  1,0,0,
    -1,-1,-1,  0,1,0,   1,-1,-1,  0,1,0,   1, 1,-1,  0,1,0,  -1, 1,-1,  0,1,0,
};
static const int TEST_INDICES[] = {
     0, 1, 2,  0, 2, 3,   4, 6, 5,  4, 7, 6,
     0, 4, 5,  0, 5, 1,   3, 2, 6,  3, 6, 7,
     0, 3, 7,  0, 7, 4,   1, 5, 6,  1, 6, 2,
};

int main(void)
{
    printf("=== test_grender3d ===\n");

    grender3d_context_t* ctx = grender3d_init(320, 240, "test_grender3d");
    if (!ctx) {
        printf("FALLO: grender3d_init returned NULL\n");
        return 1;
    }
    printf("1. init OK\n");

    grender3d_mesh_t* mesh = grender3d_mesh_create(ctx,
        TEST_VERTS, 8, TEST_INDICES, 36);
    if (!mesh) {
        printf("FALLO: grender3d_mesh_create returned NULL\n");
        grender3d_shutdown(ctx);
        return 1;
    }
    printf("2. mesh_create OK\n");

    /* Un frame completo para verificar el ciclo begin/draw/end */
    float identity[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
    grender3d_begin_frame(ctx);
    grender3d_draw_mesh(ctx, mesh, identity, identity, identity);
    grender3d_end_frame(ctx);
    printf("3. frame cycle OK\n");

    grender3d_mesh_destroy(ctx, mesh);
    printf("4. mesh_destroy OK\n");

    grender3d_shutdown(ctx);
    printf("5. shutdown OK\n");

    printf("=== test_grender3d: PASS ===\n");
    return 0;
}
