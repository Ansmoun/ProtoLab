#include "gscene.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANEL_W 320
#define PANEL_H 360
#define IMAGE_W (PANEL_W * 2)
#define IMAGE_H PANEL_H
#define RAW_CAP ((size_t)IMAGE_H * (1u + (size_t)IMAGE_W * 3u))
#define IDAT_CAP (RAW_CAP + 128u)

static unsigned char framebuffer[IMAGE_W * IMAGE_H * 3];
static unsigned char framebuffer2[IMAGE_W * IMAGE_H * 3];
static unsigned char raw_scanlines[RAW_CAP];
static unsigned char idat_data[IDAT_CAP];
static uint32_t crc_table[256];
static uint32_t flat_vertices;
static uint32_t tilted_vertices;

static void crc_init(void)
{
    uint32_t n;
    int k;
    for (n = 0; n < 256; n++) {
        uint32_t c = n;
        for (k = 0; k < 8; k++) c = (c & 1u) ? 0xedb88320u ^ (c >> 1) : c >> 1;
        crc_table[n] = c;
    }
}

static uint32_t crc_update(uint32_t crc, const unsigned char* data, size_t size)
{
    size_t i;
    for (i = 0; i < size; i++) crc = crc_table[(crc ^ data[i]) & 0xffu] ^ (crc >> 8);
    return crc;
}

static uint32_t chunk_crc(const char type[4], const unsigned char* data, size_t size)
{
    uint32_t crc = 0xffffffffu;
    crc = crc_update(crc, (const unsigned char*)type, 4);
    if (size) crc = crc_update(crc, data, size);
    return crc ^ 0xffffffffu;
}

static void store_be32(unsigned char* out, uint32_t value)
{
    out[0] = (unsigned char)(value >> 24);
    out[1] = (unsigned char)(value >> 16);
    out[2] = (unsigned char)(value >> 8);
    out[3] = (unsigned char)value;
}

static int write_chunk(FILE* file, const char type[4], const unsigned char* data, size_t size)
{
    unsigned char header[8];
    unsigned char crc[4];
    store_be32(header, (uint32_t)size);
    memcpy(header + 4, type, 4);
    if (fwrite(header, 1, 8, file) != 8) return -1;
    if (size && fwrite(data, 1, size, file) != size) return -1;
    store_be32(crc, chunk_crc(type, data, size));
    if (fwrite(crc, 1, 4, file) != 4) return -1;
    return 0;
}

