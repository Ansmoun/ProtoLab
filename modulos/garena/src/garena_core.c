#include "garena.h"

#include <math.h>
#include <string.h>

static GarenaResult ga_fail(GarenaWorld* world, GarenaResult result)
{
    if (world) world->last_error = result;
    return result;
}

static bool ga_finite(float value)
{
    return isfinite((double)value) != 0;
}

static bool ga_finite_vec(GM_Vec3 value)
{
    return ga_finite(value.x) && ga_finite(value.y) && ga_finite(value.z);
}

static bool ga_finite_quat(GM_Quat value)
{
    return ga_finite(value.x) && ga_finite(value.y) && ga_finite(value.z) && ga_finite(value.w);
}

static GarenaEntityData* ga_entity(GarenaWorld* world, GarenaEntity id)
{
    uint32_t index;
    if (!world || id == GARENA_INVALID_ENTITY) return NULL;
    index = (id & 0xffffu) - 1u;
    if (index >= GARENA_MAX_ENTITIES) return NULL;
    if (!world->entities[index].used || world->entities[index].generation != (id >> 16)) return NULL;
    return &world->entities[index];
}

static const GarenaEntityData* ga_entity_const(const GarenaWorld* world, GarenaEntity id)
{
    return ga_entity((GarenaWorld*)world, id);
}

static uint32_t ga_next_generation(uint32_t generation)
{
    generation++;
    if (generation == 0 || generation > 65535u) generation = 1;
    return generation;
}

static GarenaEntity ga_make_id(uint32_t generation, uint32_t index)
{
    GarenaEntity id = (generation << 16) | (index + 1u);
    return id;
}

static GM_Quat ga_normalized_quat(GM_Quat value, bool* ok)
{
    GM_Quat result;
    if (value.x == 0.0f && value.y == 0.0f && value.z == 0.0f && value.w == 0.0f) {
        if (ok) *ok = true;
        return GM_QuatIdentity();
    }
    if (!ga_finite_quat(value) || !GM_QuatNorm(&value, &result)) {
        if (ok) *ok = false;
        return GM_QuatIdentity();
    }
    if (ok) *ok = true;
    return result;
}

static GM_Quat ga_nlerp(GM_Quat a, GM_Quat b, float t)
{
    GM_Quat q;
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (dot < 0.0f) {
        b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w;
    }
    q.x = a.x + (b.x - a.x) * t;
    q.y = a.y + (b.y - a.y) * t;
    q.z = a.z + (b.z - a.z) * t;
    q.w = a.w + (b.w - a.w) * t;
    return ga_normalized_quat(q, NULL);
}

static uint32_t ga_tint(uint32_t color, float factor)
{
    uint32_t r = (color >> 24) & 0xffu;
    uint32_t g = (color >> 16) & 0xffu;
    uint32_t b = (color >> 8) & 0xffu;
    uint32_t a = color & 0xffu;
    r = (uint32_t)(r * factor);
    g = (uint32_t)(g * factor);
    b = (uint32_t)(b * factor);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return (r << 24) | (g << 16) | (b << 8) | a;
}

static void ga_copy_name(GarenaEntityData* entity, const char* name)
{
    entity->name[0] = '\0';
    if (name) {
        strncpy(entity->name, name, GARENA_MAX_NAME);
        entity->name[GARENA_MAX_NAME] = '\0';
    }
}

static bool ga_name_unique(const GarenaWorld* world, const char* name)
{
    uint32_t i;
    if (!name || !name[0]) return true;
    if (strlen(name) > GARENA_MAX_NAME) return false;
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) {
        if (world->entities[i].used && strcmp(world->entities[i].name, name) == 0) return false;
    }
    return true;
}

static GarenaEntity ga_alloc(GarenaWorld* world, const char* name)
{
    uint32_t i;
    GarenaEntityData* entity = NULL;
    GarenaEntity id;
    if (!ga_name_unique(world, name)) {
        ga_fail(world, GARENA_ERR_ARG);
        return GARENA_INVALID_ENTITY;
    }
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) {
        if (!world->entities[i].used) {
            entity = &world->entities[i];
            break;
        }
    }
    if (!entity) {
        ga_fail(world, GARENA_ERR_FULL);
        return GARENA_INVALID_ENTITY;
    }
    entity->generation = ga_next_generation(entity->generation);
    entity->used = true;
    entity->parent = GARENA_INVALID_ENTITY;
    entity->position = (GM_Vec3){0.0f, 0.0f, 0.0f};
    entity->scale = (GM_Vec3){1.0f, 1.0f, 1.0f};
    entity->rotation = GM_QuatIdentity();
    entity->mesh_id = 0;
    entity->part_count = 0;
    entity->weapon_part = -1;
    entity->anim_playing = false;
    entity->anim_loop = false;
    entity->anim_time = entity->anim_duration = 0.0f;
    entity->track_count = 0;
    memset(entity->tracks, 0, sizeof entity->tracks);
    ga_copy_name(entity, name);
    world->spawned++;
    id = ga_make_id(entity->generation, i);
    return id;
}

