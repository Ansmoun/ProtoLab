/* gphys3d.c — Implementación: wrapper fino sobre joltc (Jolt Physics 3D).
 *
 * Linkeo dinámico contra libjoltc.so. No crea wrapper propio sobre Jolt C++.
 */
#include "gphys3d.h"
#include "joltc.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

/* Layers */
#define LAYER_NON_MOVING 0
#define LAYER_MOVING     1
#define NUM_LAYERS       2

/* Estructura del mundo */
struct gphys3d_world_s {
    JPH_PhysicsSystem* phys;
    JPH_BodyInterface* bi;
    const JPH_NarrowPhaseQuery* nq;
    JPH_TempAllocator* allocator;
    JPH_JobSystem* jobSystem;
    JPH_ObjectLayerPairFilter* layerPairFilter;
    JPH_BroadPhaseLayerInterface* bpLayer;
    JPH_ObjectVsBroadPhaseLayerFilter* objVsBp;
    int initialized;
    int broadphase_optimized;
};

/* Estructura del body */
struct gphys3d_body_s {
    JPH_BodyID id;
    gphys3d_world_t* world;
};

static gphys3d_body_t* body_wrap(gphys3d_world_t* w, JPH_BodyID id) {
    gphys3d_body_t* body = (gphys3d_body_t*)malloc(sizeof(gphys3d_body_t));
    if (!body) return NULL;
    body->id = id;
    body->world = w;
    JPH_BodyInterface_SetUserData(w->bi, id, (uint64_t)(uintptr_t)body);
    return body;
}

static int body_moveable(const gphys3d_body_t* b) {
    if (!b || !b->world || !b->world->initialized) return 0;
    JPH_MotionType type = JPH_BodyInterface_GetMotionType(b->world->bi, b->id);
    if (type == JPH_MotionType_Static) return 0;
    JPH_BodyInterface_ActivateBody(b->world->bi, b->id);
    return 1;
}

/* Init global (una sola vez) */
static int g_initialized = 0;
static void ensure_init(void) {
    if (!g_initialized) {
        JPH_RegisterDefaultAllocator();
        JPH_CreateFactory();
        JPH_RegisterTypes();
        g_initialized = 1;
    }
}

gphys3d_world_t* gphys3d_world_create(void) {
    ensure_init();

    gphys3d_world_t* w = (gphys3d_world_t*)calloc(1, sizeof(gphys3d_world_t));
    if (!w) return NULL;

    w->allocator = JPH_TempAllocator_CreateDefault();
    w->jobSystem = JPH_JobSystemThreadPool_Create(NULL);

    /* Capas y filtros */
    w->layerPairFilter = JPH_ObjectLayerPairFilterTable_Create(NUM_LAYERS);
    JPH_ObjectLayerPairFilterTable_EnableCollision(w->layerPairFilter, LAYER_NON_MOVING, LAYER_MOVING);
    JPH_ObjectLayerPairFilterTable_EnableCollision(w->layerPairFilter, LAYER_MOVING, LAYER_NON_MOVING);

    w->bpLayer = JPH_BroadPhaseLayerInterfaceTable_Create(NUM_LAYERS, NUM_LAYERS);
    JPH_BroadPhaseLayerInterfaceTable_MapObjectToBroadPhaseLayer(w->bpLayer, LAYER_NON_MOVING, 0);
    JPH_BroadPhaseLayerInterfaceTable_MapObjectToBroadPhaseLayer(w->bpLayer, LAYER_MOVING, 1);

    w->objVsBp = JPH_ObjectVsBroadPhaseLayerFilterTable_Create(
        w->bpLayer, NUM_LAYERS, w->layerPairFilter, NUM_LAYERS);

    /* Physics system */
    JPH_PhysicsSystemSettings settings = { 0 };
    settings.maxBodies = 1024;
    settings.numBodyMutexes = 0;
    settings.maxBodyPairs = 1024;
    settings.maxContactConstraints = 1024;
    settings.broadPhaseLayerInterface = w->bpLayer;
    settings.objectLayerPairFilter = w->layerPairFilter;
    settings.objectVsBroadPhaseLayerFilter = w->objVsBp;

    w->phys = JPH_PhysicsSystem_Create(&settings);
    w->bi = JPH_PhysicsSystem_GetBodyInterface(w->phys);
    w->nq = JPH_PhysicsSystem_GetNarrowPhaseQuery(w->phys);

    /* Gravedad por defecto */
    JPH_Vec3 gravity = { 0.0f, -9.8f, 0.0f };
    JPH_PhysicsSystem_SetGravity(w->phys, &gravity);

    w->initialized = 1;
    return w;
}