static uint32_t adler32(const unsigned char* data, size_t size)
{
    uint32_t a = 1, b = 0;
    size_t i;
    for (i = 0; i < size; i++) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static int write_png(const char* path)
{
    static const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    unsigned char ihdr[13];
    size_t raw_size = RAW_CAP;
    size_t blocks = (raw_size + 65534u) / 65535u;
    size_t idat_size = 2 + blocks * 5 + raw_size + 4;
    size_t pos = 0, source = 0;
    int y;
    FILE* file;
    if (idat_size > sizeof idat_data) return -1;
    for (y = 0; y < IMAGE_H; y++) {
        unsigned char* row = raw_scanlines + (size_t)y * (1u + (size_t)IMAGE_W * 3u);
        row[0] = 0;
        memcpy(row + 1, framebuffer + (size_t)y * IMAGE_W * 3, (size_t)IMAGE_W * 3);
    }
    idat_data[pos++] = 0x78;
    idat_data[pos++] = 0x01;
    while (source < raw_size) {
        size_t amount = raw_size - source;
        uint32_t length;
        if (amount > 65535u) amount = 65535u;
        length = (uint32_t)amount;
        idat_data[pos++] = (unsigned char)(source + amount == raw_size ? 1 : 0);
        idat_data[pos++] = (unsigned char)(length & 0xffu);
        idat_data[pos++] = (unsigned char)((length >> 8) & 0xffu);
        idat_data[pos++] = (unsigned char)((~length) & 0xffu);
        idat_data[pos++] = (unsigned char)((~length >> 8) & 0xffu);
        memcpy(idat_data + pos, raw_scanlines + source, amount);
        pos += amount;
        source += amount;
    }
    store_be32(idat_data + pos, adler32(raw_scanlines, raw_size));
    pos += 4;
    store_be32(ihdr, IMAGE_W);
    store_be32(ihdr + 4, IMAGE_H);
    ihdr[8] = 8;
    ihdr[9] = 2;
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    file = fopen(path, "wb");
    if (!file) return -1;
    if (fwrite(signature, 1, 8, file) != 8 ||
        write_chunk(file, "IHDR", ihdr, sizeof ihdr) != 0 ||
        write_chunk(file, "IDAT", idat_data, pos) != 0 ||
        write_chunk(file, "IEND", NULL, 0) != 0) {
        fclose(file);
        return -1;
    }
    return fclose(file) == 0 ? 0 : -1;
}

static void pixel(int x, int y, int r, int g, int b)
{
    unsigned char* p;
    if (x < 0 || x >= IMAGE_W || y < 0 || y >= IMAGE_H) return;
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    p = framebuffer + ((size_t)y * IMAGE_W + (size_t)x) * 3;
    p[0] = (unsigned char)r;
    p[1] = (unsigned char)g;
    p[2] = (unsigned char)b;
}

static void rectangle(int x, int y, int w, int h, int r, int g, int b)
{
    int py, px;
    for (py = y; py < y + h; py++) for (px = x; px < x + w; px++) pixel(px, py, r, g, b);
}

static void line(float x0, float y0, float x1, float y1, int r, int g, int b)
{
    uint32_t guard = 0;
    int ix0, iy0, ix1, iy1;
    if (!isfinite((double)x0) || !isfinite((double)y0) ||
        !isfinite((double)x1) || !isfinite((double)y1)) return;
    ix0 = (int)floorf(x0 + 0.5f);
    iy0 = (int)floorf(y0 + 0.5f);
    ix1 = (int)floorf(x1 + 0.5f);
    iy1 = (int)floorf(y1 + 0.5f);
    int dx = abs(ix1 - ix0), dy = abs(iy1 - iy0);
    int sx = ix0 < ix1 ? 1 : -1, sy = iy0 < iy1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        if (++guard > (uint32_t)(IMAGE_W * IMAGE_H)) return;
        pixel(ix0, iy0, r, g, b);
        if (ix0 == ix1 && iy0 == iy1) break;
        {
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; ix0 += sx; }
            if (e2 < dx) { err += dx; iy0 += sy; }
        }
    }
}

static void triangle(const GSCUiProjectedVertex* a, const GSCUiProjectedVertex* b,
                     const GSCUiProjectedVertex* c, int offset_x, int colored)
{
    float ax = a->screen_x + (float)offset_x, ay = a->screen_y;
    float bx = b->screen_x + (float)offset_x, by = b->screen_y;
    float cx = c->screen_x + (float)offset_x, cy = c->screen_y;
    float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    int min_x, max_x, min_y, max_y, x, y;
    if (fabsf(area) < 0.0001f || !a->in_frustum || !b->in_frustum || !c->in_frustum) return;
    min_x = (int)floorf((ax < bx ? ax : bx) < cx ? (ax < bx ? ax : bx) : cx);
    max_x = (int)ceilf((ax > bx ? ax : bx) > cx ? (ax > bx ? ax : bx) : cx);
    min_y = (int)floorf((ay < by ? ay : by) < cy ? (ay < by ? ay : by) : cy);
    max_y = (int)ceilf((ay > by ? ay : by) > cy ? (ay > by ? ay : by) : cy);
    if (min_x < offset_x) min_x = offset_x;
    if (max_x >= offset_x + PANEL_W) max_x = offset_x + PANEL_W - 1;
    if (min_y < 0) min_y = 0;
    if (max_y >= PANEL_H) max_y = PANEL_H - 1;
    for (y = min_y; y <= max_y; y++) {
        for (x = min_x; x <= max_x; x++) {
            float px = (float)x + 0.5f, py = (float)y + 0.5f;
            float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
            float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
            float w2 = ((ax - px) * (by - py) - (ay - py) * (bx - px)) / area;
            if (w0 >= -0.0001f && w1 >= -0.0001f && w2 >= -0.0001f) {
                if (!colored) {
                    pixel(x, y, 30, 100, 220);
                } else {
                    float depth = w0 * a->depth + w1 * b->depth + w2 * c->depth;
                    float shade = 1.25f - depth * 0.09f;
                    if (shade < 0.45f) shade = 0.45f;
                    if (shade > 1.1f) shade = 1.1f;
                    pixel(x, y, (int)(220.0f * shade), (int)(105.0f * shade), (int)(45.0f * shade));
                }
            }
        }
    }
}

