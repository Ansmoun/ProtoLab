#include "garena.h"
#include "gtest.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static GarenaWorld world;
static GarenaMap map;

static GarenaShapeDef shape_def(void)
{
    GarenaShapeDef def;
    memset(&def, 0, sizeof def);
    def.shape = GARENA_SHAPE_BOX;
    def.scale = (GM_Vec3){1.0f, 2.0f, 3.0f};
    def.position = (GM_Vec3){4.0f, 5.0f, 6.0f};
    def.color = 0x4080c0ffu;
    return def;
}

static GarenaHumanoidDef humanoid_def(void)
{
    GarenaHumanoidDef def;
    memset(&def, 0, sizeof def);
    def.height = 2.0f;
    def.color = 0x808080ffu;
    return def;
}

static GarenaWeaponDef weapon_def(GarenaWeaponKind kind)
{
    GarenaWeaponDef def;
    memset(&def, 0, sizeof def);
    def.kind = kind;
    def.scale = 1.0f;
    def.color = 0xa06a32ffu;
    return def;
}

static GarenaEntity spawn_shape(GTTester* t, const GarenaShapeDef* def)
{
    GarenaEntity id = GARENA_SpawnShape(&world, def);
    GT_Check(t, id != GARENA_INVALID_ENTITY, "spawn shape");
    return id;
}

static GarenaEntity spawn_human(GTTester* t, const GarenaHumanoidDef* def)
{
    GarenaEntity id = GARENA_SpawnHumanoid(&world, def);
    GT_Check(t, id != GARENA_INVALID_ENTITY, "spawn humanoid");
    return id;
}

static GarenaEntity spawn_weapon(GTTester* t, const GarenaWeaponDef* def)
{
    GarenaEntity id = GARENA_SpawnWeapon(&world, def);
    GT_Check(t, id != GARENA_INVALID_ENTITY, "spawn weapon");
    return id;
}

static void test_shapes_and_lifecycle(GTTester* t)
{
    GarenaShapeDef def = shape_def();
    GarenaEntity first, second;
    const GarenaEntityData* entity;
    GM_Mat4 matrix;
    GM_Vec3 point;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "world init");
    first = spawn_shape(t, &def);
    entity = GARENA_Get(&world, first);
    GT_Check(t, entity && entity->part_count == 1 && entity->parts[0].shape == GARENA_SHAPE_BOX, "shape part");
    GT_CheckEqF64(t, entity->parts[0].scale.y, 2.0, 0.0001, "shape dimensions");
    GT_CheckEqU64(t, GARENA_GetPartMatrix(&world, first, 0, &matrix), GARENA_OK, "part matrix");
    point = GM_Mat4TransformPoint(&matrix, (GM_Vec3){0.0f, 0.0f, 0.0f});
    GT_CheckEqF64(t, point.x, 4.0, 0.001, "shape world x");
    GT_CheckEqF64(t, point.y, 5.0, 0.001, "shape world y");
    def.name = "duplicate";
    first = spawn_shape(t, &def);
    def.name = NULL;
    second = spawn_shape(t, &def);
    GT_Check(t, first != second, "distinct entity ids");
    def.name = "duplicate";
    GT_Check(t, GARENA_SpawnShape(&world, &def) == GARENA_INVALID_ENTITY, "duplicate name rejected");
    GT_CheckEqU64(t, GARENA_Destroy(&world, first), GARENA_OK, "destroy shape");
    GT_Check(t, GARENA_Get(&world, first) == NULL, "old id invalid");
    first = spawn_shape(t, &def);
    GT_Check(t, first != second, "generation changes on reuse");
    GT_CheckEqU64(t, GARENA_EntityCount(&world), 3, "entity count");
    GT_CheckEqU64(t, GARENA_SetTransform(&world, first, (GM_Vec3){1.0f, 2.0f, 3.0f},
                                    GM_QuatIdentity(), (GM_Vec3){1.0f, 1.0f, 1.0f}), GARENA_OK, "set transform");
    GT_CheckEqU64(t, GARENA_GetWorldMatrix(&world, first, &matrix), GARENA_OK, "world matrix");
    GT_CheckEqU64(t, GARENA_Destroy(&world, GARENA_INVALID_ENTITY), GARENA_ERR_NOT_FOUND, "invalid destroy");
}

