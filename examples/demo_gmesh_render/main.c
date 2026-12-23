/* demo_gmesh_render.c — Bridge gmesh → grender3d.
 *
 * Carga un GLB con gmesh, adapta el layout de vértices al formato que
 * grender3d espera (pos(3f)+color(3f)=24B), y lo dibuja en modo headless
 * (EGL surfaceless + FBO). Verifica con lectura de pixel central.
 *
 * Adaptación de layout:
 *   gmesh:   pos(12B) + normal(12B) + uv(8B) = 32B stride (declarativo)
 *   grender3d: pos(12B) + color(12B) = 24B stride (fijo)
 *   → se extrae pos del offset 0; color se deriva de la normal (n*0.5+0.5)
 *     para visualizar la orientación de las superficies.
 *
 * Compilar (desde repo root):
 *   make -C examples/demo_gmesh_render demo
 * Ejecutar headless:
 *   make -C examples/demo_gmesh_render run
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "gmesh.h"
#include "grender3d.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GLB_PATH "prototypes/fps/assets/props_barriles_cajas.glb"

/* --- Matrices 4x4 colonne-major --- */
static void mat4_identity(float* m) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}
static void mat4_perspective(float* m, float fovy, float aspect, float n, float f) {
    memset(m, 0, 16 * sizeof(float));
    float t = 1.0f / tanf(fovy * 0.5f);
    m[0] = t / aspect; m[5] = t;
    m[10] = (f + n) / (n - f); m[11] = -1.0f;
    m[14] = (2.0f * f * n) / (n - f);
}
static void mat4_translation(float* m, float x, float y, float z) {
    mat4_identity(m);
    m[12] = x; m[13] = y; m[14] = z;
}

static void* read_file(const char* path, long* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    void* data = malloc((size_t)size);
    if (fread(data, 1, (size_t)size, f) != (size_t)size) { fclose(f); free(data); return NULL; }
    fclose(f);
    *out_size = size;
    return data;
}

