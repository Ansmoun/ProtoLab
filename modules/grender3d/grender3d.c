/* grender3d.c — Implementación: wrapper sobre sokol_gfx con window/contexto GLX raw.
 *
 * Compilación: Requires X11 + GL headers y libs del sistema.
 * Backend sokol: SOKOL_GLCORE (desktop OpenGL, llvmpipe 4.5 en sandbox).
 */
#include "grender3d.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Debe definirse ANTES de cualquier include GL para que gl.h/glext.h
 * declaren los prototypes de funciones de extensión (requerido por sokol). */
#define GL_GLEXT_PROTOTYPES

/* --- X11 / GLX (ventana + contexto, backend windowed) --- */
#include <X11/Xlib.h>
#include <GL/glx.h>

/* --- EGL (contexto headless, backend headless) --- */
#include <EGL/egl.h>
#include <EGL/eglext.h>

/* --- sokol_gfx: implementación header-only, backend desktop GL --- */
#define SOKOL_GFX_IMPL
#define SOKOL_GLCORE
#include "sokol_gfx.h"

/* ========================================================================
 * Shaders manual (Opción B — sin sokol-shdc).
 * GLSL #version 330 core (desktop GL core, compatible con llvmpipe 4.5).
 * Attribute names deben coincidir con sg_shader_desc.attrs[].name.
 * ====================================================================== */

static const char* GR_VS_SOURCE =
    "#version 330 core\n"
    "in vec3 pos;\n"
    "in vec3 color;\n"
    "uniform mat4 mvp;\n"
    "out vec3 v_color;\n"
    "void main() {\n"
    "    gl_Position = mvp * vec4(pos, 1.0);\n"
    "    v_color = color;\n"
    "}\n";

static const char* GR_FS_SOURCE =
    "#version 330 core\n"
    "in vec3 v_color;\n"
    "layout(location=0) out vec4 frag_color;\n"
    "void main() {\n"
    "    frag_color = vec4(v_color, 1.0);\n"
    "}\n";

static const char* GR_INSTANCE_VS_SOURCE =
    "#version 330 core\n"
    "in vec3 pos;\n"
    "in vec3 color;\n"
    "in vec4 instance_model_0;\n"
    "in vec4 instance_model_1;\n"
    "in vec4 instance_model_2;\n"
    "in vec4 instance_model_3;\n"
    "in vec4 instance_color;\n"
    "uniform mat4 view_proj;\n"
    "out vec4 v_color;\n"
    "void main() {\n"
    "    mat4 model = mat4(instance_model_0, instance_model_1, instance_model_2, instance_model_3);\n"
    "    gl_Position = view_proj * model * vec4(pos, 1.0);\n"
    "    v_color = vec4(color * instance_color.rgb, instance_color.a);\n"
    "}\n";

static const char* GR_INSTANCE_FS_SOURCE =
    "#version 330 core\n"
    "in vec4 v_color;\n"
    "layout(location=0) out vec4 frag_color;\n"
    "void main() {\n"
    "    frag_color = v_color;\n"
    "}\n";

static const char* GR_TEXTURE_VS_SOURCE =
    "#version 330 core\n"
    "in vec3 pos;\n"
    "in vec4 color;\n"
    "in vec2 uv;\n"
    "uniform mat4 mvp;\n"
    "uniform vec4 tint;\n"
    "out vec4 v_color;\n"
    "out vec2 v_uv;\n"
    "void main() {\n"
    "    gl_Position = mvp * vec4(pos, 1.0);\n"
    "    v_color = color * tint;\n"
    "    v_uv = uv;\n"
    "}\n";

static const char* GR_TEXTURE_FS_SOURCE =
    "#version 330 core\n"
    "in vec4 v_color;\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D tex;\n"
    "layout(location=0) out vec4 frag_color;\n"
    "void main() {\n"
    "    frag_color = texture(tex, v_uv) * v_color;\n"
    "}\n";

/* ========================================================================
 * Estructuras internas
 * ====================================================================== */

struct grender3d_context_s {
    int        backend;      /* 0=windowed (GLX), 1=headless (EGL+FBO) */
    int        width;
    int        height;
    int        should_quit;
    int        initialized;

    /* Backend windowed (X11/GLX) */
    Display* display;
    Window   window;
    GLXContext glx_ctx;

    /* Backend headless (EGL surfaceless + FBO) */
    EGLDisplay egl_display;
    EGLContext egl_ctx;
    GLuint     fbo;
    GLuint     fbo_color;
    GLuint     fbo_depth;

    sg_pipeline pipeline;
    sg_shader   shader;
    sg_pipeline instanced_pipeline;
    sg_shader   instanced_shader;
    sg_pipeline textured_pipeline;
    sg_shader   textured_shader;
    int         texturing_enabled;
    grender3d_texture_t* fallback_texture;
};

struct grender3d_mesh_s {
    sg_buffer vbuf;
    sg_buffer ibuf;
    int       icount;
    int       has_uv;
};

struct grender3d_texture_s {
    sg_image  image;
    sg_sampler sampler;
    sg_view   view;
};

