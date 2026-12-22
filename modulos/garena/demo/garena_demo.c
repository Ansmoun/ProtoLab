#include "garena.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 640
#define H 480
#define RAW_CAP ((size_t)H * (1u + (size_t)W * 3u))
#define IDAT_CAP (RAW_CAP + 128u)

static unsigned char fb[W * H * 3];
static unsigned char fb2[W * H * 3];
static unsigned char raw[RAW_CAP];
static unsigned char idat[IDAT_CAP];
static uint32_t crc_table[256];
static GarenaWorld world;
static GarenaWorld gallery;
static GarenaMap map;
static uint32_t shown_boxes;
static uint32_t shown_human_parts;
static uint32_t shown_weapon_parts;
static int clip_x0;
static int clip_y0;
static int clip_x1 = W;
static int clip_y1 = H;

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

static void be32(unsigned char* out, uint32_t value)
{
    out[0] = (unsigned char)(value >> 24);
    out[1] = (unsigned char)(value >> 16);
    out[2] = (unsigned char)(value >> 8);
    out[3] = (unsigned char)value;
}

static int write_chunk(FILE* file, const char type[4], const unsigned char* data, size_t size)
{
    unsigned char header[8], crc[4];
    be32(header, (uint32_t)size);
    memcpy(header + 4, type, 4);
    if (fwrite(header, 1, 8, file) != 8) return -1;
    if (size && fwrite(data, 1, size, file) != size) return -1;
    be32(crc, chunk_crc(type, data, size));
    return fwrite(crc, 1, 4, file) == 4 ? 0 : -1;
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
    size_t pos = 0, source = 0;
    int y;
    FILE* file;
    for (y = 0; y < H; y++) {
        unsigned char* row = raw + (size_t)y * (1u + (size_t)W * 3u);
        row[0] = 0;
        memcpy(row + 1, fb + (size_t)y * W * 3, (size_t)W * 3);
    }
    idat[pos++] = 0x78;
    idat[pos++] = 0x01;
    while (source < raw_size) {
        size_t amount = raw_size - source;
        uint32_t length;
        if (amount > 65535u) amount = 65535u;
        length = (uint32_t)amount;
        idat[pos++] = (unsigned char)(source + amount == raw_size ? 1 : 0);
        idat[pos++] = (unsigned char)(length & 0xffu);
        idat[pos++] = (unsigned char)((length >> 8) & 0xffu);
        idat[pos++] = (unsigned char)((~length) & 0xffu);
        idat[pos++] = (unsigned char)((~length >> 8) & 0xffu);
        memcpy(idat + pos, raw + source, amount);
        pos += amount;
        source += amount;
    }
    be32(idat + pos, adler32(raw, raw_size));
    pos += 4;
    if (pos > sizeof idat) return -1;
    be32(ihdr, W);
    be32(ihdr + 4, H);
    ihdr[8] = 8;
    ihdr[9] = 2;
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    file = fopen(path, "wb");
    if (!file) return -1;
    if (fwrite(signature, 1, 8, file) != 8 || write_chunk(file, "IHDR", ihdr, 13) != 0 ||
        write_chunk(file, "IDAT", idat, pos) != 0 || write_chunk(file, "IEND", NULL, 0) != 0) {
        fclose(file);
        return -1;
    }
    return fclose(file) == 0 ? 0 : -1;
}

static void pixel(int x, int y, int r, int g, int b)
{
    unsigned char* p;
    if (x < clip_x0 || x >= clip_x1 || y < clip_y0 || y >= clip_y1) return;
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    p = fb + ((size_t)y * W + (size_t)x) * 3;
    p[0] = (unsigned char)r;
    p[1] = (unsigned char)g;
    p[2] = (unsigned char)b;
}

static void rect(int x, int y, int w, int h, int r, int g, int b)
{
    int py, px;
    for (py = y; py < y + h; py++) for (px = x; px < x + w; px++) pixel(px, py, r, g, b);
}

static void circle(int cx, int cy, int radius, int r, int g, int b)
{
    int x, y;
    if (radius < 1) radius = 1;
    for (y = -radius; y <= radius; y++) for (x = -radius; x <= radius; x++) {
        if (x * x + y * y <= radius * radius) pixel(cx + x, cy + y, r, g, b);
    }
}

static void line(float x0, float y0, float x1, float y1, int thickness, int r, int g, int b)
{
    int ix0, iy0, ix1, iy1;
    int dx, dy, sx, sy, err;
    uint32_t guard = 0;
    if (!isfinite((double)x0) || !isfinite((double)y0) || !isfinite((double)x1) || !isfinite((double)y1)) return;
    ix0 = (int)floorf(x0 + 0.5f);
    iy0 = (int)floorf(y0 + 0.5f);
    ix1 = (int)floorf(x1 + 0.5f);
    iy1 = (int)floorf(y1 + 0.5f);
    dx = abs(ix1 - ix0);
    dy = abs(iy1 - iy0);
    sx = ix0 < ix1 ? 1 : -1;
    sy = iy0 < iy1 ? 1 : -1;
    err = dx - dy;
    for (;;) {
        if (++guard > (uint32_t)(W * H)) return;
        circle(ix0, iy0, thickness, r, g, b);
        if (ix0 == ix1 && iy0 == iy1) break;
        {
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; ix0 += sx; }
            if (e2 < dx) { err += dx; iy0 += sy; }
        }
    }
}

