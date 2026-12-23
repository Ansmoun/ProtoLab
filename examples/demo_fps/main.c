/* main.c — FPS integrador MVP sobre los módulos ProtoLab.
 *
 * Compilar desde la raíz del repo:
 *   make -C examples/demo_fps demo
 * Ejecutar desde la raíz del repo:
 *   ./examples/demo_fps/build/demo_fps
 * Pruebas acotadas:
 *   ./examples/demo_fps/build/demo_fps --headless --frames 100
 *   ./examples/demo_fps/build/demo_fps --once
 *   ./examples/demo_fps/build/demo_fps --debug --frames 300
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <X11/Xlib.h>
#include <X11/keysym.h>

#include "grender3d.h"
#include "gmesh.h"
#include "gphys3d.h"
#include "ginput_x11.h"
#include "gmath.h"

#define FPS_PI 3.14159265358979323846f
#define WIN_W 800
#define WIN_H 600
#define TARGET_COUNT 8
#define TARGET_HALF_HEIGHT 0.55f
#define PLAYER_EYE_OFFSET 1.1f
#define MOVE_SPEED 4.0f
#define JUMP_IMPULSE 3200.0f
#define MAX_RAY_DIST 100.0f

#define FPS_DEBUG_W       (1u << 0)
#define FPS_DEBUG_A       (1u << 1)
#define FPS_DEBUG_S       (1u << 2)
#define FPS_DEBUG_D       (1u << 3)
#define FPS_DEBUG_SPACE   (1u << 4)
#define FPS_DEBUG_CTRL    (1u << 5)
#define FPS_DEBUG_SHIFT   (1u << 6)
#define FPS_DEBUG_ESC     (1u << 7)
#define FPS_DEBUG_BUTTON_L (1u << 8)
#define FPS_DEBUG_BUTTON_R (1u << 9)

typedef struct {
    gphys3d_body_t* body;
    grender3d_mesh_t* mesh;
    int alive;
    int id;
    float pos[3];
    float rot[4];
    float color[4];
} target_t;

typedef struct {
    grender3d_context_t* render;
    gphys3d_world_t* phys;
    gphys3d_body_t* player_body;
    ginput_x11_t* input;
    Display* dpy;
    Window win;

    float yaw;
    float pitch;
    int running;
    int kills;
    int frames;
    int max_frames;
    int headless;
    int debug;
    int debug_dx;
    int debug_dy;
    int focus_pending;
    unsigned int debug_keys;
    unsigned int debug_buttons;

    target_t targets[TARGET_COUNT];
    grender3d_mesh_t* floor_mesh;
    grender3d_mesh_t* target_mesh;
    grender3d_instanced_mesh_t* target_instances;
    grender3d_mesh_t* weapon_mesh;
    int texturing_enabled;
    int target_gmesh_id;
    int weapon_gmesh_id;
    int target_uv;
    int weapon_uv;
    grender3d_texture_t** target_textures;
    int target_texture_count;
    grender3d_texture_t** weapon_textures;
    int weapon_texture_count;

    float player_pos[3];
    float player_rot[4];
    float move_x;
    float move_z;
    int jump;
    int shoot;
    int prev_space;
    int prev_shoot;

    GM_Vec3 props_center;
    GM_Vec3 props_min;
    GM_Vec3 weapon_center;
    GM_Vec3 weapon_min;
    int gmesh_ready;
} fps_state;

static float fps_clamp(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void* fps_read_file(const char* path, size_t* out_size)
{
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    if (size <= 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    void* data = malloc((size_t)size);
    if (!data) { fclose(f); return NULL; }
    if (fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)size;
    return data;
}

/* INIT: adaptar el pool declarativo de gmesh al layout de grender3d. */
static int fps_mesh_from_gmesh(fps_state* s, int id, int white,
                               grender3d_mesh_t** out_mesh,
                               GM_Vec3* out_center, GM_Vec3* out_min, int* out_uv)
{
    const GMELodInfo* info = GME_GetLODInfo(id, 0);
    if (!info || !(info->fmt & GME_VF_POS) || info->stride < 12 ||
        !info->vertCount || !info->indexCount) return 0;
    const uint8_t* src = (const uint8_t*)GME_VertexPtr(id, 0);
    const uint16_t* src_indices = GME_IndexPtr(id, 0);
    if (!src || !src_indices) return 0;

    uint32_t uv_offset = 12;
    if (info->fmt & GME_VF_NORMAL) uv_offset += 12;
    int has_uv = (info->fmt & GME_VF_UV) && info->stride >= uv_offset + 8;
    int use_uv = s->texturing_enabled && has_uv;
    int texture_count = GME_GetTextureCount(id, 0);
    if (use_uv && texture_count > 0) white = 1;
    size_t floats_per_vertex = use_uv ? 9 : 6;

    float* vertices = (float*)malloc((size_t)info->vertCount * floats_per_vertex * sizeof(float));
    int* indices = (int*)malloc((size_t)info->indexCount * sizeof(int));
    if (!vertices || !indices) {
        free(vertices);
        free(indices);
        return 0;
    }

    float mn[3] = { 1e30f, 1e30f, 1e30f };
    float mx[3] = { -1e30f, -1e30f, -1e30f };
    for (uint32_t i = 0; i < info->vertCount; i++) {
        const float* p = (const float*)(src + (size_t)i * info->stride);
        float n[3] = { 0.0f, 1.0f, 0.0f };
        if (info->fmt & GME_VF_NORMAL) {
            const float* normal = (const float*)(src + (size_t)i * info->stride + 12);
            n[0] = normal[0]; n[1] = normal[1]; n[2] = normal[2];
        }
        float cr = 1.0f, cg = 1.0f, cb = 1.0f;
        if (!white) {
            cr = fps_clamp(n[0] * 0.5f + 0.5f, 0.0f, 1.0f);
            cg = fps_clamp(n[1] * 0.5f + 0.5f, 0.0f, 1.0f);
            cb = fps_clamp(n[2] * 0.5f + 0.5f, 0.0f, 1.0f);
        }
        float* dst = vertices + (size_t)i * floats_per_vertex;
        dst[0] = p[0]; dst[1] = p[1]; dst[2] = p[2];
        if (use_uv) {
            dst[3] = cr; dst[4] = cg; dst[5] = cb; dst[6] = 1.0f;
            const float* uv = (const float*)(src + (size_t)i * info->stride + uv_offset);
            dst[7] = uv[0]; dst[8] = uv[1];
        } else {
            dst[3] = cr; dst[4] = cg; dst[5] = cb;
        }
        for (int axis = 0; axis < 3; axis++) {
            if (p[axis] < mn[axis]) mn[axis] = p[axis];
            if (p[axis] > mx[axis]) mx[axis] = p[axis];
        }
    }
    for (uint32_t i = 0; i < info->indexCount; i++) indices[i] = (int)src_indices[i];

    if (use_uv) {
        *out_mesh = grender3d_mesh_create_uv(s->render, vertices, (int)info->vertCount,
                                             indices, (int)info->indexCount);
    } else {
        *out_mesh = grender3d_mesh_create(s->render, vertices, (int)info->vertCount,
                                          indices, (int)info->indexCount);
    }
    free(vertices);
    free(indices);
    if (!*out_mesh) return 0;
    *out_uv = use_uv;
    out_center->x = (mn[0] + mx[0]) * 0.5f;
    out_center->y = (mn[1] + mx[1]) * 0.5f;
    out_center->z = (mn[2] + mx[2]) * 0.5f;
    out_min->x = mn[0]; out_min->y = mn[1]; out_min->z = mn[2];
    printf("asset mesh %d: %u verts, %u indices, fmt=0x%x uv=%d textures=%d materials=%d ranges=%d\n",
           id, info->vertCount, info->indexCount, info->fmt, use_uv, texture_count,
           GME_GetMaterialCount(id, 0), GME_GetMaterialRangeCount(id, 0));
    return 1;
}