GarenaResult GARENA_Init(GarenaWorld* world)
{
    if (!world) return GARENA_ERR_ARG;
    memset(world, 0, sizeof *world);
    world->last_error = GARENA_OK;
    return GARENA_OK;
}

void GARENA_Shutdown(GarenaWorld* world)
{
    if (world) memset(world, 0, sizeof *world);
}

GarenaResult GARENA_GetError(const GarenaWorld* world)
{
    return world ? world->last_error : GARENA_ERR_ARG;
}

uint32_t GARENA_EntityCount(const GarenaWorld* world)
{
    uint32_t i, count = 0;
    if (!world) return 0;
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) if (world->entities[i].used) count++;
    return count;
}

const GarenaEntityData* GARENA_Get(const GarenaWorld* world, GarenaEntity id)
{
    return ga_entity_const(world, id);
}

static void ga_part(GarenaEntityData* entity, uint32_t index, GarenaShape shape, GarenaPartRole role,
                    GM_Vec3 position, GM_Vec3 scale, uint32_t color)
{
    GarenaPart* part = &entity->parts[index];
    memset(part, 0, sizeof *part);
    part->shape = shape;
    part->role = role;
    part->position = position;
    part->scale = scale;
    part->rotation = GM_QuatIdentity();
    part->color = color;
    part->enabled = true;
    entity->part_count = index + 1;
}

static int ga_role(const GarenaEntityData* entity, GarenaPartRole role)
{
    uint32_t i;
    for (i = 0; i < entity->part_count; i++) if (entity->parts[i].role == role) return (int)i;
    return -1;
}

static void ga_build_humanoid(GarenaEntityData* entity)
{
    float h = entity->height > 0.0f ? entity->height : 1.8f;
    uint32_t c = entity->color ? entity->color : 0x808080ffu;
    entity->part_count = 0;
    ga_part(entity, 0, GARENA_SHAPE_SPHERE, GARENA_ROLE_HIPS,
            (GM_Vec3){0.0f, 0.92f * h, 0.0f}, (GM_Vec3){0.24f * h, 0.18f * h, 0.18f * h}, c);
    ga_part(entity, 1, GARENA_SHAPE_BOX, GARENA_ROLE_SPINE,
            (GM_Vec3){0.0f, 1.25f * h, 0.0f}, (GM_Vec3){0.25f * h, 0.34f * h, 0.16f * h}, ga_tint(c, 0.9f));
    ga_part(entity, 2, GARENA_SHAPE_SPHERE, GARENA_ROLE_HEAD,
            (GM_Vec3){0.0f, 1.65f * h, 0.0f}, (GM_Vec3){0.18f * h, 0.18f * h, 0.18f * h}, ga_tint(c, 1.2f));
    ga_part(entity, 3, GARENA_SHAPE_CAPSULE, GARENA_ROLE_LEFT_ARM,
            (GM_Vec3){-0.36f * h, 1.25f * h, 0.0f}, (GM_Vec3){0.09f * h, 0.28f * h, 0.09f * h}, c);
    ga_part(entity, 4, GARENA_SHAPE_CAPSULE, GARENA_ROLE_RIGHT_ARM,
            (GM_Vec3){0.36f * h, 1.25f * h, 0.0f}, (GM_Vec3){0.09f * h, 0.28f * h, 0.09f * h}, c);
    ga_part(entity, 5, GARENA_SHAPE_CAPSULE, GARENA_ROLE_LEFT_FOREARM,
            (GM_Vec3){-0.42f * h, 0.95f * h, 0.0f}, (GM_Vec3){0.075f * h, 0.25f * h, 0.075f * h}, ga_tint(c, 0.85f));
    ga_part(entity, 6, GARENA_SHAPE_CAPSULE, GARENA_ROLE_RIGHT_FOREARM,
            (GM_Vec3){0.42f * h, 0.95f * h, 0.0f}, (GM_Vec3){0.075f * h, 0.25f * h, 0.075f * h}, ga_tint(c, 0.85f));
    ga_part(entity, 7, GARENA_SHAPE_CAPSULE, GARENA_ROLE_LEFT_LEG,
            (GM_Vec3){-0.14f * h, 0.48f * h, 0.0f}, (GM_Vec3){0.11f * h, 0.38f * h, 0.11f * h}, ga_tint(c, 0.75f));
    ga_part(entity, 8, GARENA_SHAPE_CAPSULE, GARENA_ROLE_RIGHT_LEG,
            (GM_Vec3){0.14f * h, 0.48f * h, 0.0f}, (GM_Vec3){0.11f * h, 0.38f * h, 0.11f * h}, ga_tint(c, 0.75f));
    ga_part(entity, 9, GARENA_SHAPE_BOX, GARENA_ROLE_LEFT_FOOT,
            (GM_Vec3){-0.14f * h, 0.08f * h, 0.08f * h}, (GM_Vec3){0.12f * h, 0.08f * h, 0.22f * h}, ga_tint(c, 0.6f));
    ga_part(entity, 10, GARENA_SHAPE_BOX, GARENA_ROLE_RIGHT_FOOT,
            (GM_Vec3){0.14f * h, 0.08f * h, 0.08f * h}, (GM_Vec3){0.12f * h, 0.08f * h, 0.22f * h}, ga_tint(c, 0.6f));
}

