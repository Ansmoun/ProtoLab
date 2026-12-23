/* grender3d.h — ProtoLab módulo: render 3D sobre sokol_gfx (wrapper C99).
 *
 * API poll-based (begin_frame/end_frame/should_quit) para integración con
 * el loop principal del motor. Ventana + contexto GL vía X11/GLX raw
 * (sokol_app no se usa: su modelo callback es incompatible con este API).
 *
 * Formatos de vértice: pos(3×f32)+color(3×f32) = 24 bytes y
 * pos(3×f32)+color(4×f32)+uv(2×f32) = 36 bytes.
 * Uniformes: mat4 mvp; el pipeline texturizado añade tint RGBA.
 *
 * Depende de: sokol_gfx.h (vendorizado), X11 + GL (sistema).
 */
#ifndef GRENDER3D_H
#define GRENDER3D_H

#include <X11/Xlib.h> /* Display, Window — para getters de integración */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct grender3d_context_s        grender3d_context_t;
typedef struct grender3d_mesh_s           grender3d_mesh_t;
typedef struct grender3d_instanced_mesh_s grender3d_instanced_mesh_t;
typedef struct grender3d_texture_s        grender3d_texture_t;

/* Layout por instancia: mat4 model colonne-major (16 floats) + color RGBA
 * (4 floats). El mat4 se transmite como cuatro vec4 para el layout GL. */
#define GRENDER3D_INSTANCE_FLOATS 20
#define GRENDER3D_INSTANCE_STRIDE (GRENDER3D_INSTANCE_FLOATS * 4)

/* Crea ventana X11 + contexto GLX + inicializa sokol_gfx.
 * Retorna NULL si falla (p.ej. no hay DISPLAY o GL no disponible). */
grender3d_context_t* grender3d_init(int width, int height, const char* title);

/* Modo headless: contexto EGL surfaceless + FBO offscreen, sin X11.
 * Renderiza a un FBO interno (texture color + renderbuffer depth).
 * Útil para tests automáticos sin Xvfb. Retorna NULL si falla. */
grender3d_context_t* grender3d_init_headless(int width, int height);

/* Lee un pixel del FBO (solo headless). rgba = 4 bytes (R,G,B,A).
 * Retorna 0 si OK, -1 si no headless o error. */
int grender3d_read_pixel(grender3d_context_t* ctx, int x, int y, unsigned char* rgba);

void grender3d_shutdown(grender3d_context_t* ctx);

/* 1 si el usuario cerró la ventana (WM_DELETE_WINDOW) u ocurrió error X. */
int grender3d_should_quit(const grender3d_context_t* ctx);

/* Inicia frame: begin_pass con clear color gris oscuro + depth clear. */
void grender3d_begin_frame(grender3d_context_t* ctx);

/* Termina frame: swap buffers + sg_commit + pump eventos X11. */
void grender3d_end_frame(grender3d_context_t* ctx);

/* Crea mesh GPU a partir de datos CPU.
 * vertices: array de vcount vértices (6 floats c/u: pos+color).
 * indices:  array de icount índices (se convierten a u16/u32 según necesidad).
 * Retorna NULL si falla. */
grender3d_mesh_t* grender3d_mesh_create(grender3d_context_t* ctx,
                                        const float* vertices, int vcount,
                                        const int* indices, int icount);

/* Mesh UV: 9 floats por vértice (pos3, color4, uv2), stride 36 bytes. */
grender3d_mesh_t* grender3d_mesh_create_uv(grender3d_context_t* ctx,
                                           const float* vertices, int vcount,
                                           const int* indices, int icount);

/* Textura RGBA8; el caller la destruye antes de grender3d_shutdown. */
grender3d_texture_t* grender3d_texture_create(grender3d_context_t* ctx,
                                              const uint8_t* rgba8,
                                              int width, int height);
void grender3d_texture_destroy(grender3d_context_t* ctx,
                               grender3d_texture_t* texture);
int grender3d_enable_texturing(grender3d_context_t* ctx);

void grender3d_mesh_destroy(grender3d_context_t* ctx, grender3d_mesh_t* mesh);

/* Dibuja mesh con matrices view/proj/model (16 floats c/u, colonne-major).
 * Debe llamarse entre begin_frame y end_frame. */
void grender3d_draw_mesh(grender3d_context_t* ctx, grender3d_mesh_t* mesh,
                         const float* view_matrix, const float* proj_matrix,
                         const float* model_matrix);

/* Dibuja un sub-rango de un mesh UV. texture=NULL usa una textura blanca
 * interna y conserva el color del vertex; tinted permite tint por draw. */
void grender3d_draw_mesh_textured(grender3d_context_t* ctx,
                                  grender3d_mesh_t* mesh,
                                  grender3d_texture_t* texture,
                                  const float* view_matrix,
                                  const float* proj_matrix,
                                  const float* model_matrix,
                                  int index_start, int index_count);
void grender3d_draw_mesh_textured_tinted(grender3d_context_t* ctx,
                                         grender3d_mesh_t* mesh,
                                         grender3d_texture_t* texture,
                                         const float* view_matrix,
                                         const float* proj_matrix,
                                         const float* model_matrix,
                                         const float tint[4],
                                         int index_start, int index_count);

/* Crea un mesh instanciado sobre un mesh base existente.
 * max_instances define la capacidad del buffer de instancias.
 * El mesh base debe permanecer vivo mientras se use el mesh instanciado. */
grender3d_instanced_mesh_t* grender3d_instanced_create(
    grender3d_context_t* ctx, grender3d_mesh_t* base_mesh, int max_instances);

void grender3d_instanced_destroy(grender3d_context_t* ctx,
                                 grender3d_instanced_mesh_t* im);

/* Dibuja count instancias con un único sg_draw.
 * instance_data contiene count registros de GRENDER3D_INSTANCE_FLOATS floats.
 * Si count supera max_instances, se limita a max_instances. */
void grender3d_draw_mesh_instanced(grender3d_context_t* ctx,
                                   grender3d_instanced_mesh_t* im,
                                   const float* view_matrix,
                                   const float* proj_matrix,
                                   const float* instance_data,
                                   int count);

/* dimensiones actuales de la ventana o del FBO headless */
void grender3d_get_size(const grender3d_context_t* ctx,
                        int* width_out, int* height_out);

/* Accessors X11 para integración con módulos de input (p.ej. ginput_x11).
 * En backend windowed retornan el Display* y Window internos.
 * En backend headless retornan NULL / 0 (no hay X11). */
Display* grender3d_get_display(const grender3d_context_t* ctx);
Window   grender3d_get_window (const grender3d_context_t* ctx);

#ifdef __cplusplus
}
#endif

#endif /* GRENDER3D_H */
