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
#define GARENA_MAX_ENTITIES 32
#define GARENA_MAX_PARTS 16
#define GARENA_MAX_TRACKS 12
#define GARENA_MAX_KEYS 8
#define GARENA_MAX_NAME 31
#define GARENA_MAP_MAX_BOXES 256
#define GARENA_MAP_MAX_RAMPS 32
#define GARENA_MAP_EXTENT 36.0f

typedef uint32_t GarenaEntity;
#define GARENA_INVALID_ENTITY 0u

typedef enum GarenaResult {
    GARENA_OK = 0,
    GARENA_ERR_ARG = -1,
    GARENA_ERR_FULL = -2,
    GARENA_ERR_NOT_FOUND = -3,
    GARENA_ERR_STATE = -4
} GarenaResult;

typedef enum GarenaShape {
    GARENA_SHAPE_SPHERE = 0,
    GARENA_SHAPE_BOX,
    GARENA_SHAPE_CAPSULE
} GarenaShape;

typedef enum GarenaEntityKind {
    GARENA_KIND_SHAPE = 0,
    GARENA_KIND_HUMANOID,
    GARENA_KIND_WEAPON
} GarenaEntityKind;

typedef enum GarenaPartRole {
    GARENA_ROLE_GENERIC = 0,
    GARENA_ROLE_HIPS,
    GARENA_ROLE_SPINE,
    GARENA_ROLE_HEAD,
    GARENA_ROLE_LEFT_ARM,
    GARENA_ROLE_RIGHT_ARM,
    GARENA_ROLE_LEFT_FOREARM,
    GARENA_ROLE_RIGHT_FOREARM,
    GARENA_ROLE_LEFT_LEG,
    GARENA_ROLE_RIGHT_LEG,
    GARENA_ROLE_LEFT_FOOT,
    GARENA_ROLE_RIGHT_FOOT
} GarenaPartRole;

typedef enum GarenaWeaponKind {
    GARENA_WEAPON_PISTOL = 0,
    GARENA_WEAPON_RIFLE,
    GARENA_WEAPON_KNIFE
} GarenaWeaponKind;

typedef enum GarenaAnimProperty {
    GARENA_ANIM_POSITION = 0,
    GARENA_ANIM_ROTATION,
    GARENA_ANIM_SCALE
} GarenaAnimProperty;

typedef enum GarenaHumanoidAnim {
    GARENA_HUMAN_IDLE = 0,
    GARENA_HUMAN_WALK,
    GARENA_HUMAN_ATTACK
} GarenaHumanoidAnim;

typedef struct GarenaPart {
    GarenaShape shape;
    GarenaPartRole role;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t color;
    bool enabled;
} GarenaPart;

typedef struct GarenaAnimKey {
    float time;
    GM_Vec3 vector;
    GM_Quat rotation;
} GarenaAnimKey;

typedef struct GarenaTrack {
    int part;
    GarenaAnimProperty property;
    uint32_t key_count;
    GarenaAnimKey keys[GARENA_MAX_KEYS];
} GarenaTrack;

typedef struct GarenaAnimClip {
    const GarenaTrack* tracks;
    uint32_t track_count;
    float duration;
    bool loop;
} GarenaAnimClip;

typedef struct GarenaEntityData {
    bool used;
    uint32_t generation;
    GarenaEntityKind kind;
    char name[GARENA_MAX_NAME + 1];
    GarenaEntity parent;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t mesh_id;
    GarenaShape shape;
    GarenaWeaponKind weapon_kind;
    GM_Vec3 shape_scale;
    float height;
    uint32_t color;
    GarenaPart parts[GARENA_MAX_PARTS];
    uint32_t part_count;
    int weapon_part;
    bool anim_playing;
    bool anim_loop;
    float anim_time;
    float anim_duration;
    uint32_t track_count;
    GarenaTrack tracks[GARENA_MAX_TRACKS];
} GarenaEntityData;

typedef struct GarenaWorld {
    GarenaEntityData entities[GARENA_MAX_ENTITIES];
    GarenaResult last_error;
    uint32_t spawned;
    uint32_t destroyed;
} GarenaWorld;