static void ga_build_weapon(GarenaEntityData* entity)
{
    float s = entity->height > 0.0f ? entity->height : 1.0f;
    uint32_t metal = 0x353b46ffu;
    uint32_t accent = entity->color ? entity->color : 0xa06a32ffu;
    GM_Quat align_z = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, 1.57079632f);
    entity->part_count = 0;
    entity->weapon_part = 0;
    if (entity->weapon_kind == GARENA_WEAPON_KNIFE) {
        ga_part(entity, 0, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
                (GM_Vec3){0.0f, 0.0f, -0.28f * s}, (GM_Vec3){0.035f * s, 0.018f * s, 0.34f * s}, metal);
        ga_part(entity, 1, GARENA_SHAPE_CAPSULE, GARENA_ROLE_GENERIC,
                (GM_Vec3){0.0f, 0.0f, -0.62f * s}, (GM_Vec3){0.025f * s, 0.10f * s, 0.025f * s}, metal);
        entity->parts[1].rotation = align_z;
        ga_part(entity, 2, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
                (GM_Vec3){0.0f, 0.0f, 0.13f * s}, (GM_Vec3){0.055f * s, 0.055f * s, 0.15f * s}, accent);
        return;
    }
    ga_part(entity, 0, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, 0.0f, 0.0f}, (GM_Vec3){0.12f * s, 0.09f * s, 0.30f * s}, metal);
    ga_part(entity, 1, GARENA_SHAPE_CAPSULE, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, 0.025f * s, -0.38f * s}, (GM_Vec3){0.035f * s, 0.22f * s, 0.035f * s}, ga_tint(metal, 1.3f));
    entity->parts[1].rotation = align_z;
    ga_part(entity, 2, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, -0.15f * s, 0.10f * s}, (GM_Vec3){0.075f * s, 0.16f * s, 0.085f * s}, accent);
    entity->parts[2].rotation = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, -0.25f);
    ga_part(entity, 3, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, -0.10f * s, -0.10f * s}, (GM_Vec3){0.065f * s, 0.14f * s, 0.10f * s}, ga_tint(accent, 0.8f));
    ga_part(entity, 4, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, 0.02f * s, 0.34f * s}, (GM_Vec3){0.09f * s, 0.10f * s, 0.18f * s}, metal);
    ga_part(entity, 5, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
            (GM_Vec3){0.0f, 0.13f * s, -0.05f * s}, (GM_Vec3){0.035f * s, 0.045f * s, 0.08f * s}, ga_tint(metal, 1.5f));
    if (entity->weapon_kind == GARENA_WEAPON_RIFLE) {
        ga_part(entity, 6, GARENA_SHAPE_BOX, GARENA_ROLE_GENERIC,
                (GM_Vec3){0.0f, -0.02f * s, -0.28f * s}, (GM_Vec3){0.07f * s, 0.07f * s, 0.16f * s}, accent);
    }
}