static void test_humanoid_and_mesh(GTTester* t)
{
    GarenaHumanoidDef def = humanoid_def();
    GarenaEntity id;
    const GarenaEntityData* entity;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "humanoid init");
    id = spawn_human(t, &def);
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && entity->part_count == 11, "mannequin part count");
    GT_Check(t, entity->parts[2].shape == GARENA_SHAPE_SPHERE && entity->parts[3].shape == GARENA_SHAPE_CAPSULE,
             "mannequin spheres and capsules");
    GT_CheckEqU64(t, GARENA_SetMesh(&world, id, 77), GARENA_OK, "link external mesh");
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && entity->mesh_id == 77 && entity->part_count == 0, "external mesh replaces parts");
    GT_CheckEqU64(t, GARENA_PlayHumanoidAnim(&world, id, GARENA_HUMAN_WALK), GARENA_ERR_ARG, "built-in anim requires procedural parts");
    GT_CheckEqU64(t, GARENA_SetMesh(&world, id, 0), GARENA_OK, "remove external mesh");
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && entity->mesh_id == 0 && entity->part_count == 11, "mannequin rebuilt");
    GT_CheckEqU64(t, GARENA_PlayHumanoidAnim(&world, id, GARENA_HUMAN_WALK), GARENA_OK, "play humanoid walk");
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && entity->track_count == 5 && entity->anim_playing, "walk tracks");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, id, 0.5f), GARENA_OK, "seek walk");
    GT_CheckEqF64(t, entity->anim_time, 0.5, 0.0001, "walk seek time");
    GARENA_Tick(&world, 0.5f);
    GT_CheckEqF64(t, entity->anim_time, 0.0, 0.0001, "walk loops");
    GT_CheckEqU64(t, GARENA_PlayHumanoidAnim(&world, id, GARENA_HUMAN_ATTACK), GARENA_OK, "play attack");
    GARENA_Tick(&world, 1.0f);
    GT_Check(t, !entity->anim_playing, "attack finishes");
}

static void test_generic_animation(GTTester* t)
{
    GarenaShapeDef def = shape_def();
    GarenaEntity id;
    GarenaTrack track;
    GarenaAnimKey keys[2];
    GarenaAnimClip clip;
    const GarenaEntityData* entity;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "generic anim init");
    id = spawn_shape(t, &def);
    memset(&track, 0, sizeof track);
    memset(keys, 0, sizeof keys);
    track.part = -1;
    track.property = GARENA_ANIM_POSITION;
    track.key_count = 2;
    keys[0].time = 0.0f;
    keys[0].vector = (GM_Vec3){0.0f, 0.0f, 0.0f};
    keys[1].time = 1.0f;
    keys[1].vector = (GM_Vec3){2.0f, 0.0f, 0.0f};
    track.keys[0] = keys[0];
    track.keys[1] = keys[1];
    memset(&clip, 0, sizeof clip);
    clip.tracks = &track;
    clip.track_count = 1;
    clip.duration = 1.0f;
    GT_CheckEqU64(t, GARENA_PlayClip(&world, id, &clip), GARENA_OK, "play generic clip");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, id, 0.5f), GARENA_OK, "seek generic clip");
    entity = GARENA_Get(&world, id);
    GT_CheckEqF64(t, entity->position.x, 1.0, 0.0001, "generic position interpolation");
    GARENA_Tick(&world, 0.5f);
    GT_CheckEqF64(t, entity->position.x, 2.0, 0.0001, "generic final position");
    GT_Check(t, !entity->anim_playing, "generic clip finishes");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, id, 0.25f), GARENA_OK, "seek stopped clip");
    GT_CheckEqF64(t, entity->position.x, 0.5, 0.0001, "seek evaluates without playing");
    memset(&track, 0, sizeof track);
    memset(keys, 0, sizeof keys);
    track.part = -1;
    track.property = GARENA_ANIM_ROTATION;
    track.key_count = 2;
    keys[0].time = 0.0f;
    keys[0].rotation = GM_QuatIdentity();
    keys[1].time = 1.0f;
    keys[1].rotation = GM_QuatFromAxisAngle((GM_Vec3){1.0f, 0.0f, 0.0f}, 3.14159265f);
    track.keys[0] = keys[0];
    track.keys[1] = keys[1];
    clip.loop = true;
    GT_CheckEqU64(t, GARENA_PlayClip(&world, id, &clip), GARENA_OK, "play rotation clip");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, id, 0.5f), GARENA_OK, "seek rotation clip");
    entity = GARENA_Get(&world, id);
    GT_CheckEqF64(t, fabsf(entity->rotation.x), sqrtf(0.5f), 0.001, "quaternion slerp");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, id, -1.0f), GARENA_ERR_ARG, "negative seek rejected");
    GARENA_Tick(&world, FLT_MAX);
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && isfinite((double)entity->anim_time) && entity->anim_time >= 0.0f &&
             entity->anim_time < entity->anim_duration, "loop tick overflow stays finite");
    clip.loop = false;
    GT_CheckEqU64(t, GARENA_PlayClip(&world, id, &clip), GARENA_OK, "replay finite rotation clip");
    GARENA_Tick(&world, FLT_MAX);
    entity = GARENA_Get(&world, id);
    GT_Check(t, entity && !entity->anim_playing && entity->anim_time == entity->anim_duration,
             "finite tick overflow clamps at end");
}