static void rgb(uint32_t color, float shade, int* r, int* g, int* b)
{
    *r = (int)((color >> 24 & 0xffu) * shade);
    *g = (int)((color >> 16 & 0xffu) * shade);
    *b = (int)((color >> 8 & 0xffu) * shade);
}

static void map_project(float x, float y, float z, float* px, float* py)
{
    *px = 20.0f + (x + 36.0f) * 5.0f;
    *py = 20.0f + (z + 36.0f) * 5.0f - y * 3.0f;
}

static void gallery_project(int mode, float x, float y, float z, float* px, float* py)
{
    if (mode == 0) {
        *px = 500.0f + x * 55.0f;
        *py = 410.0f - y * 55.0f + z * 15.0f;
    } else if (mode == 1) {
        *px = 515.0f + z * 55.0f + x * 20.0f;
        *py = 105.0f - y * 55.0f + z * 20.0f;
    } else map_project(x, y, z, px, py);
}

static void draw_map_box(const GarenaBox* box)
{
    float px, py;
    int w, h, r, g, b;
    float shade = 0.65f + box->center.y * 0.08f;
    if (shade < 0.45f) shade = 0.45f;
    if (shade > 1.25f) shade = 1.25f;
    map_project(box->center.x, box->center.y + box->half.y, box->center.z, &px, &py);
    w = (int)(box->half.x * 10.0f);
    h = (int)(box->half.z * 10.0f);
    if (w < 2) w = 2;
    if (h < 2) h = 2;
    rgb(box->color, shade, &r, &g, &b);
    rect((int)px - w / 2, (int)py - h / 2, w, h, r, g, b);
}

static void draw_ramp(const GarenaRamp* ramp)
{
    int i;
    for (i = 0; i <= 8; i++) {
        float t = (float)i / 8.0f;
        float x = ramp->axis == GARENA_RAMP_X ? ramp->x - ramp->length * 0.5f + ramp->length * t : ramp->x;
        float z = ramp->axis == GARENA_RAMP_Z ? ramp->z - ramp->length * 0.5f + ramp->length * t : ramp->z;
        float y = ramp->y0 + (ramp->y1 - ramp->y0) * t;
        float px, py;
        int r, g, b;
        map_project(x, y, z, &px, &py);
        rgb(ramp->color, 0.8f + t * 0.35f, &r, &g, &b);
        if (ramp->axis == GARENA_RAMP_Z) rect((int)px - (int)(ramp->width * 2.5f), (int)py - 2,
                                         (int)(ramp->width * 5.0f), 5, r, g, b);
        else rect((int)px - 2, (int)py - (int)(ramp->width * 2.5f), 5,
                  (int)(ramp->width * 5.0f), r, g, b);
    }
}

static void draw_entity(const GarenaWorld* source, GarenaEntity id, int mode)
{
    const GarenaEntityData* entity = GARENA_Get(source, id);
    const GarenaWorld* target = mode == 2 ? &world : &gallery;
    uint32_t i;
    if (!entity) return;
    for (i = 0; i < entity->part_count; i++) {
        const GarenaPart* part = &entity->parts[i];
        GM_Mat4 matrix;
        GM_Vec3 center;
        float px, py, factor = mode == 2 ? 4.0f : 55.0f;
        int r, g, b;
        if (!part->enabled || GARENA_GetPartMatrix(target, id, i, &matrix) != GARENA_OK) continue;
        center = GM_Mat4TransformPoint(&matrix, (GM_Vec3){0.0f, 0.0f, 0.0f});
        gallery_project(mode, center.x, center.y, center.z, &px, &py);
        rgb(part->color, 1.0f, &r, &g, &b);
        if (part->shape == GARENA_SHAPE_SPHERE) {
            float radius = (part->scale.x + part->scale.y + part->scale.z) / 3.0f * factor;
            if (mode == 2 && radius < 2.0f) radius = 2.0f;
            circle((int)px, (int)py, (int)radius, r, g, b);
        } else if (part->shape == GARENA_SHAPE_CAPSULE) {
            GM_Vec3 direction = GM_QuatRotVec3(&part->rotation, (GM_Vec3){0.0f, 1.0f, 0.0f});
            GM_Vec3 a = GM_Vec3Sub(center, GM_Vec3Scale(direction, part->scale.y));
            GM_Vec3 bpt = GM_Vec3Add(center, GM_Vec3Scale(direction, part->scale.y));
            float ax, ay, bx, by;
            gallery_project(mode, a.x, a.y, a.z, &ax, &ay);
            gallery_project(mode, bpt.x, bpt.y, bpt.z, &bx, &by);
            line(ax, ay, bx, by, mode == 2 ? 1 : (int)(part->scale.x * factor), r, g, b);
        } else {
            int w, h;
            if (mode == 1) {
                w = (int)(part->scale.z * 2.0f * factor);
                h = (int)(part->scale.y * 2.0f * factor);
            } else if (mode == 2) {
                w = (int)(part->scale.x * 2.0f * factor);
                h = (int)(part->scale.z * 2.0f * factor);
            } else {
                w = (int)(part->scale.x * 2.0f * factor);
                h = (int)(part->scale.y * 2.0f * factor);
            }
            if (w < 2) w = 2;
            if (h < 2) h = 2;
            rect((int)px - w / 2, (int)py - h / 2, w, h, r, g, b);
        }
    }
}