static void ga_rebuild_parts(GarenaEntityData* entity)
{
    entity->part_count = 0;
    entity->weapon_part = -1;
    if (entity->kind == GARENA_KIND_HUMANOID) ga_build_humanoid(entity);
    else if (entity->kind == GARENA_KIND_WEAPON) ga_build_weapon(entity);
    else {
        ga_part(entity, 0, entity->shape, GARENA_ROLE_GENERIC,
                (GM_Vec3){0.0f, 0.0f, 0.0f}, entity->shape_scale, entity->color);
    }
}

GarenaEntity GARENA_SpawnShape(GarenaWorld* world, const GarenaShapeDef* def)
{
    GarenaEntity id;
    GarenaEntityData* entity;
    bool ok;
    GM_Quat rotation;
    if (!world || !def || def->shape < GARENA_SHAPE_SPHERE || def->shape > GARENA_SHAPE_CAPSULE || !ga_finite_vec(def->position) ||
        !ga_finite_vec(def->scale) || def->scale.x <= 0.0f || def->scale.y <= 0.0f || def->scale.z <= 0.0f) {
        return ga_fail(world, GARENA_ERR_ARG), GARENA_INVALID_ENTITY;
    }
    rotation = ga_normalized_quat(def->rotation, &ok);
    if (!ok) return ga_fail(world, GARENA_ERR_ARG), GARENA_INVALID_ENTITY;
    id = ga_alloc(world, def->name);
    if (id == GARENA_INVALID_ENTITY) return id;
    entity = ga_entity(world, id);
    entity->kind = GARENA_KIND_SHAPE;
    entity->shape = def->shape;
    entity->shape_scale = def->scale;
    entity->position = def->position;
    entity->rotation = rotation;
    entity->color = def->color;
    entity->height = 1.0f;
    ga_rebuild_parts(entity);
    ga_fail(world, GARENA_OK);
    return id;
}

GarenaEntity GARENA_SpawnHumanoid(GarenaWorld* world, const GarenaHumanoidDef* def)
{
    GarenaEntity id;
    GarenaEntityData* entity;
    if (!world || !def || !ga_finite_vec(def->position) || !ga_finite(def->height) || def->height < 0.0f) {
        return ga_fail(world, GARENA_ERR_ARG), GARENA_INVALID_ENTITY;
    }
    id = ga_alloc(world, def->name);
    if (id == GARENA_INVALID_ENTITY) return id;
    entity = ga_entity(world, id);
    entity->kind = GARENA_KIND_HUMANOID;
    entity->position = def->position;
    entity->height = def->height > 0.0f ? def->height : 1.8f;
    entity->color = def->color;
    entity->mesh_id = def->mesh_id;
    if (entity->mesh_id) entity->part_count = 0;
    else ga_build_humanoid(entity);
    ga_fail(world, GARENA_OK);
    return id;
}

GarenaEntity GARENA_SpawnWeapon(GarenaWorld* world, const GarenaWeaponDef* def)
{
    GarenaEntity id;
    GarenaEntityData* entity;
    if (!world || !def || def->kind < GARENA_WEAPON_PISTOL || def->kind > GARENA_WEAPON_KNIFE || !ga_finite_vec(def->position) ||
        !ga_finite(def->scale) || def->scale <= 0.0f) {
        return ga_fail(world, GARENA_ERR_ARG), GARENA_INVALID_ENTITY;
    }
    id = ga_alloc(world, def->name);
    if (id == GARENA_INVALID_ENTITY) return id;
    entity = ga_entity(world, id);
    entity->kind = GARENA_KIND_WEAPON;
    entity->weapon_kind = def->kind;
    entity->position = def->position;
    entity->height = def->scale;
    entity->color = def->color;
    ga_build_weapon(entity);
    ga_fail(world, GARENA_OK);
    return id;
}

GarenaResult GARENA_SetMesh(GarenaWorld* world, GarenaEntity id, uint32_t mesh_id)
{
    GarenaEntityData* entity = ga_entity(world, id);
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    entity->mesh_id = mesh_id;
    entity->anim_playing = false;
    entity->track_count = 0;
    if (mesh_id) entity->part_count = 0;
    else ga_rebuild_parts(entity);
    return ga_fail(world, GARENA_OK);
}

