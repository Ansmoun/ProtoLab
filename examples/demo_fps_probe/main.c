/* demo_fps_probe.c — FPS mínimo como SONDA de defectos del motor ProtoLab.
 *
 * PROPÓSITO: ejercitar las costuras del motor y documentar defectos con
 * evidencia reproducible. NO es un juego. Las fixes de motor se aplican
 * aparte y se documentan en DEFECTS.md.
 *
 * Qué ejercita:
 *   - Carga GLB con gmesh + adaptación de layout → grender3d (pierde UVs)
 *   - N instancias del mismo mesh con hardware instancing (1 draw call; DEF-003)
 *   - Cámara FPS: view+proj compuestas por el caller (no hay abstracción)
 *   - Input WASD + mouse-look vía ginput_x11 (con pointer grab+warp — DEF-004
 *     resuelto: mouse-look infinito sin llegar al borde de la ventana)
 *   - Objetos solapados para exponer depth test
 *   - Proyectil dinámico (movido por instance matrix, VB base es estático)
 *   - Loop de render con --frames N / --once para CI
 *
 * Modos:
 *   default (windowed): grender3d_init + input en la misma ventana (DEF-005)
 *   --headless: grender3d_init_headless (EGL+FBO, sin X11)
 *   --once: == --headless --frames 1 (para CI)
 *   --frames N: número de frames a renderizar (default 100)
 *   --instances N: número de instancias del prop (default 64)
 *   V2 (target make v2): --case-gscene | --case-gworld [--headless]
 *
 * El código del probe solo consume los módulos. Si algo bloquea el arranque,
 * se documenta en DEFECTS.md; no se ocultan defectos con workarounds.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include <X11/Xlib.h>
#include <X11/keysym.h>

#include "gmesh.h"
#include "grender3d.h"
#include "ginput_x11.h"

#ifdef PROBE_V2
#include "gscene.h"
#include "gworld.h"
#include "gphys3d.h"
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GLB_PATH "prototypes/fps/assets/props_barriles_cajas.glb"
#define WIN_W 800
#define WIN_H 600

/* --- Matrices 4x4 colonne-major (OpenGL) --- */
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
/* View desde posición + yaw/pitch (FPS clásico) */
static void mat4_view_fps(float* m, float px, float py, float pz, float yaw, float pitch) {
    /* Rotar por -pitch (X) luego -yaw (Y), luego translate -pos */
    float cp = cosf(pitch), sp = sinf(pitch);
    float cy = cosf(yaw),   sy = sinf(yaw);
    /* R = Ry(yaw) * Rx(pitch); view = R * T(-pos) */
    /* Columna 0: Ry*Rx * (1,0,0) */
    m[0]  = cy;  m[1]  = sp*sy; m[2]  = -cp*sy; m[3]  = 0;
    m[4]  = 0;   m[5]  = cp;    m[6]  = sp;     m[7]  = 0;
    m[8]  = -sy; m[9]  = sp*cy; m[10] = cp*cy;  m[11] = 0;
    /* Traslación: -R * pos */
    m[12] = -(m[0]*px + m[4]*py + m[8]*pz);
    m[13] = -(m[1]*px + m[5]*py + m[9]*pz);
    m[14] = -(m[2]*px + m[6]*py + m[10]*pz);
    m[15] = 1.0f;
}
static void mat4_translation(float* m, float x, float y, float z) {
    mat4_identity(m);
    m[12] = x; m[13] = y; m[14] = z;
}

static void instance_set(float* data, int index, float x, float y, float z) {
    float* inst = data + (size_t)index * GRENDER3D_INSTANCE_FLOATS;
    mat4_translation(inst, x, y, z);
    inst[16] = 1.0f;
    inst[17] = 1.0f;
    inst[18] = 1.0f;
    inst[19] = 1.0f;
}

#ifdef PROBE_V2
typedef struct {
    float pos[3];
    float quat[4];
    gphys3d_body_t* body;
} ProbeEntityBody;

static int probe_clear_pixel(const unsigned char p[4]) {
    return p[0] == 38 && p[1] == 43 && p[2] == 51 && p[3] == 255;
}