static void fps_destroy_texture_array(fps_state* s, grender3d_texture_t** textures, int count)
{
    if (!textures) return;
    if (s->render) {
        for (int i = 0; i < count; i++) {
            if (textures[i]) grender3d_texture_destroy(s->render, textures[i]);
        }
    }
    free(textures);
}

static int fps_create_texture_array(fps_state* s, int id,
                                    grender3d_texture_t*** out, int* out_count)
{
    *out = NULL;
    *out_count = 0;
    if (!s->texturing_enabled) return 1;
    int count = GME_GetTextureCount(id, 0);
    if (count <= 0) return 1;
    grender3d_texture_t** textures = (grender3d_texture_t**)calloc((size_t)count, sizeof(*textures));
    if (!textures) return 0;
    *out = textures;
    *out_count = count;
    for (int i = 0; i < count; i++) {
        const GME_Texture* source = GME_GetTexture(id, 0, i);
        if (!source || !source->rgba8 || source->width <= 0 || source->height <= 0 ||
            !(textures[i] = grender3d_texture_create(s->render, source->rgba8,
                                                     source->width, source->height))) {
            fps_destroy_texture_array(s, textures, count);
            *out = NULL;
            *out_count = 0;
            return 0;
        }
    }
    return 1;
}

static int fps_create_floor(fps_state* s)
{
    const float y = -0.5f;
    const float vertices[] = {
        -50.0f, y, -50.0f, 0.25f, 0.27f, 0.30f,
        -50.0f, y,  50.0f, 0.25f, 0.27f, 0.30f,
         50.0f, y,  50.0f, 0.25f, 0.27f, 0.30f,
         50.0f, y, -50.0f, 0.25f, 0.27f, 0.30f
    };
    const int indices[] = { 0, 1, 2, 0, 2, 3 };
    s->floor_mesh = grender3d_mesh_create(s->render, vertices, 4, indices, 6);
    return s->floor_mesh != NULL;
}