struct grender3d_instanced_mesh_s {
    sg_buffer           instance_buffer;
    grender3d_mesh_t*   base_mesh;
    int                 max_instances;
};

/* Vertex stride: pos(3f) + color(3f) = 6 floats = 24 bytes */
#define GR_VERTEX_STRIDE 24
#define GR_UV_VERTEX_STRIDE 36

static void gr_mat4_mul(float* out, const float* a, const float* b)
{
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            out[c*4+r] = 0.0f;
            for (int k = 0; k < 4; k++)
                out[c*4+r] += a[k*4+r] * b[c*4+k];
        }
    }
}

/* ========================================================================
 * X11 / GLX helpers
 * ====================================================================== */

static int gr_x11_init(grender3d_context_t* ctx, int width, int height, const char* title)
{
    ctx->display = XOpenDisplay(NULL);
    if (!ctx->display) {
        fprintf(stderr, "grender3d: no se pudo abrir DISPLAY\n");
        return 0;
    }

    int screen = DefaultScreen(ctx->display);
    int fb_attrs[] = {
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER, True,
        None
    };
    int fb_count = 0;
    GLXFBConfig* fb_configs = glXChooseFBConfig(ctx->display, screen, fb_attrs, &fb_count);
    if (!fb_configs || fb_count == 0) {
        if (fb_configs) XFree(fb_configs);
        fprintf(stderr, "grender3d: glXChooseFBConfig falló\n");
        return 0;
    }
    GLXFBConfig fb_config = fb_configs[0];
    XVisualInfo* vi = glXGetVisualFromFBConfig(ctx->display, fb_config);
    if (!vi) {
        XFree(fb_configs);
        fprintf(stderr, "grender3d: glXGetVisualFromFBConfig falló\n");
        return 0;
    }

    PFNGLXCREATECONTEXTATTRIBSARBPROC create_context_attribs =
        (PFNGLXCREATECONTEXTATTRIBSARBPROC)glXGetProcAddressARB(
            (const GLubyte*)"glXCreateContextAttribsARB");
    if (!create_context_attribs) {
        XFree(fb_configs);
        XFree(vi);
        fprintf(stderr, "grender3d: glXCreateContextAttribsARB no disponible\n");
        return 0;
    }
    int context_attrs[] = {
        GLX_CONTEXT_MAJOR_VERSION_ARB, 3,
        GLX_CONTEXT_MINOR_VERSION_ARB, 3,
        GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
        None
    };
    ctx->glx_ctx = create_context_attribs(ctx->display, fb_config, NULL, True, context_attrs);
    XFree(fb_configs);
    if (!ctx->glx_ctx) {
        XFree(vi);
        fprintf(stderr, "grender3d: glXCreateContextAttribsARB falló\n");
        return 0;
    }

    Window root = RootWindow(ctx->display, vi->screen);
    XSetWindowAttributes swa;
    memset(&swa, 0, sizeof(swa));
    swa.colormap = XCreateColormap(ctx->display, root, vi->visual, AllocNone);
    swa.event_mask = StructureNotifyMask | ExposureMask | KeyPressMask;

    ctx->window = XCreateWindow(ctx->display, root, 0, 0, width, height, 0,
                                vi->depth, InputOutput, vi->visual,
                                CWColormap | CWEventMask, &swa);
    if (!ctx->window) {
        fprintf(stderr, "grender3d: XCreateWindow falló\n");
        return 0;
    }

    XStoreName(ctx->display, ctx->window, title ? title : "grender3d");

    /* WM_DELETE_WINDOW para cierre limpio */
    Atom wm_delete = XInternAtom(ctx->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(ctx->display, ctx->window, &wm_delete, 1);

    XMapWindow(ctx->display, ctx->window);

    if (!glXMakeCurrent(ctx->display, ctx->window, ctx->glx_ctx)) {
        fprintf(stderr, "grender3d: glXMakeCurrent falló\n");
        return 0;
    }

    ctx->width  = width;
    ctx->height = height;
    return 1;
}

static void gr_x11_shutdown(grender3d_context_t* ctx)
{
    if (ctx->display) {
        glXMakeCurrent(ctx->display, None, NULL);
        if (ctx->glx_ctx) glXDestroyContext(ctx->display, ctx->glx_ctx);
        if (ctx->window)  XDestroyWindow(ctx->display, ctx->window);
        XCloseDisplay(ctx->display);
        ctx->display = NULL;
    }
}

/* Backend headless: EGL surfaceless + FBO offscreen (sin X11). */
static int gr_headless_init(grender3d_context_t* ctx, int width, int height)
{
    PFNEGLGETPLATFORMDISPLAYEXTPROC gpd =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    if (!gpd) { fprintf(stderr, "grender3d: no eglGetPlatformDisplayEXT\n"); return 0; }

    ctx->egl_display = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
    if (ctx->egl_display == EGL_NO_DISPLAY) {
        fprintf(stderr, "grender3d: EGL surfaceless display falló\n");
        return 0;
    }
    EGLint maj, min;
    if (!eglInitialize(ctx->egl_display, &maj, &min)) {
        fprintf(stderr, "grender3d: eglInitialize falló\n");
        return 0;
    }
    eglBindAPI(EGL_OPENGL_API);

    EGLint cfgAttrs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
                          EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
    EGLConfig config; EGLint ncfg = 0;
    if (!eglChooseConfig(ctx->egl_display, cfgAttrs, &config, 1, &ncfg) || ncfg == 0) {
        fprintf(stderr, "grender3d: eglChooseConfig falló\n");
        return 0;
    }
    EGLint ctxAttrs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };
    ctx->egl_ctx = eglCreateContext(ctx->egl_display, config, EGL_NO_CONTEXT, ctxAttrs);
    if (ctx->egl_ctx == EGL_NO_CONTEXT) {
        fprintf(stderr, "grender3d: eglCreateContext falló\n");
        return 0;
    }
    if (!eglMakeCurrent(ctx->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx->egl_ctx)) {
        fprintf(stderr, "grender3d: eglMakeCurrent falló\n");
        return 0;
    }

    /* FBO offscreen: texture color + renderbuffer depth */
    glGenTextures(1, &ctx->fbo_color);
    glBindTexture(GL_TEXTURE_2D, ctx->fbo_color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glGenRenderbuffers(1, &ctx->fbo_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, ctx->fbo_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);

    glGenFramebuffers(1, &ctx->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, ctx->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ctx->fbo_color, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, ctx->fbo_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "grender3d: FBO incomplete\n");
        return 0;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    ctx->width  = width;
    ctx->height = height;
    ctx->backend = 1;
    return 1;
}

static void gr_headless_shutdown(grender3d_context_t* ctx)
{
    if (ctx->egl_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(ctx->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (ctx->fbo)      glDeleteFramebuffers(1, &ctx->fbo);
        if (ctx->fbo_color) glDeleteTextures(1, &ctx->fbo_color);
        if (ctx->fbo_depth) glDeleteRenderbuffers(1, &ctx->fbo_depth);
        if (ctx->egl_ctx)  eglDestroyContext(ctx->egl_display, ctx->egl_ctx);
        eglTerminate(ctx->egl_display);
        ctx->egl_display = EGL_NO_DISPLAY;
    }
}

static void gr_query_size(const grender3d_context_t* ctx, int* width, int* height)
{
    *width = ctx->width;
    *height = ctx->height;
    if (ctx->backend == 0 && ctx->display && ctx->window) {
        XWindowAttributes attr;
        if (XGetWindowAttributes(ctx->display, ctx->window, &attr) &&
            attr.width > 0 && attr.height > 0) {
            *width = attr.width;
            *height = attr.height;
        }
    }
}

static void gr_update_size(grender3d_context_t* ctx)
{
    int width, height;
    gr_query_size(ctx, &width, &height);
    if (width > 0 && height > 0) {
        ctx->width = width;
        ctx->height = height;
    }
}

/* Consume solo eventos de cierre; preserva input para ginput_x11. */
static void gr_x11_pump(grender3d_context_t* ctx)
{
    if (!ctx->display) return;
    XEvent ev;
    while (XCheckTypedWindowEvent(ctx->display, ctx->window, ClientMessage, &ev)) {
        Atom wm_delete = XInternAtom(ctx->display, "WM_DELETE_WINDOW", False);
        if ((Atom)ev.xclient.data.l[0] == wm_delete)
            ctx->should_quit = 1;
    }
    while (XCheckTypedWindowEvent(ctx->display, ctx->window, DestroyNotify, &ev))
        ctx->should_quit = 1;
}

/* ========================================================================
 * sokol_gfx: shader + pipeline (compartidos por el contexto)
 * ====================================================================== */

static int gr_make_shader_pipeline(grender3d_context_t* ctx)
{
    /* Shader con uniform mat4 mvp y attrs pos/color (API sokol reciente) */
    sg_shader_desc sd = {0};
    sd.vertex_func.source   = GR_VS_SOURCE;
    sd.fragment_func.source = GR_FS_SOURCE;
    sd.uniform_blocks[0].stage = SG_SHADERSTAGE_VERTEX;
    sd.uniform_blocks[0].size  = 64; /* sizeof(mat4) */
    sd.uniform_blocks[0].glsl_uniforms[0].type     = SG_UNIFORMTYPE_MAT4;
    sd.uniform_blocks[0].glsl_uniforms[0].glsl_name = "mvp";
    sd.attrs[0].glsl_name = "pos";
    sd.attrs[1].glsl_name = "color";

    ctx->shader = sg_make_shader(&sd);
    if (ctx->shader.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_shader falló\n");
        return 0;
    }

    sg_pipeline_desc pd = {0};
    pd.shader = ctx->shader;
    pd.layout.buffers[0].stride = GR_VERTEX_STRIDE;
    pd.layout.attrs[0].offset = 0;  /* pos: 3 floats */
    pd.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
    pd.layout.attrs[1].offset = 12; /* color: 3 floats */
    pd.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT3;
    pd.depth.pixel_format = SG_PIXELFORMAT_DEPTH;
    pd.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    pd.depth.write_enabled = true;
    pd.cull_mode = SG_CULLMODE_BACK;
    pd.face_winding = SG_FACEWINDING_CCW;
    pd.index_type = SG_INDEXTYPE_UINT32; /* pipeline compartido: siempre u32 */
    pd.colors[0].pixel_format = SG_PIXELFORMAT_RGBA8;

    ctx->pipeline = sg_make_pipeline(&pd);
    if (ctx->pipeline.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_pipeline falló\n");
        return 0;
    }
    return 1;
}

/* ========================================================================
 * API pública
 * ====================================================================== */

static int gr_ensure_instanced_pipeline(grender3d_context_t* ctx)
{
    if (ctx->instanced_pipeline.id != SG_INVALID_ID) return 1;

    sg_shader_desc sd = {0};
    sd.vertex_func.source   = GR_INSTANCE_VS_SOURCE;
    sd.fragment_func.source = GR_INSTANCE_FS_SOURCE;
    sd.uniform_blocks[0].stage = SG_SHADERSTAGE_VERTEX;
    sd.uniform_blocks[0].size  = 64;
    sd.uniform_blocks[0].glsl_uniforms[0].type     = SG_UNIFORMTYPE_MAT4;
    sd.uniform_blocks[0].glsl_uniforms[0].glsl_name = "view_proj";
    sd.attrs[0].glsl_name = "pos";
    sd.attrs[1].glsl_name = "color";
    sd.attrs[2].glsl_name = "instance_model_0";
    sd.attrs[3].glsl_name = "instance_model_1";
    sd.attrs[4].glsl_name = "instance_model_2";
    sd.attrs[5].glsl_name = "instance_model_3";
    sd.attrs[6].glsl_name = "instance_color";

    ctx->instanced_shader = sg_make_shader(&sd);
    if (ctx->instanced_shader.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_shader instanced falló\n");
        return 0;
    }

    sg_pipeline_desc pd = {0};
    pd.shader = ctx->instanced_shader;
    pd.layout.buffers[0].stride = GR_VERTEX_STRIDE;
    pd.layout.buffers[0].step_func = SG_VERTEXSTEP_PER_VERTEX;
    pd.layout.buffers[1].stride = GRENDER3D_INSTANCE_STRIDE;
    pd.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE;
    pd.layout.buffers[1].step_rate = 1;
    pd.layout.attrs[0].offset = 0;
    pd.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
    pd.layout.attrs[1].offset = 12;
    pd.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT3;
    for (int i = 0; i < 4; i++) {
        pd.layout.attrs[2+i].buffer_index = 1;
        pd.layout.attrs[2+i].offset = i * 16;
        pd.layout.attrs[2+i].format = SG_VERTEXFORMAT_FLOAT4;
    }
    pd.layout.attrs[6].buffer_index = 1;
    pd.layout.attrs[6].offset = 64;
    pd.layout.attrs[6].format = SG_VERTEXFORMAT_FLOAT4;
    pd.depth.pixel_format = SG_PIXELFORMAT_DEPTH;
    pd.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    pd.depth.write_enabled = true;
    pd.cull_mode = SG_CULLMODE_BACK;
    pd.face_winding = SG_FACEWINDING_CCW;
    pd.index_type = SG_INDEXTYPE_UINT32;
    pd.colors[0].pixel_format = SG_PIXELFORMAT_RGBA8;

    ctx->instanced_pipeline = sg_make_pipeline(&pd);
    if (ctx->instanced_pipeline.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_pipeline instanced falló\n");
        sg_destroy_shader(ctx->instanced_shader);
        ctx->instanced_shader.id = SG_INVALID_ID;
        return 0;
    }
    return 1;
}

/* Setup sokol_gfx + shader/pipeline (compartido por ambos backends).
 * Debe llamarse con el contexto GL ya current. */
static int gr_sokol_setup(grender3d_context_t* ctx)
{
    sg_desc desc = {0};
    desc.environment.defaults.color_format = SG_PIXELFORMAT_RGBA8;
    desc.environment.defaults.depth_format = SG_PIXELFORMAT_DEPTH;
    desc.environment.defaults.sample_count = 1;
    sg_setup(&desc);
    if (!sg_isvalid()) {
        fprintf(stderr, "grender3d: sg_setup falló\n");
        return 0;
    }
    if (!gr_make_shader_pipeline(ctx)) {
        sg_shutdown();
        return 0;
    }
    ctx->initialized = 1;
    return 1;
}

grender3d_context_t* grender3d_init(int width, int height, const char* title)
{
    grender3d_context_t* ctx = (grender3d_context_t*)calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    ctx->backend = 0; /* windowed */
    ctx->egl_display = EGL_NO_DISPLAY;

    if (!gr_x11_init(ctx, width, height, title)) {
        gr_x11_shutdown(ctx);
        free(ctx);
        return NULL;
    }
    if (!gr_sokol_setup(ctx)) {
        gr_x11_shutdown(ctx);
        free(ctx);
        return NULL;
    }
    return ctx;
}

grender3d_context_t* grender3d_init_headless(int width, int height)
{
    grender3d_context_t* ctx = (grender3d_context_t*)calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    ctx->backend = 1; /* headless */
    ctx->egl_display = EGL_NO_DISPLAY;

    if (!gr_headless_init(ctx, width, height)) {
        gr_headless_shutdown(ctx);
        free(ctx);
        return NULL;
    }
    if (!gr_sokol_setup(ctx)) {
        gr_headless_shutdown(ctx);
        free(ctx);
        return NULL;
    }
    return ctx;
}

void grender3d_shutdown(grender3d_context_t* ctx)
{
    if (!ctx) return;
    if (ctx->initialized) {
        if (ctx->textured_pipeline.id != SG_INVALID_ID) sg_destroy_pipeline(ctx->textured_pipeline);
        if (ctx->textured_shader.id != SG_INVALID_ID) sg_destroy_shader(ctx->textured_shader);
        if (ctx->fallback_texture) {
            grender3d_texture_destroy(ctx, ctx->fallback_texture);
            ctx->fallback_texture = NULL;
        }
        if (ctx->instanced_pipeline.id != SG_INVALID_ID) sg_destroy_pipeline(ctx->instanced_pipeline);
        if (ctx->instanced_shader.id   != SG_INVALID_ID) sg_destroy_shader(ctx->instanced_shader);
        if (ctx->pipeline.id != SG_INVALID_ID) sg_destroy_pipeline(ctx->pipeline);
        if (ctx->shader.id   != SG_INVALID_ID) sg_destroy_shader(ctx->shader);
        sg_shutdown();
    }
    if (ctx->backend == 1) gr_headless_shutdown(ctx);
    else                   gr_x11_shutdown(ctx);
    free(ctx);
}

int grender3d_read_pixel(grender3d_context_t* ctx, int x, int y, unsigned char* rgba)
{
    if (!ctx || ctx->backend != 1 || !rgba) return -1;
    glBindFramebuffer(GL_FRAMEBUFFER, ctx->fbo);
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return 0;
}

int grender3d_should_quit(const grender3d_context_t* ctx)
{
    return ctx ? ctx->should_quit : 1;
}

void grender3d_begin_frame(grender3d_context_t* ctx)
{
    if (!ctx || !ctx->initialized) return;

    gr_update_size(ctx);
    sg_swapchain sw = {0};
    sw.width         = ctx->width;
    sw.height        = ctx->height;
    sw.sample_count  = 1;
    sw.color_format  = SG_PIXELFORMAT_RGBA8;
    sw.depth_format  = SG_PIXELFORMAT_DEPTH;
    /* Windowed: framebuffer 0 (default). Headless: FBO offscreen propio. */
    sw.gl.framebuffer = (ctx->backend == 1) ? ctx->fbo : 0;

    sg_pass_action action = {0};
    action.colors[0].load_action = SG_LOADACTION_CLEAR;
    action.colors[0].clear_value = (sg_color){ 0.15f, 0.17f, 0.20f, 1.0f };
    action.depth.load_action = SG_LOADACTION_CLEAR;
    action.depth.clear_value = 1.0f;

    sg_pass pass = {0};
    pass.action    = action;
    pass.swapchain = sw;
    sg_begin_pass(&pass);
}

void grender3d_end_frame(grender3d_context_t* ctx)
{
    if (!ctx || !ctx->initialized) return;
    sg_end_pass();
    sg_commit();
    if (ctx->backend == 0 && ctx->display) {
        glXSwapBuffers(ctx->display, ctx->window);
        gr_x11_pump(ctx);
    }
    /* Headless: no swap, no X11 pump — el FBO retains el resultado. */
}

static grender3d_mesh_t* gr_mesh_create(grender3d_context_t* ctx,
                                        const float* vertices, int vcount,
                                        const int* indices, int icount, int has_uv)
{
    if (!ctx || !ctx->initialized || !vertices || !indices || vcount <= 0 || icount <= 0)
        return NULL;

    grender3d_mesh_t* mesh = (grender3d_mesh_t*)calloc(1, sizeof(*mesh));
    if (!mesh) return NULL;
    mesh->has_uv = has_uv;
    size_t stride = has_uv ? GR_UV_VERTEX_STRIDE : GR_VERTEX_STRIDE;

    sg_buffer_desc vb = {0};
    vb.size = (size_t)vcount * stride;
    vb.data.ptr = vertices;
    vb.data.size = vb.size;
    vb.usage.vertex_buffer = true;
    mesh->vbuf = sg_make_buffer(&vb);
    if (mesh->vbuf.id == SG_INVALID_ID) { free(mesh); return NULL; }

    unsigned int* idx32 = (unsigned int*)malloc((size_t)icount * sizeof(unsigned int));
    if (!idx32) { sg_destroy_buffer(mesh->vbuf); free(mesh); return NULL; }
    for (int i = 0; i < icount; i++) {
        if (indices[i] < 0) { free(idx32); sg_destroy_buffer(mesh->vbuf); free(mesh); return NULL; }
        idx32[i] = (unsigned int)indices[i];
    }
    sg_buffer_desc ib = {0};
    ib.size = (size_t)icount * sizeof(unsigned int);
    ib.data.ptr = idx32;
    ib.data.size = ib.size;
    ib.usage.index_buffer = true;
    mesh->ibuf = sg_make_buffer(&ib);
    free(idx32);
    if (mesh->ibuf.id == SG_INVALID_ID) {
        sg_destroy_buffer(mesh->vbuf);
        free(mesh);
        return NULL;
    }

    mesh->icount = icount;
    return mesh;
}

grender3d_mesh_t* grender3d_mesh_create(grender3d_context_t* ctx,
                                        const float* vertices, int vcount,
                                        const int* indices, int icount)
{
    return gr_mesh_create(ctx, vertices, vcount, indices, icount, 0);
}

grender3d_mesh_t* grender3d_mesh_create_uv(grender3d_context_t* ctx,
                                           const float* vertices, int vcount,
                                           const int* indices, int icount)
{
    return gr_mesh_create(ctx, vertices, vcount, indices, icount, 1);
}

void grender3d_mesh_destroy(grender3d_context_t* ctx, grender3d_mesh_t* mesh)
{
    (void)ctx;
    if (!mesh) return;
    if (mesh->vbuf.id != SG_INVALID_ID) sg_destroy_buffer(mesh->vbuf);
    if (mesh->ibuf.id != SG_INVALID_ID) sg_destroy_buffer(mesh->ibuf);
    free(mesh);
}

grender3d_texture_t* grender3d_texture_create(grender3d_context_t* ctx,
                                              const uint8_t* rgba8,
                                              int width, int height)
{
    if (!ctx || !ctx->initialized || !rgba8 || width <= 0 || height <= 0) return NULL;
    if ((size_t)width > ((size_t)-1) / (size_t)height ||
        (size_t)width * (size_t)height > ((size_t)-1) / 4) return NULL;

    grender3d_texture_t* texture = (grender3d_texture_t*)calloc(1, sizeof(*texture));
    if (!texture) return NULL;
    size_t size = (size_t)width * (size_t)height * 4;
    sg_image_desc image_desc = {0};
    image_desc.type = SG_IMAGETYPE_2D;
    image_desc.width = width;
    image_desc.height = height;
    image_desc.num_slices = 1;
    image_desc.num_mipmaps = 1;
    image_desc.pixel_format = SG_PIXELFORMAT_RGBA8;
    image_desc.sample_count = 1;
    image_desc.data.ptr = rgba8;
    image_desc.data.size = size;
    texture->image = sg_make_image(&image_desc);
    if (texture->image.id == SG_INVALID_ID) {
        free(texture);
        return NULL;
    }

    sg_sampler_desc sampler_desc = {0};
    sampler_desc.min_filter = SG_FILTER_LINEAR;
    sampler_desc.mag_filter = SG_FILTER_LINEAR;
    sampler_desc.mipmap_filter = SG_FILTER_LINEAR;
    sampler_desc.wrap_u = SG_WRAP_REPEAT;
    sampler_desc.wrap_v = SG_WRAP_REPEAT;
    texture->sampler = sg_make_sampler(&sampler_desc);
    if (texture->sampler.id == SG_INVALID_ID) {
        sg_destroy_image(texture->image);
        free(texture);
        return NULL;
    }

    sg_view_desc view_desc = {0};
    view_desc.texture.image = texture->image;
    texture->view = sg_make_view(&view_desc);
    if (texture->view.id == SG_INVALID_ID) {
        sg_destroy_sampler(texture->sampler);
        sg_destroy_image(texture->image);
        free(texture);
        return NULL;
    }
    return texture;
}

void grender3d_texture_destroy(grender3d_context_t* ctx, grender3d_texture_t* texture)
{
    (void)ctx;
    if (!texture) return;
    if (texture->view.id != SG_INVALID_ID) sg_destroy_view(texture->view);
    if (texture->sampler.id != SG_INVALID_ID) sg_destroy_sampler(texture->sampler);
    if (texture->image.id != SG_INVALID_ID) sg_destroy_image(texture->image);
    free(texture);
}

static int gr_ensure_textured_pipeline(grender3d_context_t* ctx)
{
    if (ctx->textured_pipeline.id != SG_INVALID_ID) return 1;

    sg_shader_desc sd = {0};
    sd.vertex_func.source = GR_TEXTURE_VS_SOURCE;
    sd.fragment_func.source = GR_TEXTURE_FS_SOURCE;
    sd.uniform_blocks[0].stage = SG_SHADERSTAGE_VERTEX;
    sd.uniform_blocks[0].size = 80;
    sd.uniform_blocks[0].glsl_uniforms[0].type = SG_UNIFORMTYPE_MAT4;
    sd.uniform_blocks[0].glsl_uniforms[0].glsl_name = "mvp";
    sd.uniform_blocks[0].glsl_uniforms[1].type = SG_UNIFORMTYPE_FLOAT4;
    sd.uniform_blocks[0].glsl_uniforms[1].glsl_name = "tint";
    sd.attrs[0].glsl_name = "pos";
    sd.attrs[1].glsl_name = "color";
    sd.attrs[2].glsl_name = "uv";
    sd.views[0].texture.stage = SG_SHADERSTAGE_FRAGMENT;
    sd.views[0].texture.image_type = SG_IMAGETYPE_2D;
    sd.views[0].texture.sample_type = SG_IMAGESAMPLETYPE_FLOAT;
    sd.samplers[0].stage = SG_SHADERSTAGE_FRAGMENT;
    sd.samplers[0].sampler_type = SG_SAMPLERTYPE_FILTERING;
    sd.texture_sampler_pairs[0].stage = SG_SHADERSTAGE_FRAGMENT;
    sd.texture_sampler_pairs[0].view_slot = 0;
    sd.texture_sampler_pairs[0].sampler_slot = 0;
    sd.texture_sampler_pairs[0].glsl_name = "tex";

    ctx->textured_shader = sg_make_shader(&sd);
    if (ctx->textured_shader.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_shader texturizado falló\n");
        return 0;
    }

    sg_pipeline_desc pd = {0};
    pd.shader = ctx->textured_shader;
    pd.layout.buffers[0].stride = GR_UV_VERTEX_STRIDE;
    pd.layout.attrs[0].offset = 0;
    pd.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
    pd.layout.attrs[1].offset = 12;
    pd.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT4;
    pd.layout.attrs[2].offset = 28;
    pd.layout.attrs[2].format = SG_VERTEXFORMAT_FLOAT2;
    pd.depth.pixel_format = SG_PIXELFORMAT_DEPTH;
    pd.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    pd.depth.write_enabled = true;
    pd.cull_mode = SG_CULLMODE_BACK;
    pd.face_winding = SG_FACEWINDING_CCW;
    pd.index_type = SG_INDEXTYPE_UINT32;
    pd.colors[0].pixel_format = SG_PIXELFORMAT_RGBA8;
    ctx->textured_pipeline = sg_make_pipeline(&pd);
    if (ctx->textured_pipeline.id == SG_INVALID_ID) {
        fprintf(stderr, "grender3d: sg_make_pipeline texturizado falló\n");
        sg_destroy_shader(ctx->textured_shader);
        ctx->textured_shader.id = SG_INVALID_ID;
        return 0;
    }
    return 1;
}

int grender3d_enable_texturing(grender3d_context_t* ctx)
{
    if (!ctx || !ctx->initialized) return 0;
    if (ctx->texturing_enabled) return 1;
    if (!gr_ensure_textured_pipeline(ctx)) return 0;

    const uint8_t white[4] = { 255, 255, 255, 255 };
    ctx->fallback_texture = grender3d_texture_create(ctx, white, 1, 1);
    if (!ctx->fallback_texture) {
        sg_destroy_pipeline(ctx->textured_pipeline);
        sg_destroy_shader(ctx->textured_shader);
        ctx->textured_pipeline.id = SG_INVALID_ID;
        ctx->textured_shader.id = SG_INVALID_ID;
        return 0;
    }
    ctx->texturing_enabled = 1;
    return 1;
}

void grender3d_draw_mesh_textured_tinted(grender3d_context_t* ctx,
                                         grender3d_mesh_t* mesh,
                                         grender3d_texture_t* texture,
                                         const float* view_matrix,
                                         const float* proj_matrix,
                                         const float* model_matrix,
                                         const float tint[4],
                                         int index_start, int index_count)
{
    if (!ctx || !ctx->initialized || !mesh || !mesh->has_uv ||
        !view_matrix || !proj_matrix || !model_matrix ||
        index_start < 0 || index_count <= 0 || index_start > mesh->icount ||
        index_count > mesh->icount - index_start) return;
    if (!ctx->texturing_enabled && !grender3d_enable_texturing(ctx)) return;
    if (!texture) texture = ctx->fallback_texture;
    if (!texture) return;

    float view_model[16], mvp[16];
    gr_mat4_mul(view_model, view_matrix, model_matrix);
    gr_mat4_mul(mvp, proj_matrix, view_model);
    struct {
        float mvp[16];
        float tint[4];
    } uniforms;
    memcpy(uniforms.mvp, mvp, sizeof(mvp));
    const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    memcpy(uniforms.tint, tint ? tint : white, sizeof(uniforms.tint));

    sg_apply_pipeline(ctx->textured_pipeline);
    sg_bindings bind = {0};
    bind.vertex_buffers[0] = mesh->vbuf;
    bind.index_buffer = mesh->ibuf;
    bind.views[0] = texture->view;
    bind.samplers[0] = texture->sampler;
    sg_apply_bindings(&bind);
    sg_range uniform_range = { &uniforms, sizeof(uniforms) };
    sg_apply_uniforms(0, &uniform_range);
    sg_draw(index_start, index_count, 1);
}

void grender3d_draw_mesh_textured(grender3d_context_t* ctx,
                                  grender3d_mesh_t* mesh,
                                  grender3d_texture_t* texture,
                                  const float* view_matrix,
                                  const float* proj_matrix,
                                  const float* model_matrix,
                                  int index_start, int index_count)
{
    const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    grender3d_draw_mesh_textured_tinted(ctx, mesh, texture, view_matrix, proj_matrix,
                                        model_matrix, white, index_start, index_count);
}

void grender3d_draw_mesh(grender3d_context_t* ctx, grender3d_mesh_t* mesh,
                         const float* view_matrix, const float* proj_matrix,
                         const float* model_matrix)
{
    if (!ctx || !ctx->initialized || !mesh || mesh->has_uv) return;

    /* MVP = proj * view * model (colonne-major, multiplicación OpenGL) */
    float mvp[16];
    /* tmp = view * model */
    float tmp[16];
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            tmp[c*4+r] = 0.0f;
            for (int k = 0; k < 4; k++)
                tmp[c*4+r] += view_matrix[k*4+r] * model_matrix[c*4+k];
        }
    }
    /* mvp = proj * tmp */
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            mvp[c*4+r] = 0.0f;
            for (int k = 0; k < 4; k++)
                mvp[c*4+r] += proj_matrix[k*4+r] * tmp[c*4+k];
        }
    }

    sg_apply_pipeline(ctx->pipeline);

    sg_bindings bind = {0};
    bind.vertex_buffers[0] = mesh->vbuf;
    bind.index_buffer = mesh->ibuf;
    sg_apply_bindings(&bind);

    sg_range uniforms = { mvp, sizeof(mvp) };
    sg_apply_uniforms(0, &uniforms);

    sg_draw(0, mesh->icount, 1);
}