static void probe_draw_read(grender3d_context_t* ctx, grender3d_mesh_t* mesh,
                            const float* view, const float* proj, const float* model,
                            int headless, unsigned char pixel[4]) {
    grender3d_begin_frame(ctx);
    grender3d_draw_mesh(ctx, mesh, view, proj, model);
    grender3d_end_frame(ctx);
    if (headless) grender3d_read_pixel(ctx, WIN_W/2, WIN_H/2, pixel);
}

static int run_gscene_case(grender3d_context_t* ctx, grender3d_mesh_t* mesh,
                           const float* view, const float* proj, int headless) {
    GSCWorld world;
    if (GSC_Init(&world, NULL) != GSC_OK) {
        printf("V2 gscene: GSC_Init FALLO\n");
        return 1;
    }
    GSCNodeDef def = {0};
    def.parent = GSC_INVALID_NODE;
    def.local = GSC_IdentityTransform();
    def.local.pos.z = -5.0f;
    def.flags = GSC_NODE_VISIBLE;
    GSCNodeId node = GSC_AddNode(&world, &def);
    if (node == GSC_INVALID_NODE) {
        printf("V2 gscene: GSC_AddNode FALLO\n");
        GSC_Shutdown(&world);
        return 1;
    }

    GM_Mat4 model;
    if (GSC_GetWorldMatrix(&world, node, &model) != GSC_OK) {
        printf("V2 gscene: GSC_GetWorldMatrix FALLO\n");
        GSC_Shutdown(&world);
        return 1;
    }
    float initial_x = model.m[12];
    unsigned char before[4] = {0}, after[4] = {0};
    probe_draw_read(ctx, mesh, view, proj, model.m, headless, before);
    if (headless) {
        printf("V2 gscene before: x=%.2f pixel=RGBA(%d,%d,%d,%d)\n",
               model.m[12], before[0], before[1], before[2], before[3]);
    } else {
        printf("V2 gscene before: x=%.2f (pixel no verificable)\n", model.m[12]);
    }

    GSCTransform moved = GSC_IdentityTransform();
    moved.pos.x = 3.0f;
    moved.pos.z = -5.0f;
    if (GSC_SetLocal(&world, node, &moved) != GSC_OK ||
        GSC_GetWorldMatrix(&world, node, &model) != GSC_OK) {
        printf("V2 gscene: movimiento FALLO\n");
        GSC_Shutdown(&world);
        return 1;
    }
    probe_draw_read(ctx, mesh, view, proj, model.m, headless, after);
    if (headless) {
        printf("V2 gscene after: x=%.2f pixel=RGBA(%d,%d,%d,%d)\n",
               model.m[12], after[0], after[1], after[2], after[3]);
    } else {
        printf("V2 gscene after: x=%.2f (pixel no verificable)\n", model.m[12]);
    }

    int ok = fabsf(model.m[12] - initial_x) > 0.5f;
    if (headless) ok = ok && !probe_clear_pixel(before) && probe_clear_pixel(after);
    printf("V2 gscene: %s%s\n", ok ? "PASS" : "FAIL",
           headless ? "" : " (pixel no verificable sin --headless)");
    GSC_Shutdown(&world);
    return ok ? 0 : 1;
}