/* INIT: cargar los dos GLB reales y crear los meshes GPU compartidos. */
static int fps_load_assets(fps_state* s)
{
    const char* target_path = "prototypes/fps/assets/props_barriles_cajas.glb";
    const char* weapon_path = "prototypes/fps/assets/weapon_ak47.glb";
    s->target_gmesh_id = -1;
    s->weapon_gmesh_id = -1;
    if (GME_Init() != GME_OK) return 0;
    s->gmesh_ready = 1;

    int target_id = GME_MeshCreate("fps-targets");
    if (target_id < 0) return 0;
    s->target_gmesh_id = target_id;
    size_t size = 0;
    void* data = fps_read_file(target_path, &size);
    if (!data) { fprintf(stderr, "no se pudo leer %s\n", target_path); return 0; }
    int rc = GME_LoadGLB(target_id, 0, data, size);
    free(data);
    if (rc != GME_OK) {
        fprintf(stderr, "GME_LoadGLB(%s): %s\n", target_path, GME_GetError());
        return 0;
    }
    if (!fps_mesh_from_gmesh(s, target_id, 1, &s->target_mesh,
                             &s->props_center, &s->props_min, &s->target_uv)) return 0;
    if (s->target_uv &&
        !fps_create_texture_array(s, target_id, &s->target_textures,
                                  &s->target_texture_count)) return 0;

    int weapon_id = GME_MeshCreate("fps-weapon");
    if (weapon_id < 0) return 0;
    s->weapon_gmesh_id = weapon_id;
    data = fps_read_file(weapon_path, &size);
    if (!data) { fprintf(stderr, "no se pudo leer %s\n", weapon_path); return 0; }
    rc = GME_LoadGLB(weapon_id, 0, data, size);
    free(data);
    if (rc != GME_OK) {
        fprintf(stderr, "GME_LoadGLB(%s): %s\n", weapon_path, GME_GetError());
        return 0;
    }
    if (!fps_mesh_from_gmesh(s, weapon_id, 0, &s->weapon_mesh,
                             &s->weapon_center, &s->weapon_min, &s->weapon_uv)) return 0;
    if (s->weapon_uv &&
        !fps_create_texture_array(s, weapon_id, &s->weapon_textures,
                                  &s->weapon_texture_count)) return 0;

    if (!s->target_uv) {
        s->target_instances = grender3d_instanced_create(s->render, s->target_mesh,
                                                          TARGET_COUNT);
        if (!s->target_instances) return 0;
    }
    return 1;
}

/* INIT: mundo físico, jugador y ocho targets estáticos. */
static int fps_init_physics(fps_state* s)
{
    s->phys = gphys3d_world_create();
    if (!s->phys) return 0;
    if (!gphys3d_add_static_box(s->phys, 50.0f, 0.5f, 50.0f, 0.0f, -1.0f, 0.0f))
        return 0;
    s->player_body = gphys3d_add_dynamic_box(s->phys, 0.3f, 0.9f, 0.3f,
                                              0.0f, 2.0f, 8.0f, 1.0f);
    if (!s->player_body) return 0;

    for (int i = 0; i < TARGET_COUNT; i++) {
        float x = (float)(i % 4) * 4.0f - 6.0f;
        float z = i < 4 ? -4.0f : -8.0f;
        float y = -0.5f + TARGET_HALF_HEIGHT;
        target_t* target = &s->targets[i];
        target->body = gphys3d_add_static_box(s->phys, 0.45f, TARGET_HALF_HEIGHT,
                                               0.45f, x, y, z);
        if (!target->body) return 0;
        target->mesh = s->target_mesh;
        target->alive = 1;
        target->id = i;
        target->pos[0] = x; target->pos[1] = y; target->pos[2] = z;
        target->rot[0] = 0.0f; target->rot[1] = 0.0f;
        target->rot[2] = 0.0f; target->rot[3] = 1.0f;
        target->color[0] = 0.80f; target->color[1] = 0.08f;
        target->color[2] = 0.08f; target->color[3] = 1.0f;
    }
    return 1;
}