static void marker(float x, float y, int offset_x)
{
    int px = (int)floorf(x + (float)offset_x + 0.5f), py = (int)floorf(y + 0.5f);
    rectangle(px - 1, py - 1, 3, 3, 80, 255, 120);
}

static int draw_quad(GSCWorld* world, const GSCUiQuad* quad, const GSCUiCamera* camera,
                     int offset_x, int colored)
{
    GSCUiProjectedVertex projected[GSC_UI_QUAD_MAX_VERTICES];
    uint32_t count = 0, i, triangles;
    if (GSCUiQuadProject(world, quad, camera, PANEL_W, PANEL_H, projected, &count) != GSC_OK) return -1;
    triangles = GSCUiQuadTriangleCount(quad);
    for (i = 0; i < triangles; i++) {
        uint32_t indices[3];
        if (GSCUiQuadTriangle(quad, i, indices) != GSC_OK) return -1;
        triangle(&projected[indices[0]], &projected[indices[1]], &projected[indices[2]], offset_x, colored);
    }
    for (i = 0; i < triangles; i++) {
        uint32_t indices[3];
        int edge;
        if (GSCUiQuadTriangle(quad, i, indices) != GSC_OK) return -1;
        for (edge = 0; edge < 3; edge++) {
            const GSCUiProjectedVertex* a = &projected[indices[edge]];
            const GSCUiProjectedVertex* b = &projected[indices[(edge + 1) % 3]];
            if (a->in_frustum && b->in_frustum) {
                line(a->screen_x + (float)offset_x, a->screen_y,
                     b->screen_x + (float)offset_x, b->screen_y,
                     colored ? 255 : 80, colored ? 190 : 170, colored ? 80 : 255);
            }
        }
    }
    for (i = 0; i < count; i++) if (projected[i].in_frustum) marker(projected[i].screen_x, projected[i].screen_y, offset_x);
    return (int)count;
}

