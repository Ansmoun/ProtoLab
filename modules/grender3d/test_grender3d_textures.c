#include <stdio.h>
#include "grender3d.h"

int main(void)
{
    const float vertices[] = {
        -1,-1,0, 1,1,1,1, 0,1,
         1,-1,0, 1,1,1,1, 1,1,
         1, 1,0, 1,1,1,1, 1,0,
        -1, 1,0, 1,1,1,1, 0,0
    };
    const int indices[] = { 0, 1, 2, 0, 2, 3 };
    const unsigned char red[] = { 255, 0, 0, 255 };
    float identity[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };

    grender3d_context_t* ctx = grender3d_init_headless(64, 64);
    if (!ctx) return 1;
    if (!grender3d_enable_texturing(ctx)) {
        grender3d_shutdown(ctx);
        return 2;
    }
    grender3d_mesh_t* mesh = grender3d_mesh_create_uv(ctx, vertices, 4, indices, 6);
    grender3d_texture_t* texture = grender3d_texture_create(ctx, red, 1, 1);
    if (!mesh || !texture) {
        if (texture) grender3d_texture_destroy(ctx, texture);
        if (mesh) grender3d_mesh_destroy(ctx, mesh);
        grender3d_shutdown(ctx);
        return 3;
    }

    grender3d_begin_frame(ctx);
    grender3d_draw_mesh_textured(ctx, mesh, texture, identity, identity, identity, 0, 6);
    grender3d_end_frame(ctx);
    unsigned char pixel[4] = {0};
    int read_ok = grender3d_read_pixel(ctx, 32, 32, pixel) == 0;
    printf("textured pixel: RGBA(%u,%u,%u,%u)\n",
           pixel[0], pixel[1], pixel[2], pixel[3]);

    grender3d_texture_destroy(ctx, texture);
    grender3d_mesh_destroy(ctx, mesh);
    grender3d_shutdown(ctx);
    if (!read_ok || pixel[0] < 240 || pixel[1] > 15 || pixel[2] > 15) return 4;
    puts("=== test_grender3d_textures: PASS ===");
    return 0;
}
