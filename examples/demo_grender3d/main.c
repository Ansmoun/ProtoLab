/* demo_grender3d.c — Demo del módulo grender3d: cubo rotando.
 *
 * Sin raylib, sin sokol_app. Usa la API poll-based de grender3d:
 *   init -> mesh_create -> loop { begin_frame, draw_mesh, end_frame }
 *        -> should_quit -> shutdown
 *
 * Cubo: 24 vértices (4 por cara, color por cara) + 36 índices.
 * Vertex format: pos(3f) + color(3f) = 24 bytes stride.
 *
 * Compilar (desde repo root):
 *   make -C examples/demo_grender3d demo
 * Ejecutar (sandbox):
 *   make -C examples/demo_grender3d run
 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "grender3d.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* --- Cubo: 24 verts (4 por cara) + 36 indices --- */
/* Cada vértice: pos.x, pos.y, pos.z, color.r, color.g, color.b */
static const float CUBE_VERTS[] = {
    /* Cara +X (roja) */
     1,  1,  1,  1, 0, 0,   1, -1,  1,  1, 0, 0,
     1, -1, -1,  1, 0, 0,   1,  1, -1,  1, 0, 0,
    /* Cara -X (verde) */
    -1,  1, -1,  0, 1, 0,  -1, -1, -1,  0, 1, 0,
    -1, -1,  1,  0, 1, 0,  -1,  1,  1,  0, 1, 0,
    /* Cara +Y (azul) */
    -1,  1,  1,  0, 0, 1,   1,  1,  1,  0, 0, 1,
     1,  1, -1,  0, 0, 1,  -1,  1, -1,  0, 0, 1,
    /* Cara -Y (amarilla) */
    -1, -1, -1,  1, 1, 0,   1, -1, -1,  1, 1, 0,
     1, -1,  1,  1, 1, 0,  -1, -1,  1,  1, 1, 0,
    /* Cara +Z (cian) */
    -1, -1,  1,  0, 1, 1,   1, -1,  1,  0, 1, 1,
     1,  1,  1,  0, 1, 1,  -1,  1,  1,  0, 1, 1,
    /* Cara -Z (magenta) */
     1, -1, -1,  1, 0, 1,  -1, -1, -1,  1, 0, 1,
    -1,  1, -1,  1, 0, 1,   1,  1, -1,  1, 0, 1,
};

static const int CUBE_INDICES[] = {
     0,  1,  2,   0,  2,  3,  /* +X */
     4,  5,  6,   4,  6,  7,  /* -X */
     8,  9, 10,   8, 10, 11,  /* +Y */
    12, 13, 14,  12, 14, 15,  /* -Y */
    16, 17, 18,  16, 18, 19,  /* +Z */
    20, 21, 22,  20, 22, 23,  /* -Z */
};

#define CUBE_VCOUNT 24
#define CUBE_ICOUNT 36

/* --- Matrices 4x4 colonne-major (OpenGL) --- */

static void mat4_identity(float* m)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void mat4_perspective(float* m, float fovy_rad, float aspect, float near, float far)
{
    memset(m, 0, 16 * sizeof(float));
    float f = 1.0f / tanf(fovy_rad * 0.5f);
    m[0]  = f / aspect;
    m[5]  = f;
    m[10] = (far + near) / (near - far);
    m[11] = -1.0f;
    m[14] = (2.0f * far * near) / (near - far);
}

static void mat4_rotation_y(float* m, float angle_rad)
{
    mat4_identity(m);
    float c = cosf(angle_rad), s = sinf(angle_rad);
    m[0] = c;  m[2] = -s;
    m[8] = s;  m[10] = c;
}

static void mat4_translation(float* m, float x, float y, float z)
{
    mat4_identity(m);
    m[12] = x; m[13] = y; m[14] = z;
}

/* --- Main --- */

int main(int argc, char** argv)
{
    int headless = (argc > 1 && strcmp(argv[1], "--headless") == 0);
    printf("=== demo_grender3d: cubo rotando (sokol_gfx) [%s] ===\n",
           headless ? "headless/EGL" : "windowed/GLX");

    grender3d_context_t* ctx = headless
        ? grender3d_init_headless(800, 600)
        : grender3d_init(800, 600, "grender3d demo");
    if (!ctx) {
        printf("FALLO: init returned NULL\n");
        return 1;
    }
    printf("init OK (800x600, %s)\n", headless ? "headless" : "windowed");

    grender3d_mesh_t* cube = grender3d_mesh_create(ctx,
        CUBE_VERTS, CUBE_VCOUNT, CUBE_INDICES, CUBE_ICOUNT);
    if (!cube) {
        printf("FALLO: grender3d_mesh_create returned NULL\n");
        grender3d_shutdown(ctx);
        return 1;
    }
    printf("mesh OK (24 verts, 36 indices)\n");

    float proj[16], view[16], model[16];
    mat4_perspective(proj, 60.0f * (float)M_PI / 180.0f, 800.0f / 600.0f, 0.1f, 100.0f);
    mat4_identity(view);
    mat4_translation(view, 0.0f, 0.0f, -5.0f); /* cámara a z=-5 mirando al cubo */

    int frame = 0;
    const int MAX_FRAMES = 600; /* ~10s @ 60fps; timeout externo puede cortar antes */
    while (!grender3d_should_quit(ctx) && frame < MAX_FRAMES) {
        float angle = (float)frame * 0.02f;
        mat4_rotation_y(model, angle);

        grender3d_begin_frame(ctx);
        grender3d_draw_mesh(ctx, cube, view, proj, model);
        grender3d_end_frame(ctx);

        frame++;
        if (frame % 60 == 0) {
            printf("  frame %d\n", frame);
            fflush(stdout);
        }
    }

    printf("render OK, %d frames\n", frame);

    if (headless) {
        unsigned char px[4] = {0};
        if (grender3d_read_pixel(ctx, 400, 300, px) == 0) {
            printf("pixel(400,300) = RGBA(%d,%d,%d,%d) — clear color esperado ~(38,43,51,255)\n",
                   px[0], px[1], px[2], px[3]);
        }
    }

    grender3d_mesh_destroy(ctx, cube);
    grender3d_shutdown(ctx);
    printf("shutdown OK\n");
    return 0;
}