GarenaResult GARENA_SetTransform(GarenaWorld* world, GarenaEntity id, GM_Vec3 position,
                         GM_Quat rotation, GM_Vec3 scale)
{
    GarenaEntityData* entity = ga_entity(world, id);
    bool ok;
    GM_Quat normalized;
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (!ga_finite_vec(position) || !ga_finite_vec(scale) || scale.x == 0.0f || scale.y == 0.0f || scale.z == 0.0f) {
        return ga_fail(world, GARENA_ERR_ARG);
    }
    normalized = ga_normalized_quat(rotation, &ok);
    if (!ok) return ga_fail(world, GARENA_ERR_ARG);
    entity->position = position;
    entity->rotation = normalized;
    entity->scale = scale;
    return ga_fail(world, GARENA_OK);
}

GarenaResult GARENA_Attach(GarenaWorld* world, GarenaEntity child, GarenaEntity parent)
{
    GarenaEntityData* node = ga_entity(world, child);
    GarenaEntityData* par = ga_entity(world, parent);
    GarenaEntity current;
    uint32_t depth = 0;
    if (!node || !par) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (child == parent) return ga_fail(world, GARENA_ERR_ARG);
    current = parent;
    while (current != GARENA_INVALID_ENTITY && depth++ <= GARENA_MAX_ENTITIES) {
        const GarenaEntityData* ancestor = ga_entity_const(world, current);
        if (!ancestor) return ga_fail(world, GARENA_ERR_NOT_FOUND);
        if (current == child) return ga_fail(world, GARENA_ERR_ARG);
        current = ancestor->parent;
    }
    node->parent = parent;
    return ga_fail(world, GARENA_OK);
}

GarenaResult GARENA_AttachWeapon(GarenaWorld* world, GarenaEntity humanoid, GarenaEntity weapon)
{
    GarenaEntityData* human = ga_entity(world, humanoid);
    GarenaEntityData* gun = ga_entity(world, weapon);
    GarenaResult result;
    float h;
    if (!human || !gun) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (human->kind != GARENA_KIND_HUMANOID || gun->kind != GARENA_KIND_WEAPON) return ga_fail(world, GARENA_ERR_ARG);
    result = GARENA_Attach(world, weapon, humanoid);
    if (result != GARENA_OK) return result;
    h = human->height > 0.0f ? human->height : 1.8f;
    return GARENA_SetTransform(world, weapon, (GM_Vec3){0.42f * h, 0.95f * h, -0.10f * h},
                           GM_QuatIdentity(), gun->scale);
}

GarenaResult GARENA_Destroy(GarenaWorld* world, GarenaEntity id)
{
    GarenaEntityData* entity = ga_entity(world, id);
    uint32_t i;
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) {
        if (world->entities[i].used && world->entities[i].parent == id) (void)GARENA_Destroy(world, ga_make_id(world->entities[i].generation, i));
    }
    entity->used = false;
    entity->anim_playing = false;
    entity->parent = GARENA_INVALID_ENTITY;
    entity->generation = ga_next_generation(entity->generation);
    world->destroyed++;
    return ga_fail(world, GARENA_OK);
}

static bool ga_world_matrix(const GarenaWorld* world, GarenaEntity id, GM_Mat4* out, uint32_t depth)
{
    const GarenaEntityData* entity = ga_entity_const(world, id);
    GM_Mat4 t, r, s, local;
    if (!entity || depth > GARENA_MAX_ENTITIES || !out) return false;
    t = GM_Mat4Translate(entity->position);
    r = GM_Mat4RotQuat(&entity->rotation);
    s = GM_Mat4Scale(entity->scale);
    local = GM_Mat4Mul(&t, &r);
    local = GM_Mat4Mul(&local, &s);
    if (entity->parent != GARENA_INVALID_ENTITY) {
        GM_Mat4 parent;
        if (!ga_world_matrix(world, entity->parent, &parent, depth + 1)) return false;
        *out = GM_Mat4Mul(&parent, &local);
    } else *out = local;
    return true;
}

GarenaResult GARENA_GetWorldMatrix(const GarenaWorld* world, GarenaEntity id, GM_Mat4* out)
{
    if (!world || !out) return GARENA_ERR_ARG;
    if (!ga_entity_const(world, id)) return GARENA_ERR_NOT_FOUND;
    return ga_world_matrix(world, id, out, 0) ? GARENA_OK : GARENA_ERR_STATE;
}

