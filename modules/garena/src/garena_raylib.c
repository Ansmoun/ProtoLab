#include "garena_raylib.h"

#include "raymath.h"

#include <math.h>
#include <string.h>

static Matrix ga_matrix(const GM_Mat4* source)
{
    Matrix out;
    out.m0 = source->m[0];
    out.m1 = source->m[1];
    out.m2 = source->m[2];
    out.m3 = source->m[3];
    out.m4 = source->m[4];
    out.m5 = source->m[5];
    out.m6 = source->m[6];
    out.m7 = source->m[7];
    out.m8 = source->m[8];
    out.m9 = source->m[9];
    out.m10 = source->m[10];
    out.m11 = source->m[11];
    out.m12 = source->m[12];
    out.m13 = source->m[13];
    out.m14 = source->m[14];
    out.m15 = source->m[15];
    return out;
}

static Vector3 ga_vector(GM_Vec3 value)
{
    return (Vector3){ value.x, value.y, value.z };
}

static float ga_basis_length(const GM_Mat4* matrix, GM_Vec3 axis)
{
    return GM_Vec3Len(GM_Mat4TransformDir(matrix, axis));
}

int GARaylibInit(GARaylibRenderer* renderer)
{
    if (!renderer) return -1;
    memset(renderer, 0, sizeof *renderer);
    renderer->cube = GenMeshCube(2.0f, 2.0f, 2.0f);
    renderer->sphere = GenMeshSphere(1.0f, 8, 12);
    renderer->cylinder = GenMeshCylinder(1.0f, 2.0f, 12);
    renderer->material = LoadMaterialDefault();
    renderer->material.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
    renderer->material.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
    renderer->ready = renderer->cube.vertexCount > 0 && renderer->sphere.vertexCount > 0 &&
                      renderer->cylinder.vertexCount > 0;
    return renderer->ready ? 0 : -1;
}

void GARaylibShutdown(GARaylibRenderer* renderer)
{
    if (!renderer) return;
    if (renderer->cube.vertexCount > 0) UnloadMesh(renderer->cube);
    if (renderer->sphere.vertexCount > 0) UnloadMesh(renderer->sphere);
    if (renderer->cylinder.vertexCount > 0) UnloadMesh(renderer->cylinder);
    if (renderer->material.shader.id > 0) UnloadMaterial(renderer->material);
    memset(renderer, 0, sizeof *renderer);
}

Color GARaylibColor(uint32_t color)
{
    return (Color){ (unsigned char)(color >> 24),
                    (unsigned char)(color >> 16),
                    (unsigned char)(color >> 8),
                    (unsigned char)color };
}

static void ga_draw_box(Vector3 center, Vector3 half, Color color)
{
    if (fabsf(center.y + half.y) < 0.0001f && (half.x > 8.0f || half.z > 8.0f)) {
        int nx = (int)ceilf(half.x * 2.0f / 8.0f);
        int nz = (int)ceilf(half.z * 2.0f / 8.0f);
        if (nx < 1) nx = 1;
        if (nz < 1) nz = 1;
        for (int iz = 0; iz < nz; iz++) {
            for (int ix = 0; ix < nx; ix++) {
                float x = center.x - half.x + (float)ix * (half.x * 2.0f / (float)nx) +
                          half.x / (float)nx;
                float z = center.z - half.z + (float)iz * (half.z * 2.0f / (float)nz) +
                          half.z / (float)nz;
                DrawCube((Vector3){ x, center.y, z }, half.x * 2.0f / (float)nx,
                         half.y * 2.0f, half.z * 2.0f / (float)nz, color);
            }
        }
        return;
    }
    DrawCube(center, half.x * 2.0f, half.y * 2.0f, half.z * 2.0f, color);
}