grender3d_instanced_mesh_t* grender3d_instanced_create(
    grender3d_context_t* ctx, grender3d_mesh_t* base_mesh, int max_instances)
{
    if (!ctx || !ctx->initialized || !base_mesh || base_mesh->has_uv || max_instances <= 0)
        return NULL;
    if (!gr_ensure_instanced_pipeline(ctx)) return NULL;

    grender3d_instanced_mesh_t* im =
        (grender3d_instanced_mesh_t*)calloc(1, sizeof(*im));
    if (!im) return NULL;

    sg_buffer_desc bd = {0};
    bd.size = (size_t)max_instances * GRENDER3D_INSTANCE_STRIDE;
    bd.usage.vertex_buffer = true;
    bd.usage.write_transient = true;
    im->instance_buffer = sg_make_buffer(&bd);
    if (im->instance_buffer.id == SG_INVALID_ID) {
        free(im);
        return NULL;
    }
    im->base_mesh = base_mesh;
    im->max_instances = max_instances;
    return im;
}

void grender3d_instanced_destroy(grender3d_context_t* ctx,
                                 grender3d_instanced_mesh_t* im)
{
    (void)ctx;
    if (!im) return;
    if (im->instance_buffer.id != SG_INVALID_ID)
        sg_destroy_buffer(im->instance_buffer);
    free(im);
}