static void test_weapons_and_attach(GTTester* t)
{
    GarenaHumanoidDef human = humanoid_def();
    GarenaWeaponDef rifle = weapon_def(GARENA_WEAPON_RIFLE);
    GarenaWeaponDef knife = weapon_def(GARENA_WEAPON_KNIFE);
    GarenaEntity person, gun, blade;
    const GarenaEntityData* entity;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "weapon init");
    person = spawn_human(t, &human);
    gun = spawn_weapon(t, &rifle);
    entity = GARENA_Get(&world, gun);
    GT_Check(t, entity && entity->part_count == 7, "rifle has multiple parts");
    GT_Check(t, entity->parts[1].shape == GARENA_SHAPE_CAPSULE && entity->parts[2].shape == GARENA_SHAPE_BOX,
             "rifle barrel and grip shapes");
    blade = spawn_weapon(t, &knife);
    entity = GARENA_Get(&world, blade);
    GT_Check(t, entity && entity->part_count == 3, "knife blade and handle");
    GT_CheckEqU64(t, GARENA_AttachWeapon(&world, person, gun), GARENA_OK, "attach weapon");
    entity = GARENA_Get(&world, gun);
    GT_Check(t, entity && entity->parent == person, "weapon parent");
    GT_CheckEqU64(t, GARENA_Attach(&world, person, gun), GARENA_ERR_ARG, "attach cycle rejected");
}

static void test_map(GTTester* t)
{
    GarenaBox invalid;
    GarenaRamp ramp;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "map world init");
    GARENA_MapArena(&map);
    GT_Check(t, map.box_count > 30 && map.ramp_count >= 4, "arena contains real geometry");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 0.0f, 0.0f), 2.0, 0.0001, "central platform height");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 0.0f, -8.0f), 1.0, 0.0001, "ramp midpoint height");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 8.25f, 0.0f), 2.0, 0.0001, "first stair height");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 8.75f, 0.0f), 1.75, 0.0001, "second stair height");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 11.75f, 0.0f), 0.25, 0.0001, "last stair height");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, -24.0f, -22.0f), 3.0, 0.0001, "stacked cover height");
    memset(&invalid, 0, sizeof invalid);
    GT_CheckEqU64(t, GARENA_MapAddBox(&map, &invalid), GARENA_ERR_ARG, "invalid map box");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 1000.0f, 1000.0f), 0.0, 0.0001, "outside map ground");
    memset(&ramp, 0, sizeof ramp);
    ramp.width = 2.0f;
    ramp.length = 4.0f;
    ramp.y0 = 2.0f;
    ramp.y1 = 0.0f;
    ramp.axis = (GarenaRampAxis)-1;
    GT_CheckEqU64(t, GARENA_MapAddRamp(&map, &ramp), GARENA_ERR_ARG, "negative ramp axis rejected");
    GARENA_MapInit(&map);
    ramp.axis = GARENA_RAMP_Z;
    GT_CheckEqU64(t, GARENA_MapAddRamp(&map, &ramp), GARENA_OK, "descending ramp accepted");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 0.0f, -2.0f), 2.0, 0.0001, "descending ramp high end");
    GT_CheckEqF64(t, GARENA_MapHeight(&map, 0.0f, 2.0f), 0.0, 0.0001, "descending ramp low end");
}