GarenaResult GARENA_GetPartMatrix(const GarenaWorld* world, GarenaEntity id, uint32_t part, GM_Mat4* out)
{
    const GarenaEntityData* entity = ga_entity_const(world, id);
    GM_Mat4 world_matrix, t, r, s, local;
    const GarenaPart* p;
    if (!world || !out) return GARENA_ERR_ARG;
    if (!entity) return GARENA_ERR_NOT_FOUND;
    if (part >= entity->part_count) return GARENA_ERR_NOT_FOUND;
    p = &entity->parts[part];
    if (!ga_world_matrix(world, id, &world_matrix, 0)) return GARENA_ERR_STATE;
    t = GM_Mat4Translate(p->position);
    r = GM_Mat4RotQuat(&p->rotation);
    s = GM_Mat4Scale(p->scale);
    local = GM_Mat4Mul(&t, &r);
    local = GM_Mat4Mul(&local, &s);
    *out = GM_Mat4Mul(&world_matrix, &local);
    return GARENA_OK;
}

static GarenaResult ga_validate_clip(const GarenaEntityData* entity, const GarenaAnimClip* clip, float* duration)
{
    uint32_t i, j;
    float last = 0.0f;
    if (!entity || !clip || !clip->tracks || clip->track_count == 0 || clip->track_count > GARENA_MAX_TRACKS ||
        !ga_finite(clip->duration) || clip->duration < 0.0f) return GARENA_ERR_ARG;
    for (i = 0; i < clip->track_count; i++) {
        const GarenaTrack* track = &clip->tracks[i];
        if (track->part < -1 || (track->part >= 0 && (uint32_t)track->part >= entity->part_count) ||
            track->property < GARENA_ANIM_POSITION || track->property > GARENA_ANIM_SCALE || track->key_count == 0 || track->key_count > GARENA_MAX_KEYS) return GARENA_ERR_ARG;
        for (j = 0; j < track->key_count; j++) {
            const GarenaAnimKey* key = &track->keys[j];
            if (!ga_finite(key->time) || key->time < 0.0f || (j > 0 && key->time <= track->keys[j - 1].time)) return GARENA_ERR_ARG;
            if (track->property == GARENA_ANIM_ROTATION) {
                bool ok;
                (void)ga_normalized_quat(key->rotation, &ok);
                if (!ok) return GARENA_ERR_ARG;
            } else if (!ga_finite_vec(key->vector) ||
                       (track->property == GARENA_ANIM_SCALE && (key->vector.x == 0.0f || key->vector.y == 0.0f || key->vector.z == 0.0f))) return GARENA_ERR_ARG;
        }
        last = track->keys[track->key_count - 1].time;
        if (last > (clip->duration > 0.0f ? clip->duration : last)) return GARENA_ERR_ARG;
        if (clip->duration <= 0.0f) *duration = last > *duration ? last : *duration;
        else *duration = clip->duration;
    }
    return *duration > 0.0f ? GARENA_OK : GARENA_ERR_ARG;
}

GarenaResult GARENA_PlayClip(GarenaWorld* world, GarenaEntity id, const GarenaAnimClip* clip)
{
    GarenaEntityData* entity = ga_entity(world, id);
    float duration = 0.0f;
    GarenaResult validation;
    uint32_t i;
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (!clip) return ga_fail(world, GARENA_ERR_ARG);
    validation = ga_validate_clip(entity, clip, &duration);
    if (validation != GARENA_OK) return ga_fail(world, validation);
    entity->track_count = clip->track_count;
    memcpy(entity->tracks, clip->tracks, clip->track_count * sizeof(GarenaTrack));
    for (i = 0; i < entity->track_count; i++) {
        uint32_t j;
        if (entity->tracks[i].property == GARENA_ANIM_ROTATION) {
            for (j = 0; j < entity->tracks[i].key_count; j++) {
                bool ok;
                entity->tracks[i].keys[j].rotation = ga_normalized_quat(entity->tracks[i].keys[j].rotation, &ok);
            }
        }
    }
    entity->anim_duration = duration;
    entity->anim_time = 0.0f;
    entity->anim_loop = clip->loop;
    entity->anim_playing = true;
    (void)GARENA_SeekAnimation(world, id, 0.0f);
    return ga_fail(world, GARENA_OK);
}

static void ga_track_vec(GarenaTrack* track, int part, GarenaAnimProperty property,
                         const float* times, const GM_Vec3* vectors, uint32_t count)
{
    uint32_t i;
    memset(track, 0, sizeof *track);
    track->part = part;
    track->property = property;
    track->key_count = count;
    for (i = 0; i < count; i++) {
        track->keys[i].time = times[i];
        track->keys[i].vector = vectors[i];
        track->keys[i].rotation = GM_QuatIdentity();
    }
}