static int fps_parse_args(fps_state* s, int argc, char** argv)
{
    s->max_frames = 0;
    s->headless = 0;
    s->debug = 0;
    const char* debug_env = getenv("FPS_DEBUG");
    if (debug_env && !strcmp(debug_env, "1")) s->debug = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--debug")) {
            s->debug = 1;
        } else if (!strcmp(argv[i], "--headless")) {
            s->headless = 1;
        } else if (!strcmp(argv[i], "--once")) {
            s->headless = 1;
            s->max_frames = 1;
        } else if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            char* end = NULL;
            long value = strtol(argv[++i], &end, 10);
            if (!end || *end || value < 0 || value > 1000000000L) return 0;
            s->max_frames = (int)value;
        } else {
            return 0;
        }
    }
    return 1;
}

static void fps_focus_window(fps_state* s)
{
    XWindowAttributes attr;
    if (!XGetWindowAttributes(s->dpy, s->win, &attr) ||
        attr.map_state != IsViewable) return;

    XSetInputFocus(s->dpy, s->win, RevertToParent, CurrentTime);
    XSync(s->dpy, False);
    if (s->debug) {
        Window focused = None;
        int revert_to = RevertToParent;
        XGetInputFocus(s->dpy, &focused, &revert_to);
        fprintf(stderr, "debug: focus=%lu window=%lu\n",
                (unsigned long)focused, (unsigned long)s->win);
    }
    ginput_x11_grab_pointer(s->input);
    s->focus_pending = 0;
}

static int fps_init(fps_state* s)
{
    if (s->headless) {
        s->render = grender3d_init_headless(WIN_W, WIN_H);
    } else {
        s->render = grender3d_init(WIN_W, WIN_H, "ProtoLab FPS MVP");
    }
    if (!s->render) { fprintf(stderr, "grender3d init falló\n"); return 0; }
    s->texturing_enabled = grender3d_enable_texturing(s->render);
    if (!s->texturing_enabled)
        fprintf(stderr, "texturing no disponible; se usará el pipeline de color\n");

    if (!s->headless) {
        s->dpy = grender3d_get_display(s->render);
        s->win = grender3d_get_window(s->render);
        if (!s->dpy || !s->win) { fprintf(stderr, "getters X11 fallaron\n"); return 0; }
        s->input = ginput_x11_create(s->dpy, s->win);
        if (!s->input) { fprintf(stderr, "ginput_x11_create falló\n"); return 0; }
        XMapRaised(s->dpy, s->win);
        XSync(s->dpy, False);
        s->focus_pending = 1;
        fps_focus_window(s);
    }

    if (!fps_create_floor(s) || !fps_load_assets(s) || !fps_init_physics(s)) {
        fprintf(stderr, "inicialización del FPS incompleta\n");
        return 0;
    }
    s->yaw = 0.0f;
    s->pitch = -0.08f;
    s->running = 1;
    printf("modo: %s | frames: %d | targets: %d\n",
           s->headless ? "headless" : "windowed", s->max_frames, TARGET_COUNT);
    printf("crosshair: SKIP (DEF-016; grender3d no expone debug draw)\n");
    return 1;
}

