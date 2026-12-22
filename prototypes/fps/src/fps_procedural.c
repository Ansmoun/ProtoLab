#include "fps_procedural.h"

#include <math.h>
#include <string.h>

static int ga_add_fps_box(FpsMap* map, GM_Vec3 center, GM_Vec3 half)
{
    return fps_map_add(map, center.x, center.y, center.z, half.x, half.y, half.z) < 0 ? -1 : 0;
}

static int ga_convert_floor(FpsMap* destination, const GarenaBox* box)
{
    int nx = (int)ceilf(box->half.x * 2.0f / 8.0f);
    int nz = (int)ceilf(box->half.z * 2.0f / 8.0f);
    if (nx < 1) nx = 1;
    if (nz < 1) nz = 1;
    GM_Vec3 half = { box->half.x / (float)nx, box->half.y, box->half.z / (float)nz };
    for (int iz = 0; iz < nz; iz++) {
        for (int ix = 0; ix < nx; ix++) {
            GM_Vec3 center = {
                box->center.x - box->half.x + ((float)ix + 0.5f) * half.x * 2.0f,
                box->center.y,
                box->center.z - box->half.z + ((float)iz + 0.5f) * half.z * 2.0f
            };
            if (ga_add_fps_box(destination, center, half) != 0) return -1;
        }
    }
    return 0;
}

int fps_procedural_map_to_fps(const GarenaMap* source, FpsMap* destination)
{
    if (!source || !destination) return -1;
    fps_map_clear(destination);
    for (uint32_t i = 0; i < source->box_count; i++) {
        const GarenaBox* box = &source->boxes[i];
        float top = box->center.y + box->half.y;
        if (fabsf(top) < 0.0001f && (box->half.x > 8.0f || box->half.z > 8.0f)) {
            if (ga_convert_floor(destination, box) != 0) return -1;
        } else if (ga_add_fps_box(destination, box->center, box->half) != 0) return -1;
    }
    for (uint32_t i = 0; i < source->ramp_count; i++) {
        const GarenaRamp* ramp = &source->ramps[i];
        const int segments = 8;
        for (int s = 0; s < segments; s++) {
            float t0 = (float)s / (float)segments;
            float t1 = (float)(s + 1) / (float)segments;
            float tm = (t0 + t1) * 0.5f;
            float top = ramp->y0 + (ramp->y1 - ramp->y0) * tm;
            if (top <= 0.0f) continue;
            float a0 = -ramp->length * 0.5f + ramp->length * t0;
            float a1 = -ramp->length * 0.5f + ramp->length * t1;
            float along = (a0 + a1) * 0.5f;
            GM_Vec3 center = {
                ramp->axis == GARENA_RAMP_X ? ramp->x + along : ramp->x,
                top * 0.5f,
                ramp->axis == GARENA_RAMP_Z ? ramp->z + along : ramp->z
            };
            GM_Vec3 half = {
                ramp->axis == GARENA_RAMP_X ? (a1 - a0) * 0.5f : ramp->width * 0.5f,
                top * 0.5f,
                ramp->axis == GARENA_RAMP_Z ? (a1 - a0) * 0.5f : ramp->width * 0.5f
            };
            if (ga_add_fps_box(destination, center, half) != 0) return -1;
        }
    }
    return destination->count > 0 ? 0 : -1;
}

int fps_procedural_init(FpsProcedural* procedural)
{
    if (!procedural) return -1;
    memset(procedural, 0, sizeof *procedural);
    if (GARENA_Init(&procedural->world) != GARENA_OK) return -1;
    GARENA_MapArena(&procedural->map);
    GarenaWeaponDef weapon;
    memset(&weapon, 0, sizeof weapon);
    weapon.kind = GARENA_WEAPON_RIFLE;
    weapon.scale = 0.75f;
    weapon.color = 0xa06a32ffu;
    procedural->view_weapon = GARENA_SpawnWeapon(&procedural->world, &weapon);
    if (procedural->view_weapon == GARENA_INVALID_ENTITY) {
        fps_procedural_shutdown(procedural);
        return -1;
    }
    for (int i = 0; i < FPS_PROC_MAX_ACTORS; i++) {
        procedural->actors[i] = GARENA_INVALID_ENTITY;
        procedural->weapons[i] = GARENA_INVALID_ENTITY;
        procedural->animation[i] = -1;
    }
    return 0;
}

void fps_procedural_shutdown(FpsProcedural* procedural)
{
    if (!procedural) return;
    GARENA_Shutdown(&procedural->world);
    procedural->actor_count = 0;
    procedural->view_weapon = GARENA_INVALID_ENTITY;
}