static int setup_scene(GSCWorld* world, GSCUiQuad* quad, int deformed)
{
    GSCNodeDef def;
    GSCNodeId node;
    GSCTransform transform = GSC_IdentityTransform();
    if (GSC_Init(world, NULL) != GSC_OK) return -1;
    memset(&def, 0, sizeof def);
    def.parent = GSC_INVALID_NODE;
    def.local = transform;
    def.flags = GSC_NODE_VISIBLE;
    def.bounds = (GSCRect){-1.0f, -1.0f, 2.0f, 2.0f};
    node = GSCUiQuadSpawn(world, &def, deformed ? 4u : 2u, quad);
    if (node == GSC_INVALID_NODE) return -1;
    if (deformed) {
        GM_Quat x = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, 0.65f);
        GM_Quat y = GM_QuatFromAxisAngle((GM_Vec3){0.0f, 1.0f, 0.0f}, -0.45f);
        GM_Quat z = GM_QuatFromAxisAngle((GM_Vec3){0.0f, 0.0f, 1.0f}, 0.12f);
        transform.rot = GM_QuatMul(&x, &y);
        transform.rot = GM_QuatMul(&transform.rot, &z);
        if (!GM_QuatNorm(&transform.rot, &transform.rot)) return -1;
        if (GSC_SetLocal(world, node, &transform) != GSC_OK) return -1;
    }
    if (deformed) {
        uint32_t row, col;
        for (row = 0; row <= 4; row++) {
            for (col = 0; col <= 4; col++) {
                uint32_t index = row * 5 + col;
                float u = (float)col / 4.0f, v = (float)row / 4.0f;
                GM_Vec3 p = quad->vertices[index];
                p.z = 0.55f * u * (1.0f - u) * v * (1.0f - v) * 4.0f +
                      0.12f * (u - 0.5f) * (v - 0.5f);
                p.x += 0.18f * (v - 0.5f) * (u - 0.5f);
                if (GSCUiQuadSetVertex(quad, col, row, p) != GSC_OK) return -1;
            }
        }
    }
    return (int)node;
}

static int render(void)
{
    static GSCWorld world;
    GSCUiQuad quad;
    GSCUiCamera camera;
    int x, y;
    flat_vertices = tilted_vertices = 0;
    for (y = 0; y < IMAGE_H; y++) {
        for (x = 0; x < IMAGE_W; x++) {
            int panel = x >= PANEL_W;
            int r = panel ? 18 : 12, g = panel ? 14 : 18, b = panel ? 24 : 30;
            if (x % 40 == 0 || y % 40 == 0) { r += 8; g += 8; b += 10; }
            pixel(x, y, r, g, b);
        }
    }
    for (y = 0; y < IMAGE_H; y++) {
        pixel(PANEL_W - 1, y, 70, 70, 85);
        pixel(PANEL_W, y, 70, 70, 85);
    }
    camera.eye = (GM_Vec3){0.0f, 0.3f, 5.0f};
    camera.target = (GM_Vec3){0.0f, 0.0f, 0.0f};
    camera.up = (GM_Vec3){0.0f, 1.0f, 0.0f};
    camera.fov_and_deg = 45.0f;
    camera.aspect = (float)PANEL_W / (float)PANEL_H;
    camera.near_z = 0.1f;
    camera.far_z = 100.0f;
    if (setup_scene(&world, &quad, 0) < 0) return -1;
    flat_vertices = (uint32_t)draw_quad(&world, &quad, &camera, 0, 0);
    if (setup_scene(&world, &quad, 1) < 0) return -1;
    tilted_vertices = (uint32_t)draw_quad(&world, &quad, &camera, PANEL_W, 1);
    if (!flat_vertices || !tilted_vertices) return -1;
    rectangle(20, 338, 120, 8, 30, 100, 220);
    rectangle(PANEL_W + 20, 338, 120, 8, 220, 100, 40);
    return 0;
}

int main(int argc, char** argv)
{
    const char* shot = NULL;
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shot = argv[++i];
        else if (strcmp(argv[i], "--auto") != 0) {
            fprintf(stderr, "uso: %s [--auto] [--shot captura.png]\n", argv[0]);
            return 2;
        }
    }
    crc_init();
    if (render() != 0) return 1;
    memcpy(framebuffer2, framebuffer, sizeof framebuffer);
    if (render() != 0 || memcmp(framebuffer, framebuffer2, sizeof framebuffer) != 0) {
        fprintf(stderr, "determinismo fallo\n");
        return 1;
    }
    if (shot && write_png(shot) != 0) {
        fprintf(stderr, "no se pudo escribir %s\n", shot);
        return 1;
    }
    printf("gscene visual: flat=%u tilted=%u png=%s\n", flat_vertices, tilted_vertices, shot ? shot : "memoria");
    return 0;
}
