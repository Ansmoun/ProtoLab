#ifndef GARENA_H
#define GARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gmath.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GARENA_VERSION "garena v0.1.0"
#define GA_MAX_ENTITIES 32
#define GA_MAX_PARTS 16
#define GA_MAX_TRACKS 12
#define GA_MAX_KEYS 8
#define GA_MAX_NAME 31
#define GA_MAP_MAX_BOXES 256
#define GA_MAP_MAX_RAMPS 32
#define GA_MAP_EXTENT 36.0f

typedef uint32_t GAEntity;
#define GA_INVALID_ENTITY 0u

typedef enum GAResult {
    GA_OK = 0,
    GA_ERR_ARG = -1,
    GA_ERR_FULL = -2,
    GA_ERR_NOT_FOUND = -3,
    GA_ERR_STATE = -4
} GAResult;

typedef enum GAShape {
    GA_SHAPE_SPHERE = 0,
    GA_SHAPE_BOX,
    GA_SHAPE_CAPSULE
} GAShape;

typedef enum GAEntityKind {
    GA_KIND_SHAPE = 0,
    GA_KIND_HUMANOID,
    GA_KIND_WEAPON
} GAEntityKind;

typedef enum GAPartRole {
    GA_ROLE_GENERIC = 0,
    GA_ROLE_HIPS,
    GA_ROLE_SPINE,
    GA_ROLE_HEAD,
    GA_ROLE_LEFT_ARM,
    GA_ROLE_RIGHT_ARM,
    GA_ROLE_LEFT_FOREARM,
    GA_ROLE_RIGHT_FOREARM,
    GA_ROLE_LEFT_LEG,
    GA_ROLE_RIGHT_LEG,
    GA_ROLE_LEFT_FOOT,
    GA_ROLE_RIGHT_FOOT
} GAPartRole;

typedef enum GAWeaponKind {
    GA_WEAPON_PISTOL = 0,
    GA_WEAPON_RIFLE,
    GA_WEAPON_KNIFE
} GAWeaponKind;

typedef enum GAAnimProperty {
    GA_ANIM_POSITION = 0,
    GA_ANIM_ROTATION,
    GA_ANIM_SCALE
} GAAnimProperty;

typedef enum GAHumanoidAnim {
    GA_HUMAN_IDLE = 0,
    GA_HUMAN_WALK,
    GA_HUMAN_ATTACK
} GAHumanoidAnim;

typedef struct GAPart {
    GAShape shape;
    GAPartRole role;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t color;
    bool enabled;
} GAPart;

typedef struct GAAnimKey {
    float time;
    GM_Vec3 vector;
    GM_Quat rotation;
} GAAnimKey;

typedef struct GATrack {
    int part;
    GAAnimProperty property;
    uint32_t key_count;
    GAAnimKey keys[GA_MAX_KEYS];
} GATrack;

typedef struct GAAnimClip {
    const GATrack* tracks;
    uint32_t track_count;
    float duration;
    bool loop;
} GAAnimClip;

typedef struct GAEntityData {
    bool used;
    uint32_t generation;
    GAEntityKind kind;
    char name[GA_MAX_NAME + 1];
    GAEntity parent;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t mesh_id;
    GAShape shape;
    GAWeaponKind weapon_kind;
    GM_Vec3 shape_scale;
    float height;
    uint32_t color;
    GAPart parts[GA_MAX_PARTS];
    uint32_t part_count;
    int weapon_part;
    bool anim_playing;
    bool anim_loop;
    float anim_time;
    float anim_duration;
    uint32_t track_count;
    GATrack tracks[GA_MAX_TRACKS];
} GAEntityData;

typedef struct GAWorld {
    GAEntityData entities[GA_MAX_ENTITIES];
    GAResult last_error;
    uint32_t spawned;
    uint32_t destroyed;
} GAWorld;

typedef struct GAShapeDef {
    const char* name;
    GAShape shape;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t color;
} GAShapeDef;

typedef struct GAHumanoidDef {
    const char* name;
    GM_Vec3 position;
    float height;
    uint32_t color;
    uint32_t mesh_id;
} GAHumanoidDef;

typedef struct GAWeaponDef {
    const char* name;
    GAWeaponKind kind;
    GM_Vec3 position;
    float scale;
    uint32_t color;
} GAWeaponDef;

typedef struct GABox {
    GM_Vec3 center;
    GM_Vec3 half;
    uint32_t color;
} GABox;

typedef enum GARampAxis {
    GA_RAMP_Z = 0,
    GA_RAMP_X = 1
} GARampAxis;

typedef struct GARamp {
    float x, z;
    float width, length;
    float y0, y1;
    GARampAxis axis;
    uint32_t color;
} GARamp;

typedef struct GAMap {
    GABox boxes[GA_MAP_MAX_BOXES];
    GARamp ramps[GA_MAP_MAX_RAMPS];
    uint32_t box_count;
    uint32_t ramp_count;
    GM_Vec3 spawns[4];
} GAMap;

GAResult GA_Init(GAWorld* world);
void GA_Shutdown(GAWorld* world);
GAResult GA_GetError(const GAWorld* world);
uint32_t GA_EntityCount(const GAWorld* world);
const GAEntityData* GA_Get(const GAWorld* world, GAEntity id);
GAEntity GA_SpawnShape(GAWorld* world, const GAShapeDef* def);
GAEntity GA_SpawnHumanoid(GAWorld* world, const GAHumanoidDef* def);
GAEntity GA_SpawnWeapon(GAWorld* world, const GAWeaponDef* def);
GAResult GA_SetMesh(GAWorld* world, GAEntity id, uint32_t mesh_id);
GAResult GA_SetTransform(GAWorld* world, GAEntity id, GM_Vec3 position,
                         GM_Quat rotation, GM_Vec3 scale);
GAResult GA_Attach(GAWorld* world, GAEntity child, GAEntity parent);
GAResult GA_AttachWeapon(GAWorld* world, GAEntity humanoid, GAEntity weapon);
GAResult GA_Destroy(GAWorld* world, GAEntity id);
GAResult GA_GetWorldMatrix(const GAWorld* world, GAEntity id, GM_Mat4* out);
GAResult GA_GetPartMatrix(const GAWorld* world, GAEntity id, uint32_t part,
                          GM_Mat4* out);
GAResult GA_PlayClip(GAWorld* world, GAEntity id, const GAAnimClip* clip);
GAResult GA_PlayHumanoidAnim(GAWorld* world, GAEntity id, GAHumanoidAnim anim);
GAResult GA_StopAnimation(GAWorld* world, GAEntity id);
GAResult GA_SeekAnimation(GAWorld* world, GAEntity id, float time);
void GA_Tick(GAWorld* world, float dt);

void GA_MapInit(GAMap* map);
void GA_MapArena(GAMap* map);
GAResult GA_MapAddBox(GAMap* map, const GABox* box);
GAResult GA_MapAddRamp(GAMap* map, const GARamp* ramp);
float GA_MapHeight(const GAMap* map, float x, float z);

#ifdef __cplusplus
}
#endif

#endif