static int run_gworld_case(grender3d_context_t* ctx, grender3d_mesh_t* mesh,
                           const float* view, const float* proj, int headless) {
    GWConfig config = {0};
    config.maxEntities = 16;
    config.maxTypes = 4;
    if (GW_Init(&config) != GW_OK) {
        printf("V2 gworld: GW_Init FALLO\n");
        return 1;
    }
    int body_type = GW_RegisterType(&(GWCompType){
        .slotSize = sizeof(ProbeEntityBody), .maxSlots = 16, .name = "body"
    });
    if (body_type < 0) {
        printf("V2 gworld: GW_RegisterType FALLO\n");
        GW_Shutdown();
        return 1;
    }
    GWEntity entity = GW_Spawn();
    if (!entity) {
        printf("V2 gworld: GW_Spawn FALLO\n");
        GW_Shutdown();
        return 1;
    }

    gphys3d_world_t* physics = gphys3d_world_create();
    if (!physics) {
        printf("V2 gworld: gphys3d_world_create FALLO\n");
        GW_Shutdown();
        return 1;
    }
    if (!gphys3d_add_static_box(physics, 10.0f, 0.5f, 10.0f,
                                0.0f, -1.0f, -5.0f)) {
        printf("V2 gworld: suelo FALLO\n");
        gphys3d_world_destroy(physics);
        GW_Shutdown();
        return 1;
    }
    gphys3d_body_t* body = gphys3d_add_dynamic_box(physics,
        0.5f, 0.5f, 0.5f, 0.0f, 4.0f, -5.0f, 1.0f);
    if (!body) {
        printf("V2 gworld: cuerpo dinamico FALLO\n");
        gphys3d_world_destroy(physics);
        GW_Shutdown();
        return 1;
    }

    ProbeEntityBody initial = {0};
    initial.pos[1] = 4.0f;
    initial.pos[2] = -5.0f;
    initial.quat[3] = 1.0f;
    initial.body = body;
    if (GW_Attach(entity, body_type, &initial) != GW_OK) {
        printf("V2 gworld: GW_Attach FALLO\n");
        gphys3d_world_destroy(physics);
        GW_Shutdown();
        return 1;
    }
    ProbeEntityBody* component = (ProbeEntityBody*)GW_Get(entity, body_type);
    if (!component) {
        printf("V2 gworld: GW_Get FALLO\n");
        gphys3d_world_destroy(physics);
        GW_Shutdown();
        return 1;
    }

    unsigned char before[4] = {0}, after[4] = {0};
    float model[16];
    mat4_translation(model, component->pos[0], component->pos[1], component->pos[2]);
    probe_draw_read(ctx, mesh, view, proj, model, headless, before);
    if (headless) {
        printf("V2 gworld before: y=%.3f pixel=RGBA(%d,%d,%d,%d)\n",
               component->pos[1], before[0], before[1], before[2], before[3]);
    } else {
        printf("V2 gworld before: y=%.3f (pixel no verificable)\n", component->pos[1]);
    }

    for (int i = 0; i < 180; i++) {
        gphys3d_world_step(physics, 1.0f / 60.0f);
        gphys3d_body_get_transform(component->body, component->pos, component->quat);
    }
    mat4_translation(model, component->pos[0], component->pos[1], component->pos[2]);
    probe_draw_read(ctx, mesh, view, proj, model, headless, after);
    if (headless) {
        printf("V2 gworld after: y=%.3f pixel=RGBA(%d,%d,%d,%d)\n",
               component->pos[1], after[0], after[1], after[2], after[3]);
    } else {
        printf("V2 gworld after: y=%.3f (pixel no verificable)\n", component->pos[1]);
    }

    int ok = component->pos[1] < 1.0f;
    if (headless) ok = ok && probe_clear_pixel(before) && !probe_clear_pixel(after);
    printf("V2 gworld: %s (sync explicito del host; DEF-010)%s\n",
           ok ? "PASS" : "FAIL", headless ? "" : " (pixel no verificable sin --headless)");
    gphys3d_world_destroy(physics);
    GW_Shutdown();
    return ok ? 0 : 1;
}
#endif /* PROBE_V2 */

/* --- Estado del jugador --- */
typedef struct {
    float pos[3];
    float yaw;
    float pitch;
    float speed;
    float look_sens;
} Player;

/* --- Args --- */
typedef struct {
    int frames;
    int headless;
    int instances;
    int case_gscene;
    int case_gworld;
} ProbeArgs;

static void parse_args(int argc, char** argv, ProbeArgs* args) {
    args->frames      = 100;
    args->headless    = 0;
    args->instances   = 64;
    args->case_gscene = 0;
    args->case_gworld = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
            args->frames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--headless") == 0)
            args->headless = 1;
        else if (strcmp(argv[i], "--once") == 0) {
            args->headless = 1;
            args->frames = 1;
        }
        else if (strcmp(argv[i], "--case-gscene") == 0)
            args->case_gscene = 1;
        else if (strcmp(argv[i], "--case-gworld") == 0)
            args->case_gworld = 1;
        else if (strcmp(argv[i], "--instances") == 0 && i + 1 < argc)
            args->instances = atoi(argv[++i]);
    }
}

/* --- Carga GLB + adaptación de layout (gmesh → grender3d) --- */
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