void GARaylibDrawMap(const GARaylibRenderer* renderer, const GarenaMap* map)
{
    (void)renderer;
    if (!map) return;
    for (uint32_t i = 0; i < map->box_count; i++) {
        const GarenaBox* box = &map->boxes[i];
        Color color = GARaylibColor(box->color);
        ga_draw_box(ga_vector(box->center), ga_vector(box->half), color);
        if (box->half.x < 8.0f && box->half.z < 8.0f) {
            DrawCubeWires(ga_vector(box->center), box->half.x * 2.0f,
                          box->half.y * 2.0f, box->half.z * 2.0f,
                          (Color){ 45, 48, 55, 255 });
        }
    }
    for (uint32_t i = 0; i < map->ramp_count; i++) {
        const GarenaRamp* ramp = &map->ramps[i];
        const int segments = 8;
        for (int s = 0; s < segments; s++) {
            float t0 = (float)s / (float)segments;
            float t1 = (float)(s + 1) / (float)segments;
            float tm = (t0 + t1) * 0.5f;
            float top = ramp->y0 + (ramp->y1 - ramp->y0) * tm;
            if (top <= 0.0f) continue;
            float along0 = -ramp->length * 0.5f + ramp->length * t0;
            float along1 = -ramp->length * 0.5f + ramp->length * t1;
            float along = (along0 + along1) * 0.5f;
            float x = ramp->axis == GARENA_RAMP_X ? ramp->x + along : ramp->x;
            float z = ramp->axis == GARENA_RAMP_Z ? ramp->z + along : ramp->z;
            float hx = ramp->axis == GARENA_RAMP_X ? (along1 - along0) * 0.5f : ramp->width * 0.5f;
            float hz = ramp->axis == GARENA_RAMP_Z ? (along1 - along0) * 0.5f : ramp->width * 0.5f;
            DrawCube((Vector3){ x, top * 0.5f, z }, hx * 2.0f, top, hz * 2.0f,
                     GARaylibColor(ramp->color));
        }
    }
}

void GARaylibDrawEntity(const GARaylibRenderer* renderer, const GarenaWorld* world,
                        GarenaEntity id)
{
    const GarenaEntityData* entity = GARENA_Get(world, id);
    if (!entity || !renderer || !renderer->ready) return;
    for (uint32_t i = 0; i < entity->part_count; i++) {
        const GarenaPart* part = &entity->parts[i];
        GM_Mat4 transform;
        if (!part->enabled || GARENA_GetPartMatrix(world, id, i, &transform) != GARENA_OK) continue;
        Mesh mesh = part->shape == GARENA_SHAPE_SPHERE ? renderer->sphere
                    : part->shape == GARENA_SHAPE_CAPSULE ? renderer->cylinder
                                                      : renderer->cube;
        Material material = renderer->material;
        material.maps[MATERIAL_MAP_DIFFUSE].color = GARaylibColor(part->color);
        DrawMesh(mesh, material, ga_matrix(&transform));
    }
}

void GARaylibDrawEntityPrimitives(const GarenaWorld* world, GarenaEntity id)
{
    const GarenaEntityData* entity = GARENA_Get(world, id);
    if (!entity) return;
    for (uint32_t i = 0; i < entity->part_count; i++) {
        const GarenaPart* part = &entity->parts[i];
        GM_Mat4 matrix;
        if (!part->enabled || GARENA_GetPartMatrix(world, id, i, &matrix) != GARENA_OK) continue;
        GM_Vec3 center = GM_Mat4TransformPoint(&matrix, (GM_Vec3){ 0.0f, 0.0f, 0.0f });
        float lx = ga_basis_length(&matrix, (GM_Vec3){ 1.0f, 0.0f, 0.0f });
        float ly = ga_basis_length(&matrix, (GM_Vec3){ 0.0f, 1.0f, 0.0f });
        float lz = ga_basis_length(&matrix, (GM_Vec3){ 0.0f, 0.0f, 1.0f });
        Color color = GARaylibColor(part->color);
        if (part->shape == GARENA_SHAPE_SPHERE) {
            float radius = (lx + ly + lz) / 3.0f;
            DrawSphere(ga_vector(center), radius, color);
        } else if (part->shape == GARENA_SHAPE_CAPSULE) {
            GM_Vec3 axis = GM_Mat4TransformDir(&matrix, (GM_Vec3){ 0.0f, 1.0f, 0.0f });
            bool ok = false;
            axis = GM_Vec3Norm(axis, &ok);
            if (!ok) continue;
            GM_Vec3 a = GM_Vec3Sub(center, GM_Vec3Scale(axis, ly));
            GM_Vec3 b = GM_Vec3Add(center, GM_Vec3Scale(axis, ly));
            DrawCylinderEx(ga_vector(a), ga_vector(b), (lx + lz) * 0.5f,
                           (lx + lz) * 0.5f, 12, color);
        } else {
            DrawCube(ga_vector(center), lx * 2.0f, ly * 2.0f, lz * 2.0f, color);
        }
    }
}