/* INPUT: leer eventos y convertirlos en intenciones del siguiente paso. */
static void fps_input(fps_state* s)
{
    s->debug_dx = 0;
    s->debug_dy = 0;
    if (s->input) {
        if (s->focus_pending) fps_focus_window(s);
        ginput_x11_poll_warp(s->input);
        if (ginput_x11_key_down(s->input, XK_Escape) ||
            ginput_x11_should_quit(s->input) || grender3d_should_quit(s->render)) {
            s->running = 0;
            return;
        }
        int dx = 0, dy = 0;
        ginput_x11_mouse_delta(s->input, &dx, &dy);
        s->debug_dx = dx;
        s->debug_dy = dy;
        s->yaw -= (float)dx * 0.003f;
        s->pitch -= (float)dy * 0.003f;
        s->pitch = fps_clamp(s->pitch, -1.553343f, 1.553343f);

        float forward_x = -sinf(s->yaw), forward_z = -cosf(s->yaw);
        float right_x = cosf(s->yaw), right_z = -sinf(s->yaw);
        s->move_x = 0.0f; s->move_z = 0.0f;
        if (ginput_x11_key_down(s->input, XK_w)) { s->move_x += forward_x; s->move_z += forward_z; }
        if (ginput_x11_key_down(s->input, XK_s)) { s->move_x -= forward_x; s->move_z -= forward_z; }
        if (ginput_x11_key_down(s->input, XK_d)) { s->move_x += right_x; s->move_z += right_z; }
        if (ginput_x11_key_down(s->input, XK_a)) { s->move_x -= right_x; s->move_z -= right_z; }
        float len = sqrtf(s->move_x * s->move_x + s->move_z * s->move_z);
        if (len > 1.0f) { s->move_x /= len; s->move_z /= len; }

        int space = ginput_x11_key_down(s->input, XK_space);
        s->jump = space && !s->prev_space;
        s->prev_space = space;
        int shoot = ginput_x11_mouse_button_down(s->input, 1);
        s->shoot = shoot && !s->prev_shoot;
        s->prev_shoot = shoot;
    } else {
        s->move_x = 0.0f; s->move_z = 0.0f;
        s->jump = 0; s->shoot = 0;
        if (grender3d_should_quit(s->render)) s->running = 0;
    }
}

/* DEBUG: emite solo cambios de teclas, botones o movimiento del mouse. */
static unsigned int fps_debug_key_mask(const fps_state* s)
{
    if (!s->input) return 0;
    unsigned int mask = 0;
    if (ginput_x11_key_down(s->input, XK_w)) mask |= FPS_DEBUG_W;
    if (ginput_x11_key_down(s->input, XK_a)) mask |= FPS_DEBUG_A;
    if (ginput_x11_key_down(s->input, XK_s)) mask |= FPS_DEBUG_S;
    if (ginput_x11_key_down(s->input, XK_d)) mask |= FPS_DEBUG_D;
    if (ginput_x11_key_down(s->input, XK_space)) mask |= FPS_DEBUG_SPACE;
    if (ginput_x11_key_down(s->input, XK_Control_L) ||
        ginput_x11_key_down(s->input, XK_Control_R)) mask |= FPS_DEBUG_CTRL;
    if (ginput_x11_key_down(s->input, XK_Shift_L) ||
        ginput_x11_key_down(s->input, XK_Shift_R)) mask |= FPS_DEBUG_SHIFT;
    if (ginput_x11_key_down(s->input, XK_Escape)) mask |= FPS_DEBUG_ESC;
    return mask;
}

static unsigned int fps_debug_button_mask(const fps_state* s)
{
    if (!s->input) return 0;
    unsigned int mask = 0;
    if (ginput_x11_mouse_button_down(s->input, 1)) mask |= FPS_DEBUG_BUTTON_L;
    if (ginput_x11_mouse_button_down(s->input, 3)) mask |= FPS_DEBUG_BUTTON_R;
    return mask;
}

static void fps_debug_write(fps_state* s, const char* action,
                            unsigned int keys, unsigned int buttons)
{
    fprintf(stderr,
            "event=%s frame=%d keys=[W=%d,A=%d,S=%d,D=%d,Space=%d,Ctrl=%d,Shift=%d,ESC=%d] "
            "mouse_delta=(%d,%d) buttons=[L=%d,R=%d] "
            "player_pos=(%.3f,%.3f,%.3f) yaw=%.4f pitch=%.4f kills=%d\n",
            action, s->frames,
            !!(keys & FPS_DEBUG_W), !!(keys & FPS_DEBUG_A),
            !!(keys & FPS_DEBUG_S), !!(keys & FPS_DEBUG_D),
            !!(keys & FPS_DEBUG_SPACE), !!(keys & FPS_DEBUG_CTRL),
            !!(keys & FPS_DEBUG_SHIFT), !!(keys & FPS_DEBUG_ESC),
            s->debug_dx, s->debug_dy,
            !!(buttons & FPS_DEBUG_BUTTON_L), !!(buttons & FPS_DEBUG_BUTTON_R),
            s->player_pos[0], s->player_pos[1], s->player_pos[2],
            s->yaw, s->pitch, s->kills);
}