int main(void)
{
    printf("=== demo_gmesh_render: bridge gmesh → grender3d (headless) ===\n");

    /* 1. Cargar GLB con gmesh */
    long glb_size = 0;
    void* glb_data = read_file(GLB_PATH, &glb_size);
    if (!glb_data) { printf("FALLO: no se pudo leer %s\n", GLB_PATH); return 1; }
    printf("1. GLB leído: %ld bytes\n", glb_size);

    if (GME_Init() != 0) { printf("FALLO: GME_Init\n"); return 1; }
    int gmesh_id = GME_MeshCreate("bridge");
    if (gmesh_id < 0) { printf("FALLO: GME_MeshCreate\n"); return 1; }
    if (GME_LoadGLB(gmesh_id, 0, glb_data, (size_t)glb_size) != GME_OK) {
        printf("FALLO: GME_LoadGLB: %s\n", GME_GetError());
        return 1;
    }
    free(glb_data);

    const GMELodInfo* info = GME_GetLODInfo(gmesh_id, 0);
    if (!info) { printf("FALLO: GME_GetLODInfo\n"); return 1; }
    printf("2. gmesh LOD0: fmt=0x%x stride=%u verts=%u indices=%u\n",
           info->fmt, info->stride, info->vertCount, info->indexCount);

    const void* vptr = GME_VertexPtr(gmesh_id, 0);
    const uint16_t* iptr = GME_IndexPtr(gmesh_id, 0);
    if (!vptr || !iptr) { printf("FALLO: punteros de datos NULL\n"); return 1; }

    /* 2. Adaptar layout: gmesh(32B) → grender3d(24B: pos+color) */
    const uint32_t vcount = info->vertCount;
    const uint32_t icount = info->indexCount;
    const uint8_t* src = (const uint8_t*)vptr;
    const uint32_t src_stride = info->stride;
    /* offset de normal dentro del vertex (después de pos) */
    const uint32_t nrm_off = (info->fmt & GME_VF_POS) ? 12 : 0;
    const int has_nrm = (info->fmt & GME_VF_NORMAL) != 0;

    float* verts = (float*)malloc((size_t)vcount * 6 * sizeof(float));
    int*   indices = (int*)malloc((size_t)icount * sizeof(int));
    if (!verts || !indices) { printf("FALLO: malloc\n"); return 1; }

    /* Bounding box para encuadrar cámara */
    float bb_min[3] = { 1e9f, 1e9f, 1e9f }, bb_max[3] = { -1e9f, -1e9f, -1e9f };

    for (uint32_t i = 0; i < vcount; i++) {
        const float* pos = (const float*)(src + (size_t)i * src_stride);
        float nx = 0, ny = 1, nz = 0;
        if (has_nrm) {
            const float* nrm = (const float*)(src + (size_t)i * src_stride + nrm_off);
            nx = nrm[0]; ny = nrm[1]; nz = nrm[2];
        }
        float* dst = verts + (size_t)i * 6;
        dst[0] = pos[0]; dst[1] = pos[1]; dst[2] = pos[2];
        /* color desde normal: n*0.5+0.5 (visualiza orientación) */
        dst[3] = nx * 0.5f + 0.5f;
        dst[4] = ny * 0.5f + 0.5f;
        dst[5] = nz * 0.5f + 0.5f;
        for (int a = 0; a < 3; a++) {
            if (pos[a] < bb_min[a]) bb_min[a] = pos[a];
            if (pos[a] > bb_max[a]) bb_max[a] = pos[a];
        }
    }
    for (uint32_t i = 0; i < icount; i++) indices[i] = (int)iptr[i];
    printf("3. Layout adaptado: %u verts (pos+color), %u indices\n", vcount, icount);
    printf("   bbox: min=(%.2f,%.2f,%.2f) max=(%.2f,%.2f,%.2f)\n",
           bb_min[0], bb_min[1], bb_min[2], bb_max[0], bb_max[1], bb_max[2]);

    /* 3. Init grender3d headless */
    grender3d_context_t* ctx = grender3d_init_headless(320, 240);
    if (!ctx) { printf("FALLO: grender3d_init_headless\n"); return 1; }
    printf("4. grender3d headless init OK\n");

    grender3d_mesh_t* mesh = grender3d_mesh_create(ctx, verts, (int)vcount, indices, (int)icount);
    if (!mesh) { printf("FALLO: grender3d_mesh_create\n"); return 1; }
    printf("5. mesh creado en GPU\n");

    /* 4. Cámara: encuadrar el bbox */
    float cx = (bb_min[0] + bb_max[0]) * 0.5f;
    float cy = (bb_min[1] + bb_max[1]) * 0.5f;
    float cz = (bb_min[2] + bb_max[2]) * 0.5f;
    float radius = 0;
    for (int a = 0; a < 3; a++) {
        float d = bb_max[a] - bb_min[a];
        if (d > radius) radius = d;
    }
    float dist = radius * 2.5f + 1.0f;

    float proj[16], view[16], model[16];
    mat4_perspective(proj, 60.0f * (float)M_PI / 180.0f, 320.0f / 240.0f, 0.01f, 100.0f);
    mat4_translation(view, -cx, -cy, -cz - dist); /* mover mundo para centrar */
    mat4_identity(model);

    /* 5. Render N frames */
    const int FRAMES = 30;
    for (int i = 0; i < FRAMES; i++) {
        grender3d_begin_frame(ctx);
        grender3d_draw_mesh(ctx, mesh, view, proj, model);
        grender3d_end_frame(ctx);
    }
    printf("6. %d frames renderizados\n", FRAMES);

    /* 6. Leer pixel central y verificar que hay geometría (no clear color) */
    unsigned char px[4] = {0};
    if (grender3d_read_pixel(ctx, 160, 120, px) != 0) {
        printf("FALLO: grender3d_read_pixel\n"); return 1;
    }
    /* Clear color de grender3d: (0.15,0.17,0.20) → ~(38,43,51) */
    printf("7. pixel central(160,120) = RGBA(%d,%d,%d,%d)\n", px[0], px[1], px[2], px[3]);
    int is_clear = (abs(px[0] - 38) < 10 && abs(px[1] - 43) < 10 && abs(px[2] - 51) < 10);
    if (is_clear) {
        printf("RESULTADO: pixel = clear color → NO se ve geometría\n");
        printf(" bridge: FALLÓ (mesh no visible)\n");
        return 1;
    }
    printf("RESULTADO: pixel != clear color → GEOMETRÍA VISIBLE ✓\n");
    printf(" bridge gmesh → grender3d: FUNCIONAL\n");

    grender3d_mesh_destroy(ctx, mesh);
    grender3d_shutdown(ctx);
    GME_Shutdown();
    free(verts);
    free(indices);
    return 0;
}
