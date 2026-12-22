#include "garena.h"

#include <math.h>
#include <string.h>

static bool ga_map_finite(float value)
{
    return isfinite((double)value) != 0;
}

void GARENA_MapInit(GarenaMap* map)
{
    if (map) memset(map, 0, sizeof *map);
}

GarenaResult GARENA_MapAddBox(GarenaMap* map, const GarenaBox* box)
{
    if (!map || !box || map->box_count >= GARENA_MAP_MAX_BOXES ||
        !ga_map_finite(box->center.x) || !ga_map_finite(box->center.y) || !ga_map_finite(box->center.z) ||
        !ga_map_finite(box->half.x) || !ga_map_finite(box->half.y) || !ga_map_finite(box->half.z) ||
        box->half.x <= 0.0f || box->half.y <= 0.0f || box->half.z <= 0.0f) return GARENA_ERR_ARG;
    map->boxes[map->box_count++] = *box;
    return GARENA_OK;
}

GarenaResult GARENA_MapAddRamp(GarenaMap* map, const GarenaRamp* ramp)
{
    if (!map || !ramp || map->ramp_count >= GARENA_MAP_MAX_RAMPS ||
        !ga_map_finite(ramp->x) || !ga_map_finite(ramp->z) || !ga_map_finite(ramp->width) ||
        !ga_map_finite(ramp->length) || !ga_map_finite(ramp->y0) || !ga_map_finite(ramp->y1) ||
        ramp->width <= 0.0f || ramp->length <= 0.0f || ramp->axis < GARENA_RAMP_Z ||
        ramp->axis > GARENA_RAMP_X) return GARENA_ERR_ARG;
    map->ramps[map->ramp_count++] = *ramp;
    return GARENA_OK;
}

float GARENA_MapHeight(const GarenaMap* map, float x, float z)
{
    uint32_t i;
    float best = 0.0f;
    if (!map || !ga_map_finite(x) || !ga_map_finite(z)) return 0.0f;
    for (i = 0; i < map->box_count; i++) {
        const GarenaBox* box = &map->boxes[i];
        if (x >= box->center.x - box->half.x && x <= box->center.x + box->half.x &&
            z >= box->center.z - box->half.z && z <= box->center.z + box->half.z) {
            float top = box->center.y + box->half.y;
            if (top > best) best = top;
        }
    }
    for (i = 0; i < map->ramp_count; i++) {
        const GarenaRamp* ramp = &map->ramps[i];
        float t;
        if (ramp->axis == GARENA_RAMP_Z) {
            float start = ramp->z - ramp->length * 0.5f;
            if (x < ramp->x - ramp->width * 0.5f || x > ramp->x + ramp->width * 0.5f ||
                z < start || z > start + ramp->length) continue;
            t = (z - start) / ramp->length;
        } else {
            float start = ramp->x - ramp->length * 0.5f;
            if (z < ramp->z - ramp->width * 0.5f || z > ramp->z + ramp->width * 0.5f ||
                x < start || x > start + ramp->length) continue;
            t = (x - start) / ramp->length;
        }
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        {
            float height = ramp->y0 + (ramp->y1 - ramp->y0) * t;
            if (height > best) best = height;
        }
    }
    return best;
}

static void ga_map_box(GarenaMap* map, float x, float y, float z,
                       float hx, float hy, float hz, uint32_t color)
{
    GarenaBox box;
    box.center = (GM_Vec3){x, y, z};
    box.half = (GM_Vec3){hx, hy, hz};
    box.color = color;
    (void)GARENA_MapAddBox(map, &box);
}

static void ga_map_ramp(GarenaMap* map, float x, float z, float width, float length,
                        float y0, float y1, GarenaRampAxis axis, uint32_t color)
{
    GarenaRamp ramp;
    ramp.x = x;
    ramp.z = z;
    ramp.width = width;
    ramp.length = length;
    ramp.y0 = y0;
    ramp.y1 = y1;
    ramp.axis = axis;
    ramp.color = color;
    (void)GARENA_MapAddRamp(map, &ramp);
}