/* --- Main --- */
int main(int argc, char** argv)
{
    setbuf(stdout, NULL);
    ProbeArgs args;
    parse_args(argc, argv, &args);
    int exit_code = 0;
#ifndef PROBE_V2
    if (args.case_gscene || args.case_gworld) {
        printf("Los casos V2 requieren el target make v2\n");
        return 2;
    }
#endif

    printf("=== demo_fps_probe (sonda de defectos ProtoLab) ===\n");
    printf("modo: %s | frames: %d | instancias: %d\n",
           args.headless ? "headless" : "windowed", args.frames, args.instances);

    /* 1. Init grender3d */
    grender3d_context_t* ctx = args.headless
        ? grender3d_init_headless(WIN_W, WIN_H)
        : grender3d_init(WIN_W, WIN_H, "FPS Probe (render)");
    if (!ctx) { printf("FALLO BLOQUEANTE: grender3d_init\n"); return 1; }
    printf("1. grender3d init OK (%s)\n", args.headless ? "headless" : "windowed");

    /* 2. Input: usa el Display* y Window de grender3d (getters añadidos
     *    para resolver DEF-005). ginput_x11 se adjunta a la MISMA ventana
     *    de render — mouse-look funciona donde se ve el FPS. */
    Display*      g_dpy   = NULL;
    ginput_x11_t* g_input = NULL;
    if (!args.headless) {
        g_dpy = grender3d_get_display(ctx);
        Window render_win = grender3d_get_window(ctx);
        if (!g_dpy || !render_win) {
            printf("FALLO: grender3d_get_display/get_window returned NULL\n");
            return 1;
        }
        g_input = ginput_x11_create(g_dpy, render_win);
        if (!g_input) { printf("FALLO: ginput_x11_create\n"); return 1; }
        printf("2. input OK (adherido a la ventana de render — DEF-005 resuelto)\n");
        /* DEF-004: pointer grab para mouse-look infinito.
         * La ventana ya está mapeada por grender3d_init; sincronizo para
         * asegurar que el servidor la tiene antes de grabar. */
        XSync(g_dpy, False);
        ginput_x11_grab_pointer(g_input);
        printf("   pointer grab solicitado (DEF-004; si falló, poll_warp degrada a poll)\n");
    } else {
        printf("2. input: SKIP (headless)\n");
    }

    /* 3. Cargar GLB con gmesh */
    long glb_size = 0;
    void* glb_data = read_file(GLB_PATH, &glb_size);
    if (!glb_data) { printf("FALLO: leer %s\n", GLB_PATH); return 1; }
    if (GME_Init() != 0) { printf("FALLO: GME_Init\n"); return 1; }
    int gmesh_id = GME_MeshCreate("probe");
    if (GME_LoadGLB(gmesh_id, 0, glb_data, (size_t)glb_size) != GME_OK) {
        printf("FALLO: GME_LoadGLB: %s\n", GME_GetError()); return 1;
    }
    free(glb_data);
    const GMELodInfo* info = GME_GetLODInfo(gmesh_id, 0);
    const void* vptr = GME_VertexPtr(gmesh_id, 0);
    const uint16_t* iptr = GME_IndexPtr(gmesh_id, 0);
    if (!info || !vptr || !iptr) { printf("FALLO: datos gmesh NULL\n"); return 1; }
    printf("3. GLB cargado: fmt=0x%x stride=%u verts=%u indices=%u\n",
           info->fmt, info->stride, info->vertCount, info->indexCount);
    printf("   UV presente en GLB: %s → DESCARTADA al adaptar a grender3d (DEF-001)\n",
           (info->fmt & GME_VF_UV) ? "SÍ" : "NO");

    /* 4. Adaptar layout: gmesh → grender3d (pos+color) */
    uint32_t vcount = info->vertCount;
    uint32_t icount = info->indexCount;
    const uint8_t* src = (const uint8_t*)vptr;
    uint32_t src_stride = info->stride;
    uint32_t nrm_off = (info->fmt & GME_VF_POS) ? 12 : 0;
    int has_nrm = (info->fmt & GME_VF_NORMAL) != 0;

    float* verts = (float*)malloc((size_t)vcount * 6 * sizeof(float));
    int*   indices = (int*)malloc((size_t)icount * sizeof(int));
    if (!verts || !indices) { printf("FALLO: malloc\n"); return 1; }

    float bb_min[3] = {1e9f,1e9f,1e9f}, bb_max[3] = {-1e9f,-1e9f,-1e9f};
    for (uint32_t i = 0; i < vcount; i++) {
        const float* pos = (const float*)(src + (size_t)i * src_stride);
        float nx=0, ny=1, nz=0;
        if (has_nrm) {
            const float* nrm = (const float*)(src + (size_t)i*src_stride + nrm_off);
            nx=nrm[0]; ny=nrm[1]; nz=nrm[2];
        }
        float* dst = verts + (size_t)i * 6;
        dst[0]=pos[0]; dst[1]=pos[1]; dst[2]=pos[2];
        dst[3]=nx*0.5f+0.5f; dst[4]=ny*0.5f+0.5f; dst[5]=nz*0.5f+0.5f;
        for (int a=0;a<3;a++) {
            if (pos[a]<bb_min[a]) bb_min[a]=pos[a];
            if (pos[a]>bb_max[a]) bb_max[a]=pos[a];
        }
    }
    for (uint32_t i = 0; i < icount; i++) indices[i] = (int)iptr[i];
    printf("4. Layout adaptado: %u verts pos+color (UV y normal descartadas del buffer)\n",
           vcount);

    /* 5. Crear mesh en GPU */
    grender3d_mesh_t* mesh = grender3d_mesh_create(ctx, verts, (int)vcount, indices, (int)icount);
    if (!mesh) { printf("FALLO: grender3d_mesh_create\n"); return 1; }
    printf("5. mesh creado en GPU\n");

    /* 6. Posiciones de instancias (grid) + proyectil + par solapado */
    int N = args.instances;
    int instance_count = N + 3;
    float (*inst_pos)[3] = malloc((size_t)N * sizeof(*inst_pos));
    if (!inst_pos) { printf("FALLO: malloc inst_pos\n"); return 1; }
    grender3d_instanced_mesh_t* instanced =
        grender3d_instanced_create(ctx, mesh, instance_count);
    if (!instanced) { printf("FALLO: grender3d_instanced_create\n"); return 1; }
    float* instance_data = (float*)malloc(
        (size_t)instance_count * GRENDER3D_INSTANCE_FLOATS * sizeof(float));
    if (!instance_data) { printf("FALLO: malloc instance_data\n"); return 1; }
    int cols = (int)ceilf(sqrtf((float)N));
    for (int i = 0; i < N; i++) {
        int gx = i % cols, gz = i / cols;
        inst_pos[i][0] = (gx - cols*0.5f) * 1.5f;
        inst_pos[i][1] = 0.0f;
        inst_pos[i][2] = (gz - cols*0.5f) * 1.5f - 5.0f;
        instance_set(instance_data, i, inst_pos[i][0], inst_pos[i][1], inst_pos[i][2]);
    }
    /* Proyectil dinámico (movido por instance matrix — VB base es estático) */
    float proj_pos[3] = { 0.0f, 1.0f, -2.0f };
    /* Par solapado para depth test: dos props en la misma posición,
     * uno ligeramente adelante del otro */
    float overlap_a[3] = { 2.0f, 0.0f, -3.0f };
    float overlap_b[3] = { 2.0f, 0.0f, -3.2f }; /* 0.2 units detrás */
    instance_set(instance_data, N + 1, overlap_a[0], overlap_a[1], overlap_a[2]);
    instance_set(instance_data, N + 2, overlap_b[0], overlap_b[1], overlap_b[2]);

    /* 7. Estado del jugador (pitch inicial hacia abajo para ver los props) */
    Player player = { {0.0f, 1.6f, 5.0f}, 0.0f, -0.35f, 3.0f, 0.003f };

    /* 8. Matrices base */
    float proj[16];
    mat4_perspective(proj, 60.0f * (float)M_PI / 180.0f,
                     (float)WIN_W / (float)WIN_H, 0.1f, 100.0f);
    float view[16];

#ifdef PROBE_V2
    if (args.case_gscene || args.case_gworld) {
        mat4_identity(view);
        mat4_perspective(proj, 60.0f * (float)M_PI / 180.0f,
                         (float)WIN_W / (float)WIN_H, 0.1f, 100.0f);
        if (args.case_gscene && args.case_gworld) {
            printf("V2: elige un solo caso\n");
            exit_code = 2;
        } else if (args.case_gscene) {
            exit_code = run_gscene_case(ctx, mesh, view, proj, args.headless);
        } else {
            exit_code = run_gworld_case(ctx, mesh, view, proj, args.headless);
        }
        goto cleanup;
    }
#endif

    /* 9. Loop de render */
    printf("9. Loop: %d frames...\n", args.frames);
    int frame = 0;
    for (frame = 0; frame < args.frames; frame++) {
        /* --- Input --- */
        if (g_input) {
            ginput_x11_poll_warp(g_input); /* poll + warp al centro (DEF-004) */
            float mv = 0, ms = 0;
            if (ginput_x11_key_down(g_input, XK_w)) mv += 1.0f;
            if (ginput_x11_key_down(g_input, XK_s)) mv -= 1.0f;
            if (ginput_x11_key_down(g_input, XK_a)) ms -= 1.0f;
            if (ginput_x11_key_down(g_input, XK_d)) ms += 1.0f;
            float sy = sinf(player.yaw), cy = cosf(player.yaw);
            player.pos[0] += (mv * sy + ms * cy) * player.speed * (1.0f/60.0f);
            player.pos[2] += (mv * cy - ms * sy) * player.speed * (1.0f/60.0f);
            int mdx = 0, mdy = 0;
            ginput_x11_mouse_delta(g_input, &mdx, &mdy);
            player.yaw   -= mdx * player.look_sens;
            player.pitch -= mdy * player.look_sens;
            if (player.pitch >  1.5f) player.pitch =  1.5f;
            if (player.pitch < -1.5f) player.pitch = -1.5f;
            if (ginput_x11_key_down(g_input, XK_Escape)) break;
            if (ginput_x11_should_quit(g_input)) break;
        }

        /* --- Actualizar proyectil (dinámico via instance matrix) --- */
        proj_pos[0] = sinf((float)frame * 0.05f) * 2.0f;
        proj_pos[2] = -2.0f + cosf((float)frame * 0.05f) * 2.0f;
        instance_set(instance_data, N, proj_pos[0], proj_pos[1], proj_pos[2]);

        /* --- Cámara --- */
        mat4_view_fps(view, player.pos[0], player.pos[1], player.pos[2],
                      player.yaw, player.pitch);

        /* --- Render --- */
        grender3d_begin_frame(ctx);

        /* Todos los props en un único draw instanciado (DEF-003 resuelto) */
        grender3d_draw_mesh_instanced(ctx, instanced, view, proj,
                                      instance_data, instance_count);

        grender3d_end_frame(ctx);

        /* Verificación headless: leer pixel periódicamente */
        if (args.headless && (frame % 30 == 0 || frame == args.frames - 1)) {
            unsigned char px[4] = {0};
            if (grender3d_read_pixel(ctx, WIN_W/2, WIN_H/2, px) == 0)
                printf("  frame %d: pixel centro RGBA(%d,%d,%d,%d)\n",
                       frame, px[0], px[1], px[2], px[3]);
        }
    }
    printf("10. Loop completado: %d frames\n", frame);

    /* 11. Verificación final headless */
    if (args.headless) {
        unsigned char px[4] = {0};
        grender3d_read_pixel(ctx, WIN_W/2, WIN_H/2, px);
        printf("11. pixel final centro: RGBA(%d,%d,%d,%d)\n", px[0], px[1], px[2], px[3]);
    }

#ifdef PROBE_V2
cleanup:
#endif
    /* Cleanup: grender3d_shutdown cierra Display+Window internally.
     * ginput_x11_destroy solo libera el adapter (no toca el Display). */
    grender3d_instanced_destroy(ctx, instanced);
    grender3d_mesh_destroy(ctx, mesh);
    if (g_input) {
        ginput_x11_ungrab_pointer(g_input); /* DEF-004 cleanup */
        ginput_x11_destroy(g_input);
    }
    grender3d_shutdown(ctx);
    GME_Shutdown();
    free(verts);
    free(indices);
    free(inst_pos);
    free(instance_data);
    if (exit_code == 0) printf("FPS probe: OK\n");
    return exit_code;
}