static void test_limits(GTTester* t)
{
    GarenaShapeDef def = shape_def();
    GarenaEntity ids[GARENA_MAX_ENTITIES];
    uint32_t i;
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "limits init");
    for (i = 0; i < GARENA_MAX_ENTITIES; i++) ids[i] = spawn_shape(t, &def);
    GT_CheckEqU64(t, GARENA_EntityCount(&world), GARENA_MAX_ENTITIES, "entity pool full");
    GT_Check(t, GARENA_SpawnShape(&world, &def) == GARENA_INVALID_ENTITY, "spawn beyond pool");
    GT_CheckEqU64(t, GARENA_GetError(&world), GARENA_ERR_FULL, "full error");
    GT_CheckEqU64(t, GARENA_Destroy(&world, ids[0]), GARENA_OK, "destroy pool entity");
    ids[0] = spawn_shape(t, &def);
    GT_Check(t, ids[0] != GARENA_INVALID_ENTITY, "pool slot reused");
    GT_CheckEqU64(t, GARENA_Init(NULL), GARENA_ERR_ARG, "null world init");
}

static int fuzz_case(uint32_t caso, uint32_t a, uint32_t b, void* userdata)
{
    GarenaWorld* w = (GarenaWorld*)userdata;
    GarenaShapeDef shape = shape_def();
    GarenaHumanoidDef human = humanoid_def();
    GarenaWeaponDef weapon = weapon_def(GARENA_WEAPON_RIFLE);
    GarenaEntity ids[3];
    uint32_t i, count = 0;
    (void)caso;
    if (GARENA_Init(w) != GARENA_OK) return 1;
    shape.position = (GM_Vec3){(float)(a % 20), 0.0f, (float)(b % 20)};
    human.position = shape.position;
    weapon.position = shape.position;
    ids[count] = GARENA_SpawnShape(w, &shape);
    if (ids[count++] == GARENA_INVALID_ENTITY) return 2;
    if ((a & 1u) == 0) {
        ids[count] = GARENA_SpawnHumanoid(w, &human);
        if (ids[count++] == GARENA_INVALID_ENTITY) return 3;
    } else {
        ids[count] = GARENA_SpawnWeapon(w, &weapon);
        if (ids[count++] == GARENA_INVALID_ENTITY) return 4;
    }
    for (i = 0; i < count; i++) {
        const GarenaEntityData* entity = GARENA_Get(w, ids[i]);
        GM_Mat4 matrix;
        uint32_t j;
        if (!entity) return 5;
        if (entity->kind == GARENA_KIND_HUMANOID) {
            if (GARENA_PlayHumanoidAnim(w, ids[i], (GarenaHumanoidAnim)(b % 3u)) != GARENA_OK) return 6;
        } else {
            GarenaTrack track;
            GarenaAnimClip clip;
            memset(&track, 0, sizeof track);
            track.part = -1;
            track.property = GARENA_ANIM_POSITION;
            track.key_count = 2;
            track.keys[1].time = 1.0f;
            track.keys[1].vector = (GM_Vec3){1.0f, 0.0f, 0.0f};
            memset(&clip, 0, sizeof clip);
            clip.tracks = &track;
            clip.track_count = 1;
            clip.duration = 1.0f;
            clip.loop = true;
            if (GARENA_PlayClip(w, ids[i], &clip) != GARENA_OK) return 7;
        }
        if (GARENA_GetWorldMatrix(w, ids[i], &matrix) != GARENA_OK) return 8;
        for (j = 0; j < 16; j++) if (!isfinite((double)matrix.m[j])) return 9;
        if (entity->part_count && GARENA_GetPartMatrix(w, ids[i], 0, &matrix) != GARENA_OK) return 10;
    }
    GARENA_Tick(w, 0.016f * (float)(b % 4u));
    for (i = 0; i < count; i++) {
        const GarenaEntityData* entity = GARENA_Get(w, ids[i]);
        if (entity && entity->track_count && GARENA_SeekAnimation(w, ids[i], (float)(a % 3u)) != GARENA_OK) return 11;
    }
    GARENA_MapArena(&map);
    if (!isfinite((double)GARENA_MapHeight(&map, (float)(a % 70) - 35.0f, (float)(b % 70) - 35.0f))) return 12;
    if (GARENA_EntityCount(w) > GARENA_MAX_ENTITIES) return 13;
    return 0;
}