typedef struct GarenaShapeDef {
    const char* name;
    GarenaShape shape;
    GM_Vec3 position;
    GM_Vec3 scale;
    GM_Quat rotation;
    uint32_t color;
} GarenaShapeDef;

typedef struct GarenaHumanoidDef {
    const char* name;
    GM_Vec3 position;
    float height;
    uint32_t color;
    uint32_t mesh_id;
} GarenaHumanoidDef;

typedef struct GarenaWeaponDef {
    const char* name;
    GarenaWeaponKind kind;
    GM_Vec3 position;
    float scale;
    uint32_t color;
} GarenaWeaponDef;

typedef struct GarenaBox {
    GM_Vec3 center;
    GM_Vec3 half;
    uint32_t color;
} GarenaBox;

typedef enum GarenaRampAxis {
    GARENA_RAMP_Z = 0,
    GARENA_RAMP_X = 1
} GarenaRampAxis;

typedef struct GarenaRamp {
    float x, z;
    float width, length;
    float y0, y1;
    GarenaRampAxis axis;
    uint32_t color;
} GarenaRamp;

typedef struct GarenaMap {
    GarenaBox boxes[GARENA_MAP_MAX_BOXES];
    GarenaRamp ramps[GARENA_MAP_MAX_RAMPS];
    uint32_t box_count;
    uint32_t ramp_count;
    GM_Vec3 spawns[4];
} GarenaMap;

GarenaResult GARENA_Init(GarenaWorld* world);
void GARENA_Shutdown(GarenaWorld* world);
GarenaResult GARENA_GetError(const GarenaWorld* world);
uint32_t GARENA_EntityCount(const GarenaWorld* world);
const GarenaEntityData* GARENA_Get(const GarenaWorld* world, GarenaEntity id);
GarenaEntity GARENA_SpawnShape(GarenaWorld* world, const GarenaShapeDef* def);
GarenaEntity GARENA_SpawnHumanoid(GarenaWorld* world, const GarenaHumanoidDef* def);
GarenaEntity GARENA_SpawnWeapon(GarenaWorld* world, const GarenaWeaponDef* def);
GarenaResult GARENA_SetMesh(GarenaWorld* world, GarenaEntity id, uint32_t mesh_id);
GarenaResult GARENA_SetTransform(GarenaWorld* world, GarenaEntity id, GM_Vec3 position,
                         GM_Quat rotation, GM_Vec3 scale);
GarenaResult GARENA_Attach(GarenaWorld* world, GarenaEntity child, GarenaEntity parent);
GarenaResult GARENA_AttachWeapon(GarenaWorld* world, GarenaEntity humanoid, GarenaEntity weapon);
GarenaResult GARENA_Destroy(GarenaWorld* world, GarenaEntity id);
GarenaResult GARENA_GetWorldMatrix(const GarenaWorld* world, GarenaEntity id, GM_Mat4* out);
GarenaResult GARENA_GetPartMatrix(const GarenaWorld* world, GarenaEntity id, uint32_t part,
                          GM_Mat4* out);
GarenaResult GARENA_PlayClip(GarenaWorld* world, GarenaEntity id, const GarenaAnimClip* clip);
GarenaResult GARENA_PlayHumanoidAnim(GarenaWorld* world, GarenaEntity id, GarenaHumanoidAnim anim);
GarenaResult GARENA_StopAnimation(GarenaWorld* world, GarenaEntity id);
GarenaResult GARENA_SeekAnimation(GarenaWorld* world, GarenaEntity id, float time);
void GARENA_Tick(GarenaWorld* world, float dt);

void GARENA_MapInit(GarenaMap* map);
void GARENA_MapArena(GarenaMap* map);
GarenaResult GARENA_MapAddBox(GarenaMap* map, const GarenaBox* box);
GarenaResult GARENA_MapAddRamp(GarenaMap* map, const GarenaRamp* ramp);
float GARENA_MapHeight(const GarenaMap* map, float x, float z);

#ifdef __cplusplus
}
#endif

#endif