int fps_procedural_spawn(FpsProcedural* procedural, const FpsTargetSet* range)
{
    if (!procedural || !range) return -1;
    for (int i = 0; i < procedural->actor_count; i++) {
        if (procedural->actors[i] != GARENA_INVALID_ENTITY) (void)GARENA_Destroy(&procedural->world, procedural->actors[i]);
        procedural->actors[i] = GARENA_INVALID_ENTITY;
        procedural->weapons[i] = GARENA_INVALID_ENTITY;
    }
    procedural->actor_count = 0;
    int count = range->count < FPS_PROC_MAX_ACTORS ? range->count : FPS_PROC_MAX_ACTORS;
    for (int i = 0; i < count; i++) {
        const FpsTarget* target = &range->targets[i];
        GarenaHumanoidDef human;
        memset(&human, 0, sizeof human);
        human.position = (GM_Vec3){ target->x, target->y - target->hy, target->z };
        human.height = 1.8f;
        human.color = i % 2 == 0 ? 0x909090ffu : 0x806040ffu;
        GarenaEntity actor = GARENA_SpawnHumanoid(&procedural->world, &human);
        if (actor == GARENA_INVALID_ENTITY) return -1;
        GarenaWeaponDef weapon;
        memset(&weapon, 0, sizeof weapon);
        weapon.kind = i % 3 == 0 ? GARENA_WEAPON_RIFLE : i % 3 == 1 ? GARENA_WEAPON_PISTOL : GARENA_WEAPON_KNIFE;
        weapon.scale = 0.8f;
        weapon.color = 0xa06a32ffu;
        GarenaEntity gun = GARENA_SpawnWeapon(&procedural->world, &weapon);
        if (gun == GARENA_INVALID_ENTITY || GARENA_AttachWeapon(&procedural->world, actor, gun) != GARENA_OK) return -1;
        if (GARENA_PlayHumanoidAnim(&procedural->world, actor, GARENA_HUMAN_IDLE) != GARENA_OK) return -1;
        procedural->actors[i] = actor;
        procedural->weapons[i] = gun;
        procedural->animation[i] = GARENA_HUMAN_IDLE;
        procedural->last_x[i] = target->x;
        procedural->last_z[i] = target->z;
        procedural->actor_count++;
    }
    return 0;
}

void fps_procedural_sync(FpsProcedural* procedural, const FpsTargetSet* range,
                         const FpsPlayer* player, float dt)
{
    if (!procedural || !range || !player) return;
    int count = procedural->actor_count;
    if (count > range->count) count = range->count;
    for (int i = 0; i < count; i++) {
        const FpsTarget* target = &range->targets[i];
        GarenaEntity actor = procedural->actors[i];
        if (actor == GARENA_INVALID_ENTITY) continue;
        float yaw = atan2f(player->x - target->x, player->z - target->z);
        float death = target->alive ? 0.0f : -0.45f;
        GM_Vec3 position = { target->x, target->y - target->hy + death, target->z };
        (void)GARENA_SetTransform(&procedural->world, actor, position,
                              GM_QuatFromAxisAngle((GM_Vec3){ 0.0f, 1.0f, 0.0f }, yaw),
                              (GM_Vec3){ 1.0f, 1.0f, 1.0f });
        float dx = target->x - procedural->last_x[i];
        float dz = target->z - procedural->last_z[i];
        int moving = dx * dx + dz * dz > 0.0001f;
        procedural->last_x[i] = target->x;
        procedural->last_z[i] = target->z;
        float distance_x = player->x - target->x;
        float distance_z = player->z - target->z;
        int state = !target->alive ? GARENA_HUMAN_IDLE
                          : moving ? GARENA_HUMAN_WALK
                          : distance_x * distance_x + distance_z * distance_z < 144.0f
                              ? GARENA_HUMAN_ATTACK : GARENA_HUMAN_IDLE;
        if (state != procedural->animation[i]) {
            if (GARENA_PlayHumanoidAnim(&procedural->world, actor, (GarenaHumanoidAnim)state) == GARENA_OK)
                procedural->animation[i] = state;
        }
    }
    float cp = cosf(player->pitch);
    GM_Vec3 forward = { -sinf(player->yaw) * cp, sinf(player->pitch), -cosf(player->yaw) * cp };
    GM_Vec3 right = { cosf(player->yaw), 0.0f, -sinf(player->yaw) };
    GM_Vec3 position = {
        player->x + forward.x * 0.55f + right.x * 0.25f,
        player->y + player->eye + forward.y * 0.55f - 0.22f,
        player->z + forward.z * 0.55f + right.z * 0.25f
    };
    GM_Quat yaw = GM_QuatFromAxisAngle((GM_Vec3){ 0.0f, 1.0f, 0.0f }, player->yaw);
    GM_Quat pitch = GM_QuatFromAxisAngle((GM_Vec3){ 1.0f, 0.0f, 0.0f }, player->pitch);
    GM_Quat rotation = GM_QuatMul(&yaw, &pitch);
    (void)GARENA_SetTransform(&procedural->world, procedural->view_weapon, position, rotation,
                          (GM_Vec3){ 1.0f, 1.0f, 1.0f });
    GARENA_Tick(&procedural->world, dt);
}

const GarenaWorld* fps_procedural_world(const FpsProcedural* procedural)
{
    return procedural ? &procedural->world : NULL;
}

GarenaEntity fps_procedural_view_weapon(const FpsProcedural* procedural)
{
    return procedural ? procedural->view_weapon : GARENA_INVALID_ENTITY;
}