static void test_fuzz_golden_budget(GTTester* t)
{
    GarenaHumanoidDef human = humanoid_def();
    GarenaWeaponDef rifle = weapon_def(GARENA_WEAPON_RIFLE);
    GarenaEntity person, gun;
    float state[32];
    uint32_t i;
    double start;
    GT_Fuzz(t, "garena deterministic", 0x6A01u, 10000, fuzz_case, &world);
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "golden init");
    person = spawn_human(t, &human);
    gun = spawn_weapon(t, &rifle);
    GT_CheckEqU64(t, GARENA_AttachWeapon(&world, person, gun), GARENA_OK, "golden attach");
    GT_CheckEqU64(t, GARENA_PlayHumanoidAnim(&world, person, GARENA_HUMAN_WALK), GARENA_OK, "golden walk");
    GT_CheckEqU64(t, GARENA_SeekAnimation(&world, person, 0.25f), GARENA_OK, "golden seek");
    GARENA_MapArena(&map);
    memset(state, 0, sizeof state);
    state[0] = GARENA_Get(&world, person)->position.x;
    state[1] = GARENA_Get(&world, person)->parts[2].position.y;
    state[2] = GARENA_Get(&world, person)->parts[7].rotation.x;
    state[3] = GARENA_Get(&world, person)->parts[7].rotation.w;
    state[4] = GARENA_Get(&world, gun)->parent;
    state[5] = GARENA_Get(&world, gun)->parts[1].position.z;
    state[6] = GARENA_MapHeight(&map, 0.0f, 0.0f);
    state[7] = GARENA_MapHeight(&map, 0.0f, -8.0f);
    state[8] = GARENA_MapHeight(&map, 8.25f, 0.0f);
    GT_Golden(t, "golden/garena_state.bin", state, sizeof state);
    GT_CheckEqU64(t, GARENA_Init(&world), GARENA_OK, "budget init");
    for (i = 0; i < 8; i++) {
        GarenaEntity id = spawn_human(t, &human);
        (void)id;
        GT_CheckEqU64(t, GARENA_PlayHumanoidAnim(&world, id, GARENA_HUMAN_WALK), GARENA_OK, "budget walk");
    }
    start = GT_NowMs();
    for (i = 0; i < 1000; i++) GARENA_Tick(&world, 0.016f);
    {
        double elapsed = GT_NowMs() - start;
        printf("garena budget: 1000 ticks / 8 humanoids = %.6f ms (limit 100 ms)\n", elapsed);
        GT_Budget(t, "garena animation ticks", elapsed, 100.0);
    }
}

int main(void)
{
    GTTester* t = GT_New("garena");
    int result;
    test_shapes_and_lifecycle(t);
    test_humanoid_and_mesh(t);
    test_generic_animation(t);
    test_weapons_and_attach(t);
    test_map(t);
    test_limits(t);
    test_fuzz_golden_budget(t);
    GT_Summary(t);
    result = GT_ExitCode(t);
    GT_Free(t);
    return result;
}