void gphys3d_world_destroy(gphys3d_world_t* w) {
    if (!w) return;
    if (w->phys) JPH_PhysicsSystem_Destroy(w->phys);
    if (w->objVsBp) JPH_ObjectVsBroadPhaseLayerFilter_Destroy(w->objVsBp);
    if (w->bpLayer) JPH_BroadPhaseLayerInterface_Destroy(w->bpLayer);
    if (w->layerPairFilter) JPH_ObjectLayerPairFilter_Destroy(w->layerPairFilter);
    if (w->jobSystem) JPH_JobSystem_Destroy(w->jobSystem);
    if (w->allocator) JPH_TempAllocator_Destroy(w->allocator);
    free(w);
}

void gphys3d_world_step(gphys3d_world_t* w, float dt) {
    if (!w || !w->initialized) return;
    if (!w->broadphase_optimized) {
        JPH_PhysicsSystem_OptimizeBroadPhase(w->phys);
        w->broadphase_optimized = 1;
    }
    JPH_PhysicsSystem_Update(w->phys, dt, 1, w->allocator, w->jobSystem);
}

/* Helper: crear body box */
static gphys3d_body_t* create_box(gphys3d_world_t* w,
    float hx, float hy, float hz,
    float px, float py, float pz,
    JPH_MotionType motionType, float mass) {
    if (!w || !w->initialized) return NULL;

    JPH_Vec3 halfExtent = { hx, hy, hz };
    JPH_BoxShape* shape = JPH_BoxShape_Create(&halfExtent, JPH_DEFAULT_CONVEX_RADIUS);
    if (!shape) return NULL;

    JPH_RVec3 pos = { px, py, pz };
    JPH_BodyCreationSettings* settings = JPH_BodyCreationSettings_Create3(
        (const JPH_Shape*)shape, &pos, NULL, motionType,
        motionType == JPH_MotionType_Static ? LAYER_NON_MOVING : LAYER_MOVING);
    if (!settings) return NULL;

    /* Mass para dynamic */
    if (motionType == JPH_MotionType_Dynamic && mass > 0) {
        JPH_MassProperties mp = { 0 };
        mp.mass = mass;
        JPH_BodyCreationSettings_SetMassPropertiesOverride(settings, &mp);
    }

    JPH_BodyID id = JPH_BodyInterface_CreateAndAddBody(w->bi, settings,
        motionType == JPH_MotionType_Static ? JPH_Activation_DontActivate : JPH_Activation_Activate);
    JPH_BodyCreationSettings_Destroy(settings);

    if (id == 0xFFFFFFFF) return NULL;

    gphys3d_body_t* body = body_wrap(w, id);
    if (!body) {
        JPH_BodyInterface_RemoveAndDestroyBody(w->bi, id);
        return NULL;
    }
    return body;
}

gphys3d_body_t* gphys3d_add_static_box(gphys3d_world_t* w,
    float hx, float hy, float hz, float px, float py, float pz) {
    return create_box(w, hx, hy, hz, px, py, pz, JPH_MotionType_Static, 0.0f);
}

gphys3d_body_t* gphys3d_add_dynamic_box(gphys3d_world_t* w,
    float hx, float hy, float hz, float px, float py, float pz, float mass) {
    return create_box(w, hx, hy, hz, px, py, pz, JPH_MotionType_Dynamic, mass);
}

gphys3d_body_t* gphys3d_add_character(gphys3d_world_t* w,
    float radius, float height, float px, float py, float pz) {
    if (!w || !w->initialized) return NULL;

    float halfHeight = (height - 2.0f * radius) * 0.5f;
    if (halfHeight < 0.01f) halfHeight = 0.01f;

    JPH_CapsuleShape* shape = JPH_CapsuleShape_Create(halfHeight, radius);
    if (!shape) return NULL;

    JPH_RVec3 pos = { px, py, pz };
    JPH_BodyCreationSettings* settings = JPH_BodyCreationSettings_Create3(
        (const JPH_Shape*)shape, &pos, NULL, JPH_MotionType_Dynamic, LAYER_MOVING);
    if (!settings) return NULL;

    JPH_BodyID id = JPH_BodyInterface_CreateAndAddBody(w->bi, settings, JPH_Activation_Activate);
    JPH_BodyCreationSettings_Destroy(settings);

    if (id == 0xFFFFFFFF) return NULL;

    gphys3d_body_t* body = body_wrap(w, id);
    if (!body) {
        JPH_BodyInterface_RemoveAndDestroyBody(w->bi, id);
        return NULL;
    }
    return body;
}