static void fps_debug_log(fps_state* s)
{
    if (!s->debug) return;
    unsigned int keys = fps_debug_key_mask(s);
    unsigned int buttons = fps_debug_button_mask(s);
    int key_changed = keys != s->debug_keys;
    int button_changed = buttons != s->debug_buttons;
    int mouse_moved = s->debug_dx != 0 || s->debug_dy != 0;
    if (!key_changed && !button_changed && !mouse_moved) return;

    if (key_changed) fps_debug_write(s, "key", keys, buttons);
    if (button_changed) fps_debug_write(s, "button", keys, buttons);
    if (mouse_moved) fps_debug_write(s, "mouse", keys, buttons);
    s->debug_keys = keys;
    s->debug_buttons = buttons;
    fflush(stderr);
}

/* FÍSICA: conservar Y, aplicar movimiento horizontal, salto y step de Jolt. */
static void fps_physics(fps_state* s)
{
    if (!s->phys || !s->player_body) return;
    float velocity[3] = { 0.0f, 0.0f, 0.0f };
    gphys3d_body_get_linear_velocity(s->player_body, velocity);
    velocity[0] = s->move_x * MOVE_SPEED;
    velocity[2] = s->move_z * MOVE_SPEED;
    gphys3d_body_set_linear_velocity(s->player_body, velocity);
    if (s->jump) {
        const float impulse[3] = { 0.0f, JUMP_IMPULSE, 0.0f };
        gphys3d_body_apply_impulse(s->player_body, impulse);
    }
    s->jump = 0;
    gphys3d_world_step(s->phys, 1.0f / 60.0f);
}

/* SYNC: leer los transforms actuales desde el mundo físico. */
static void fps_sync(fps_state* s)
{
    if (s->player_body)
        gphys3d_body_get_transform(s->player_body, s->player_pos, s->player_rot);
    for (int i = 0; i < TARGET_COUNT; i++) {
        target_t* target = &s->targets[i];
        if (target->body)
            gphys3d_body_get_transform(target->body, target->pos, target->rot);
    }
}

static GM_Vec3 fps_eye(const fps_state* s)
{
    return (GM_Vec3){ s->player_pos[0], s->player_pos[1] + PLAYER_EYE_OFFSET,
                      s->player_pos[2] };
}

static GM_Vec3 fps_forward(const fps_state* s)
{
    float cp = cosf(s->pitch);
    return (GM_Vec3){ -sinf(s->yaw) * cp, sinf(s->pitch), -cosf(s->yaw) * cp };
}

/* SHOOT: descartar el player si el ray.origin queda dentro de su body. */
static gphys3d_raycast_t fps_raycast_no_player(fps_state* s, float from[3], float dir[3])
{
    float origin[3] = { from[0], from[1], from[2] };
    float remaining = MAX_RAY_DIST;
    gphys3d_raycast_t hit;
    memset(&hit, 0, sizeof(hit));
    for (int attempt = 0; attempt < 256 && remaining > 0.0f; attempt++) {
        hit = gphys3d_raycast(s->phys, origin, dir, remaining);
        if (!hit.hit || !hit.body || hit.body != s->player_body) return hit;
        float skip = hit.t + 0.01f;
        origin[0] += dir[0] * skip;
        origin[1] += dir[1] * skip;
        origin[2] += dir[2] * skip;
        remaining -= skip;
    }
    return hit;
}

/* SHOOT: hitscan desde el ojo; el body devuelto identifica el target. */
static void fps_shoot(fps_state* s)
{
    if (!s->shoot) return;
    s->shoot = 0;
    if (!s->phys) return;
    GM_Vec3 eye = fps_eye(s);
    GM_Vec3 direction = fps_forward(s);
    float from[3] = { eye.x, eye.y, eye.z };
    float dir[3] = { direction.x, direction.y, direction.z };
    gphys3d_raycast_t hit = fps_raycast_no_player(s, from, dir);
    if (!hit.hit || !hit.body || hit.body == s->player_body) return;
    for (int i = 0; i < TARGET_COUNT; i++) {
        target_t* target = &s->targets[i];
        if (target->alive && target->body == hit.body) {
            target->alive = 0;
            target->color[0] = 0.35f; target->color[1] = 0.35f;
            target->color[2] = 0.35f; target->color[3] = 1.0f;
            s->kills++;
            printf("kills=%d\n", s->kills);
            fflush(stdout);
            break;
        }
    }
}