static void ga_track_rot(GarenaTrack* track, int part, const float* times,
                         const GM_Quat* rotations, uint32_t count)
{
    uint32_t i;
    memset(track, 0, sizeof *track);
    track->part = part;
    track->property = GARENA_ANIM_ROTATION;
    track->key_count = count;
    for (i = 0; i < count; i++) {
        track->keys[i].time = times[i];
        track->keys[i].rotation = rotations[i];
        track->keys[i].vector = (GM_Vec3){0.0f, 0.0f, 0.0f};
    }
}

static void ga_rot_keys(GarenaTrack* track, int part, const GM_Quat* base,
                        const float* times, const float* angles, uint32_t count)
{
    uint32_t i;
    GM_Quat rotations[GARENA_MAX_KEYS];
    for (i = 0; i < count; i++) {
        GM_Quat delta = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, angles[i]);
        rotations[i] = GM_QuatMul(base, &delta);
    }
    ga_track_rot(track, part, times, rotations, count);
}

GarenaResult GARENA_PlayHumanoidAnim(GarenaWorld* world, GarenaEntity id, GarenaHumanoidAnim anim)
{
    GarenaEntityData* entity = ga_entity(world, id);
    GarenaTrack tracks[GARENA_MAX_TRACKS];
    GarenaAnimClip clip;
    int hips, left_leg, right_leg, left_arm, right_arm, right_forearm;
    uint32_t count = 0;
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (entity->kind != GARENA_KIND_HUMANOID || entity->part_count == 0 || anim < GARENA_HUMAN_IDLE || anim > GARENA_HUMAN_ATTACK) return ga_fail(world, GARENA_ERR_ARG);
    hips = ga_role(entity, GARENA_ROLE_HIPS);
    left_leg = ga_role(entity, GARENA_ROLE_LEFT_LEG);
    right_leg = ga_role(entity, GARENA_ROLE_RIGHT_LEG);
    left_arm = ga_role(entity, GARENA_ROLE_LEFT_ARM);
    right_arm = ga_role(entity, GARENA_ROLE_RIGHT_ARM);
    right_forearm = ga_role(entity, GARENA_ROLE_RIGHT_FOREARM);
    if (hips < 0 || left_leg < 0 || right_leg < 0 || left_arm < 0 || right_arm < 0 || right_forearm < 0) return ga_fail(world, GARENA_ERR_STATE);
    memset(tracks, 0, sizeof tracks);
    if (anim == GARENA_HUMAN_IDLE) {
        const float times[3] = {0.0f, 0.5f, 1.0f};
        GM_Vec3 base = entity->parts[hips].position;
        GM_Vec3 vectors[3] = {base, {base.x, base.y + 0.025f * entity->height, base.z}, base};
        ga_track_vec(&tracks[count++], hips, GARENA_ANIM_POSITION, times, vectors, 3);
        clip.duration = 1.0f;
        clip.loop = true;
    } else if (anim == GARENA_HUMAN_WALK) {
        const float times[4] = {0.0f, 0.333333f, 0.666667f, 1.0f};
        const float left_angles[4] = {0.45f, 0.0f, -0.45f, 0.45f};
        const float right_angles[4] = {-0.45f, 0.0f, 0.45f, -0.45f};
        const float arm_angles[4] = {-0.35f, 0.0f, 0.35f, -0.35f};
        ga_rot_keys(&tracks[count++], left_leg, &entity->parts[left_leg].rotation, times, left_angles, 4);
        ga_rot_keys(&tracks[count++], right_leg, &entity->parts[right_leg].rotation, times, right_angles, 4);
        ga_rot_keys(&tracks[count++], left_arm, &entity->parts[left_arm].rotation, times, arm_angles, 4);
        ga_rot_keys(&tracks[count++], right_arm, &entity->parts[right_arm].rotation, times, right_angles, 4);
        {
            const float bob_times[3] = {0.0f, 0.5f, 1.0f};
            GM_Vec3 base = entity->parts[hips].position;
            GM_Vec3 vectors[3] = {base, {base.x, base.y + 0.035f * entity->height, base.z}, base};
            ga_track_vec(&tracks[count++], hips, GARENA_ANIM_POSITION, bob_times, vectors, 3);
        }
        clip.duration = 1.0f;
        clip.loop = true;
    } else {
        const float times[4] = {0.0f, 0.15f, 0.35f, 0.60f};
        const float angles[4] = {0.0f, -1.0f, 0.8f, 0.0f};
        ga_rot_keys(&tracks[count++], right_arm, &entity->parts[right_arm].rotation, times, angles, 4);
        ga_rot_keys(&tracks[count++], right_forearm, &entity->parts[right_forearm].rotation, times, angles, 4);
        clip.duration = 0.60f;
        clip.loop = false;
    }
    clip.tracks = tracks;
    clip.track_count = count;
    return GARENA_PlayClip(world, id, &clip);
}