void grender3d_draw_mesh_instanced(grender3d_context_t* ctx,
                                   grender3d_instanced_mesh_t* im,
                                   const float* view_matrix,
                                   const float* proj_matrix,
                                   const float* instance_data,
                                   int count)
{
    if (!ctx || !ctx->initialized || !im || !im->base_mesh || im->base_mesh->has_uv ||
        !view_matrix || !proj_matrix || !instance_data || count <= 0)
        return;
    if (count > im->max_instances) count = im->max_instances;

    sg_write_buffer_desc wd = {0};
    wd.src.data.ptr = instance_data;
    wd.src.data.size = (size_t)count * GRENDER3D_INSTANCE_STRIDE;
    wd.dst.buffer = im->instance_buffer;
    sg_write_buffer_transient(&wd);

    float view_proj[16];
    gr_mat4_mul(view_proj, proj_matrix, view_matrix);

    sg_apply_pipeline(ctx->instanced_pipeline);

    sg_bindings bind = {0};
    bind.vertex_buffers[0] = im->base_mesh->vbuf;
    bind.vertex_buffers[1] = im->instance_buffer;
    bind.index_buffer = im->base_mesh->ibuf;
    sg_apply_bindings(&bind);

    sg_range uniforms = { view_proj, sizeof(view_proj) };
    sg_apply_uniforms(0, &uniforms);

    sg_draw(0, im->base_mesh->icount, count);
}

void grender3d_get_size(const grender3d_context_t* ctx, int* width_out, int* height_out)
{
    if (!ctx) return;
    int width, height;
    gr_query_size(ctx, &width, &height);
    if (width_out) *width_out = width;
    if (height_out) *height_out = height;
}

Display* grender3d_get_display(const grender3d_context_t* ctx)
{
    if (!ctx || ctx->backend != 0) return NULL; /* headless: sin X11 */
    return ctx->display;
}

Window grender3d_get_window(const grender3d_context_t* ctx)
{
    if (!ctx || ctx->backend != 0) return 0; /* headless: sin X11 */
    return ctx->window;
}