void gphys3d_body_get_transform(const gphys3d_body_t* b, float* pos3, float* quat4) {
    if (!b || !b->world) return;
    JPH_RVec3 pos;
    JPH_Quat rot;
    JPH_BodyInterface_GetPositionAndRotation(b->world->bi, b->id, &pos, &rot);
    if (pos3) {
        pos3[0] = (float)pos.x;
        pos3[1] = (float)pos.y;
        pos3[2] = (float)pos.z;
    }
    if (quat4) {
        quat4[0] = rot.x;
        quat4[1] = rot.y;
        quat4[2] = rot.z;
        quat4[3] = rot.w;
    }
}

void gphys3d_body_set_linear_velocity(gphys3d_body_t* b, const float v[3]) {
    if (!v || !body_moveable(b)) return;
    JPH_Vec3 velocity = { v[0], v[1], v[2] };
    JPH_BodyInterface_SetLinearVelocity(b->world->bi, b->id, &velocity);
}

void gphys3d_body_get_linear_velocity(const gphys3d_body_t* b, float v_out[3]) {
    if (!v_out) return;
    v_out[0] = 0.0f;
    v_out[1] = 0.0f;
    v_out[2] = 0.0f;
    if (!b || !b->world || !b->world->initialized) return;
    JPH_Vec3 velocity;
    JPH_BodyInterface_GetLinearVelocity(b->world->bi, b->id, &velocity);
    v_out[0] = velocity.x;
    v_out[1] = velocity.y;
    v_out[2] = velocity.z;
}

void gphys3d_body_apply_impulse(gphys3d_body_t* b, const float impulse[3]) {
    if (!impulse || !body_moveable(b)) return;
    JPH_Vec3 value = { impulse[0], impulse[1], impulse[2] };
    JPH_BodyInterface_AddImpulse(b->world->bi, b->id, &value);
}

gphys3d_raycast_t gphys3d_raycast(gphys3d_world_t* w,
    float from[3], float dir[3], float max_dist) {
    gphys3d_raycast_t result;
    memset(&result, 0, sizeof(result));
    result.hit = 0;
    result.t = max_dist;
    result.body = NULL;

    if (!w || !w->initialized || !from || !dir || max_dist <= 0.0f) return result;

    if (!w->broadphase_optimized) {
        JPH_PhysicsSystem_OptimizeBroadPhase(w->phys);
        w->broadphase_optimized = 1;
    }

    /* Obtener query fresco (puede invalidarse tras step) */
    const JPH_NarrowPhaseQuery* nq = JPH_PhysicsSystem_GetNarrowPhaseQuery(w->phys);

    /* En Jolt, inDirection codifica direction * max_distance.
     * rayResult.fraction está en [0,1] (fracción del vector dirección). */
    float len = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (len < 1e-6f) return result;
    JPH_Vec3 direction = { dir[0]/len * max_dist, dir[1]/len * max_dist, dir[2]/len * max_dist };
    JPH_RVec3 origin = { from[0], from[1], from[2] };
    
    JPH_RayCastResult rayResult;
    rayResult.bodyID = 0xFFFFFFFF;
    rayResult.fraction = 1.0f;  /* 1.0 = recorrido completo del vector dirección */
    rayResult.subShapeID2 = 0;

    bool hit = JPH_NarrowPhaseQuery_CastRay(nq, &origin, &direction,
        &rayResult, NULL, NULL, NULL);

    if (hit) {
        result.hit = 1;
        result.t = rayResult.fraction * max_dist;  /* fracción × longitud total */
        result.point[0] = from[0] + (dir[0]/len) * result.t;
        result.point[1] = from[1] + (dir[1]/len) * result.t;
        result.point[2] = from[2] + (dir[2]/len) * result.t;
        result.normal[0] = 0.0f;
        result.normal[1] = 1.0f;
        result.normal[2] = 0.0f;
        uint64_t userData = JPH_BodyInterface_GetUserData(w->bi, rayResult.bodyID);
        if (userData != 0) {
            gphys3d_body_t* body = (gphys3d_body_t*)(uintptr_t)userData;
            if (body && body->world == w && body->id == rayResult.bodyID) {
                result.body = body;
            }
        }
    }
    return result;
}