GarenaResult GARENA_StopAnimation(GarenaWorld* world, GarenaEntity id)
{
    GarenaEntityData* entity = ga_entity(world, id);
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    entity->anim_playing = false;
    return ga_fail(world, GARENA_OK);
}

static void ga_eval_track(const GarenaTrack* track, float time, GarenaAnimKey* out)
{
    uint32_t i;
    float u;
    const GarenaAnimKey* a;
    const GarenaAnimKey* b;
    if (time <= track->keys[0].time) {
        *out = track->keys[0];
        return;
    }
    if (time >= track->keys[track->key_count - 1].time) {
        *out = track->keys[track->key_count - 1];
        return;
    }
    for (i = 0; i + 1 < track->key_count; i++) {
        a = &track->keys[i];
        b = &track->keys[i + 1];
        if (time <= b->time) {
            u = (time - a->time) / (b->time - a->time);
            out->time = time;
            if (track->property == GARENA_ANIM_ROTATION) {
                GM_Quat q;
                if (!GM_QuatSlerp(&a->rotation, &b->rotation, u, &q)) q = ga_nlerp(a->rotation, b->rotation, u);
                out->rotation = ga_normalized_quat(q, NULL);
                out->vector = (GM_Vec3){0.0f, 0.0f, 0.0f};
            } else {
                out->vector = GM_Vec3Lerp(a->vector, b->vector, u);
                out->rotation = GM_QuatIdentity();
            }
            return;
        }
    }
    *out = track->keys[track->key_count - 1];
}

static void ga_apply_track(GarenaEntityData* entity, const GarenaTrack* track, float time)
{
    GarenaAnimKey value;
    GarenaEntityData* root = entity;
    GarenaPart* part = NULL;
    ga_eval_track(track, time, &value);
    if (track->part >= 0) part = &entity->parts[track->part];
    if (track->property == GARENA_ANIM_ROTATION) {
        if (part) part->rotation = value.rotation;
        else root->rotation = value.rotation;
    } else if (track->property == GARENA_ANIM_POSITION) {
        if (part) part->position = value.vector;
        else root->position = value.vector;
    } else if (part) part->scale = value.vector;
    else root->scale = value.vector;
}

GarenaResult GARENA_SeekAnimation(GarenaWorld* world, GarenaEntity id, float time)
{
    GarenaEntityData* entity = ga_entity(world, id);
    uint32_t i;
    if (!entity) return ga_fail(world, GARENA_ERR_NOT_FOUND);
    if (!ga_finite(time) || time < 0.0f || entity->track_count == 0 || entity->anim_duration <= 0.0f) return ga_fail(world, GARENA_ERR_ARG);
    if (entity->anim_loop) time = fmodf(time, entity->anim_duration);
    else if (time > entity->anim_duration) time = entity->anim_duration;
    entity->anim_time = time;
    for (i = 0; i < entity->track_count; i++) ga_apply_track(entity, &entity->tracks[i], time);
    if (!entity->anim_loop && time >= entity->anim_duration) entity->anim_playing = false;
    return ga_fail(world, GARENA_OK);
}

void GARENA_Tick(GarenaWorld* world, float dt)
{
    uint32_t i, j;
    if (!world || !ga_finite(dt) || dt < 0.0f) return;
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) {
        GarenaEntityData* entity = &world->entities[i];
        double next;
        float time;
        if (!entity->used || !entity->anim_playing || entity->track_count == 0 || entity->anim_duration <= 0.0f) continue;
        next = (double)entity->anim_time + (double)dt;
        if (entity->anim_loop) time = (float)fmod(next, (double)entity->anim_duration);
        else if (next >= (double)entity->anim_duration) {
            time = entity->anim_duration;
            entity->anim_playing = false;
        } else time = (float)next;
        entity->anim_time = time;
        for (j = 0; j < entity->track_count; j++) ga_apply_track(entity, &entity->tracks[j], time);
    }
}