/* RENDER: dibuja los rangos de material de un asset gmesh. */
static void fps_draw_asset(fps_state* s, int gmesh_id, int use_uv,
                           grender3d_mesh_t* mesh,
                           grender3d_texture_t** textures, int texture_count,
                           const float* view, const float* proj, const float* model,
                           const float tint[4])
{
    const GMELodInfo* info = GME_GetLODInfo(gmesh_id, 0);
    if (!mesh || !info) return;
    if (!use_uv) {
        grender3d_draw_mesh(s->render, mesh, view, proj, model);
        return;
    }

    int range_count = GME_GetMaterialRangeCount(gmesh_id, 0);
    const GME_MaterialRange* ranges = GME_GetMaterialRanges(gmesh_id, 0);
    if (range_count <= 0 || !ranges) {
        grender3d_draw_mesh_textured_tinted(s->render, mesh, NULL, view, proj, model,
                                            tint, 0, (int)info->indexCount);
        return;
    }
    for (int i = 0; i < range_count; i++) {
        const GME_MaterialRange* range = &ranges[i];
        int texture_id = range->material_id >= 0
            ? GME_GetMaterialTexture(gmesh_id, 0, range->material_id) : -1;
        grender3d_texture_t* texture = NULL;
        if (textures && texture_id >= 0 && texture_id < texture_count)
            texture = textures[texture_id];
        grender3d_draw_mesh_textured_tinted(s->render, mesh, texture, view, proj, model,
                                            tint, range->index_start, range->index_count);
    }
}

/* RENDER: suelo, targets instanciados y viewmodel relativo a la cámara. */
static void fps_render(fps_state* s)
{
    GM_Vec3 eye = fps_eye(s);
    GM_Vec3 forward = fps_forward(s);
    GM_Vec3 at = GM_Vec3Add(eye, forward);
    GM_Mat4 view = GM_Mat4LookAt(eye, at, (GM_Vec3){ 0.0f, 1.0f, 0.0f });
    int width = WIN_W, height = WIN_H;
    grender3d_get_size(s->render, &width, &height);
    GM_Mat4 proj = GM_Mat4Persp(60.0f * FPS_PI / 180.0f,
                                (float)width / (float)height, 0.1f, 100.0f);
    GM_Mat4 identity = GM_Mat4Identity();

    grender3d_begin_frame(s->render);
    grender3d_draw_mesh(s->render, s->floor_mesh, view.m, proj.m, identity.m);

    float instances[TARGET_COUNT * GRENDER3D_INSTANCE_FLOATS];
    for (int i = 0; i < TARGET_COUNT; i++) {
        target_t* target = &s->targets[i];
        GM_Vec3 base = { target->pos[0], target->pos[1] - TARGET_HALF_HEIGHT,
                         target->pos[2] };
        GM_Mat4 model = GM_Mat4Translate(base);
        GM_Mat4 fixed_rotation = GM_Mat4RotX(-FPS_PI * 0.5f);
        model = GM_Mat4Mul(&model, &fixed_rotation);
        GM_Quat q = { target->rot[0], target->rot[1], target->rot[2], target->rot[3] };
        GM_Mat4 body_rotation = GM_Mat4RotQuat(&q);
        model = GM_Mat4Mul(&model, &body_rotation);
        GM_Mat4 center = GM_Mat4Translate((GM_Vec3){
            -s->props_center.x, -s->props_center.y, -s->props_min.z });
        model = GM_Mat4Mul(&model, &center);
        if (s->target_uv) {
            fps_draw_asset(s, s->target_gmesh_id, s->target_uv, s->target_mesh,
                           s->target_textures, s->target_texture_count,
                           view.m, proj.m, model.m, target->color);
        } else {
            float* slot = instances + i * GRENDER3D_INSTANCE_FLOATS;
            memcpy(slot, model.m, 16 * sizeof(float));
            memcpy(slot + 16, target->color, 4 * sizeof(float));
        }
    }
    if (!s->target_uv)
        grender3d_draw_mesh_instanced(s->render, s->target_instances,
                                      view.m, proj.m, instances, TARGET_COUNT);

    GM_Mat4 inverse_view;
    if (!GM_Mat4InvertRigid(&view, &inverse_view)) inverse_view = GM_Mat4Identity();
    GM_Mat4 weapon_model = inverse_view;
    GM_Mat4 offset = GM_Mat4Translate((GM_Vec3){ 0.2f, -0.2f, -0.5f });
    weapon_model = GM_Mat4Mul(&weapon_model, &offset);
    GM_Mat4 scale = GM_Mat4Scale((GM_Vec3){ 0.1f, 0.1f, 0.1f });
    weapon_model = GM_Mat4Mul(&weapon_model, &scale);
    GM_Mat4 weapon_rotation = GM_Mat4RotY(FPS_PI * 0.5f);
    weapon_model = GM_Mat4Mul(&weapon_model, &weapon_rotation);
    GM_Mat4 weapon_center = GM_Mat4Translate((GM_Vec3){
        -s->weapon_center.x, -s->weapon_center.y, -s->weapon_center.z });
    weapon_model = GM_Mat4Mul(&weapon_model, &weapon_center);
    const float weapon_tint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    fps_draw_asset(s, s->weapon_gmesh_id, s->weapon_uv, s->weapon_mesh,
                   s->weapon_textures, s->weapon_texture_count,
                   view.m, proj.m, weapon_model.m, weapon_tint);
    grender3d_end_frame(s->render);
}