static int render(void)
{
    GarenaHumanoidDef human;
    GarenaWeaponDef rifle;
    GarenaShapeDef shape;
    GarenaEntity person, gun, decorative;
    uint32_t i;
    memset(&human, 0, sizeof human);
    human.height = 1.8f;
    human.color = 0x909090ffu;
    memset(&rifle, 0, sizeof rifle);
    rifle.kind = GARENA_WEAPON_RIFLE;
    rifle.scale = 1.0f;
    rifle.color = 0xa06a32ffu;
    memset(&shape, 0, sizeof shape);
    shape.shape = GARENA_SHAPE_SPHERE;
    shape.scale = (GM_Vec3){1.0f, 1.0f, 1.0f};
    shape.color = 0x40c0a0ffu;
    if (GARENA_Init(&world) != GARENA_OK || GARENA_Init(&gallery) != GARENA_OK) return -1;
    clip_x0 = 0;
    clip_y0 = 0;
    clip_x1 = W;
    clip_y1 = H;
    GARENA_MapArena(&map);
    for (i = 0; i < W * H; i++) {
        int x = i % W, y = i / W;
        int c = (x % 40 == 0 || y % 40 == 0) ? 24 : 14;
        pixel(x, y, c, c + 4, c + 10);
    }
    rect(400, 0, 240, H, 18, 20, 28);
    clip_x1 = 400;
    clip_y1 = 440;
    for (i = 0; i < map.box_count; i++) draw_map_box(&map.boxes[i]);
    for (i = 0; i < map.ramp_count; i++) draw_ramp(&map.ramps[i]);
    human.position = map.spawns[0];
    person = GARENA_SpawnHumanoid(&world, &human);
    gun = GARENA_SpawnWeapon(&world, &rifle);
    if (person == GARENA_INVALID_ENTITY || gun == GARENA_INVALID_ENTITY || GARENA_AttachWeapon(&world, person, gun) != GARENA_OK) return -1;
    if (GARENA_PlayHumanoidAnim(&world, person, GARENA_HUMAN_WALK) != GARENA_OK || GARENA_SeekAnimation(&world, person, 0.25f) != GARENA_OK) return -1;
    shape.position = (GM_Vec3){-24.0f, 3.0f, -22.0f};
    decorative = GARENA_SpawnShape(&world, &shape);
    if (decorative == GARENA_INVALID_ENTITY) return -1;
    draw_entity(&world, person, 2);
    draw_entity(&world, gun, 2);
    draw_entity(&world, decorative, 2);
    human.position = (GM_Vec3){0.0f, 0.0f, 0.0f};
    person = GARENA_SpawnHumanoid(&gallery, &human);
    gun = GARENA_SpawnWeapon(&gallery, &rifle);
    if (person == GARENA_INVALID_ENTITY || gun == GARENA_INVALID_ENTITY) return -1;
    if (GARENA_PlayHumanoidAnim(&gallery, person, GARENA_HUMAN_IDLE) != GARENA_OK || GARENA_SeekAnimation(&gallery, person, 0.25f) != GARENA_OK) return -1;
    shown_boxes = map.box_count;
    shown_human_parts = GARENA_Get(&gallery, person)->part_count;
    shown_weapon_parts = GARENA_Get(&gallery, gun)->part_count;
    clip_x0 = 400;
    clip_x1 = W;
    clip_y0 = 0;
    clip_y1 = 440;
    draw_entity(&gallery, person, 0);
    draw_entity(&gallery, gun, 1);
    clip_x0 = 0;
    clip_x1 = W;
    clip_y0 = 0;
    clip_y1 = H;
    rect(20, 448, 160, 8, 48, 128, 220);
    rect(420, 448, 160, 8, 220, 100, 40);
    return 0;
}

int main(int argc, char** argv)
{
    const char* shot = NULL;
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shot = argv[++i];
        else if (strcmp(argv[i], "--auto") != 0) return 2;
    }
    crc_init();
    if (render() != 0) return 1;
    memcpy(fb2, fb, sizeof fb);
    if (render() != 0 || memcmp(fb, fb2, sizeof fb) != 0) return 1;
    if (shot && write_png(shot) != 0) return 1;
    printf("garena visual: boxes=%u human_parts=%u weapon_parts=%u png=%s\n",
           shown_boxes, shown_human_parts, shown_weapon_parts, shot ? shot : "memoria");
    return 0;
}