void GARENA_MapArena(GarenaMap* map)
{
    uint32_t i;
    if (!map) return;
    GARENA_MapInit(map);
    ga_map_box(map, 0.0f, -0.5f, 0.0f, 36.0f, 0.5f, 36.0f, 0x303038ffu);
    ga_map_box(map, 0.0f, 2.0f, -36.0f, 36.0f, 2.0f, 0.5f, 0x505864ffu);
    ga_map_box(map, 0.0f, 2.0f, 36.0f, 36.0f, 2.0f, 0.5f, 0x505864ffu);
    ga_map_box(map, -36.0f, 2.0f, 0.0f, 0.5f, 2.0f, 36.0f, 0x505864ffu);
    ga_map_box(map, 36.0f, 2.0f, 0.0f, 0.5f, 2.0f, 36.0f, 0x505864ffu);

    ga_map_box(map, 0.0f, 1.0f, 0.0f, 8.0f, 1.0f, 6.0f, 0x606870ffu);
    ga_map_ramp(map, 0.0f, -8.0f, 6.0f, 4.0f, 0.0f, 2.0f, GARENA_RAMP_Z, 0x407080ffu);
    ga_map_ramp(map, 0.0f, 8.0f, 6.0f, 4.0f, 2.0f, 0.0f, GARENA_RAMP_Z, 0x407080ffu);
    ga_map_ramp(map, -10.0f, 0.0f, 4.0f, 4.0f, 0.0f, 2.0f, GARENA_RAMP_X, 0x407080ffu);
    for (i = 0; i < 8; i++) {
        float top = 2.0f - (float)i * 0.25f;
        ga_map_box(map, 8.25f + (float)i * 0.5f, top * 0.5f, 0.0f,
                   0.25f, top * 0.5f, 2.0f, 0x808890ffu);
    }

    ga_map_box(map, -24.0f, 0.75f, -22.0f, 1.5f, 0.75f, 1.5f, 0xa06a32ffu);
    ga_map_box(map, -24.0f, 2.25f, -22.0f, 1.5f, 0.75f, 1.5f, 0xb07a42ffu);
    ga_map_box(map, -18.0f, 0.5f, -20.0f, 3.0f, 0.5f, 0.5f, 0x707880ffu);
    ga_map_box(map, -28.0f, 2.0f, -16.0f, 1.0f, 2.0f, 1.0f, 0x606870ffu);
    ga_map_box(map, -20.0f, 0.75f, -28.0f, 2.0f, 0.75f, 1.0f, 0xa06a32ffu);

    ga_map_box(map, 24.0f, 1.0f, 24.0f, 5.0f, 1.0f, 5.0f, 0x606870ffu);
    ga_map_ramp(map, 24.0f, 17.0f, 4.0f, 4.0f, 0.0f, 2.0f, GARENA_RAMP_Z, 0x407080ffu);
    ga_map_box(map, 20.0f, 0.75f, 20.0f, 1.5f, 0.75f, 1.5f, 0xa06a32ffu);
    ga_map_box(map, 28.0f, 0.75f, 18.0f, 1.0f, 0.75f, 2.0f, 0xb07a42ffu);
    ga_map_box(map, 18.0f, 0.5f, 28.0f, 3.0f, 0.5f, 0.5f, 0x707880ffu);

    ga_map_box(map, -5.0f, 0.75f, 10.0f, 1.5f, 0.75f, 1.0f, 0xa06a32ffu);
    ga_map_box(map, 5.0f, 0.75f, -10.0f, 1.5f, 0.75f, 1.0f, 0xa06a32ffu);
    ga_map_box(map, -16.0f, 2.0f, 8.0f, 0.8f, 2.0f, 0.8f, 0x606870ffu);
    ga_map_box(map, 16.0f, 2.0f, -8.0f, 0.8f, 2.0f, 0.8f, 0x606870ffu);
    ga_map_box(map, -28.0f, 1.0f, 4.0f, 1.0f, 1.0f, 3.0f, 0x707880ffu);
    ga_map_box(map, 28.0f, 1.0f, -4.0f, 1.0f, 1.0f, 3.0f, 0x707880ffu);
    ga_map_box(map, 0.0f, 0.5f, 18.0f, 4.0f, 0.5f, 0.5f, 0x707880ffu);
    ga_map_box(map, 0.0f, 0.5f, -18.0f, 4.0f, 0.5f, 0.5f, 0x707880ffu);

    map->spawns[0] = (GM_Vec3){-30.0f, 0.0f, 30.0f};
    map->spawns[1] = (GM_Vec3){30.0f, 0.0f, -30.0f};
    map->spawns[2] = (GM_Vec3){-30.0f, 0.0f, -30.0f};
    map->spawns[3] = (GM_Vec3){30.0f, 0.0f, 30.0f};
    for (i = 0; i < 4; i++) map->spawns[i].y = GARENA_MapHeight(map, map->spawns[i].x, map->spawns[i].z);
}