/* HUD: no hay texto renderizado; kills va a stdout. */
static void fps_hud(fps_state* s)
{
    if (!s->debug && s->frames % 60 == 0) {
        printf("kills=%d\n", s->kills);
        fflush(stdout);
    }
}

/* SHUTDOWN: liberar en orden input, meshes GPU, render, física y gmesh. */
static void fps_shutdown(fps_state* s)
{
    if (s->input) {
        ginput_x11_ungrab_pointer(s->input);
        ginput_x11_destroy(s->input);
        s->input = NULL;
    }
    if (s->render) {
        fps_destroy_texture_array(s, s->target_textures, s->target_texture_count);
        s->target_textures = NULL;
        s->target_texture_count = 0;
        fps_destroy_texture_array(s, s->weapon_textures, s->weapon_texture_count);
        s->weapon_textures = NULL;
        s->weapon_texture_count = 0;
        if (s->target_instances) {
            grender3d_instanced_destroy(s->render, s->target_instances);
            s->target_instances = NULL;
        }
        if (s->target_mesh) {
            grender3d_mesh_destroy(s->render, s->target_mesh);
            s->target_mesh = NULL;
        }
        if (s->weapon_mesh) {
            grender3d_mesh_destroy(s->render, s->weapon_mesh);
            s->weapon_mesh = NULL;
        }
        if (s->floor_mesh) {
            grender3d_mesh_destroy(s->render, s->floor_mesh);
            s->floor_mesh = NULL;
        }
        grender3d_shutdown(s->render);
        s->render = NULL;
    }
    if (s->phys) {
        gphys3d_world_destroy(s->phys);
        s->phys = NULL;
    }
    if (s->gmesh_ready) {
        GME_Shutdown();
        s->gmesh_ready = 0;
    }
    s->player_body = NULL;
    s->dpy = NULL;
    s->win = 0;
}

int main(int argc, char** argv)
{
    fps_state state;
    memset(&state, 0, sizeof(state));
    if (!fps_parse_args(&state, argc, argv)) {
        fprintf(stderr, "uso: %s [--headless] [--once] [--debug] [--frames N]\n", argv[0]);
        return 2;
    }

    int ok = fps_init(&state);
    if (ok) {
        while (state.running && (state.max_frames == 0 || state.frames < state.max_frames)) {
            fps_input(&state);
            if (!state.running) {
                fps_debug_log(&state);
                break;
            }
            fps_physics(&state);
            fps_sync(&state);
            fps_shoot(&state);
            fps_debug_log(&state);
            fps_render(&state);
            fps_hud(&state);
            state.frames++;
        }
        if (state.headless) {
            unsigned char pixel[4] = { 0, 0, 0, 0 };
            if (grender3d_read_pixel(state.render, WIN_W / 2, WIN_H / 2, pixel) == 0)
                printf("pixel central: RGBA(%u,%u,%u,%u)\n",
                       pixel[0], pixel[1], pixel[2], pixel[3]);
            printf("player pos: %.3f, %.3f, %.3f\n",
                   state.player_pos[0], state.player_pos[1], state.player_pos[2]);
        }
    }
    fps_shutdown(&state);
    return ok ? 0 : 1;
}
