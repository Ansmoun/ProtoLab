/* demo_jolt.c — Demo de Jolt Physics 3D usando joltc directamente.
 *
 * MUESTRA: init, world, cuerpos (box/sphere/capsule), step, transform,
 * raycast, remove, cleanup.
 *
 * BUG CONOCIDO: El raycast en la sección 8 usa CastRay incorrectamente.
 * Jolt requiere inDirection = dir * max_dist y fraction en [0,1].
 * Aquí se pasa dir normalizado con fraction=2.0, por eso siempre
 * imprime "sin hit". Ver modules/gphys3d/gphys3d.c (gphys3d_raycast)
 * para el uso correcto.
 *
 * Compilar (desde modules/gphys/):
 *   gcc -std=c99 -I vendor/joltc src/demo_jolt.c \
 *       vendor/joltc/libjoltc.so vendor/joltc/libJolt.a \
 *       -o build/demo_jolt -lm -lpthread -Wl,-rpath,vendor/joltc
 *
 * Ejecutar:
 *   LD_LIBRARY_PATH=vendor/joltc ./build/demo_jolt
 */
#include <stdio.h>
#include <math.h>
#include "joltc.h"

#define LAYER_NON_MOVING 0
#define LAYER_MOVING     1
#define NUM_LAYERS       2

int main(void)
{
    /* === Init === */
    JPH_RegisterDefaultAllocator();
    JPH_CreateFactory();
    JPH_RegisterTypes();

    JPH_TempAllocator* allocator = JPH_TempAllocator_CreateDefault();
    JPH_JobSystem* jobSystem = JPH_JobSystemThreadPool_Create(NULL);

    /* === Capas y filtros === */
    JPH_ObjectLayerPairFilter* layerPairFilter = JPH_ObjectLayerPairFilterTable_Create(NUM_LAYERS);
    JPH_ObjectLayerPairFilterTable_EnableCollision(layerPairFilter, LAYER_NON_MOVING, LAYER_MOVING);
    JPH_ObjectLayerPairFilterTable_EnableCollision(layerPairFilter, LAYER_MOVING, LAYER_NON_MOVING);

    JPH_BroadPhaseLayerInterface* bpLayer = JPH_BroadPhaseLayerInterfaceTable_Create(NUM_LAYERS, NUM_LAYERS);
    JPH_BroadPhaseLayerInterfaceTable_MapObjectToBroadPhaseLayer(bpLayer, LAYER_NON_MOVING, 0);
    JPH_BroadPhaseLayerInterfaceTable_MapObjectToBroadPhaseLayer(bpLayer, LAYER_MOVING, 1);

    JPH_ObjectVsBroadPhaseLayerFilter* objVsBp = JPH_ObjectVsBroadPhaseLayerFilterTable_Create(
        bpLayer, NUM_LAYERS, layerPairFilter, NUM_LAYERS);

    /* === Physics system === */
    JPH_PhysicsSystemSettings settings = { 0 };
    settings.maxBodies = 1024;
    settings.numBodyMutexes = 0;
    settings.maxBodyPairs = 1024;
    settings.maxContactConstraints = 1024;
    settings.broadPhaseLayerInterface = bpLayer;
    settings.objectLayerPairFilter = layerPairFilter;
    settings.objectVsBroadPhaseLayerFilter = objVsBp;

    JPH_PhysicsSystem* phys = JPH_PhysicsSystem_Create(&settings);
    JPH_BodyInterface* bi = JPH_PhysicsSystem_GetBodyInterface(phys);

    JPH_Vec3 gravity = { 0.0f, -9.8f, 0.0f };
    JPH_PhysicsSystem_SetGravity(phys, &gravity);

    printf("=== Jolt Physics 3D Demo ===\n\n");

    /* === 1. Crear suelo (box estático) === */
    JPH_Vec3 floorHalf = { 10.0f, 0.5f, 10.0f };
    JPH_BoxShape* floorShape = JPH_BoxShape_Create(&floorHalf, JPH_DEFAULT_CONVEX_RADIUS);
    JPH_RVec3 floorPos = { 0.0, -1.0, 0.0 };
    JPH_BodyCreationSettings* floorSettings = JPH_BodyCreationSettings_Create3(
        (const JPH_Shape*)floorShape, &floorPos, NULL, JPH_MotionType_Static, LAYER_NON_MOVING);
    JPH_BodyID floorId = JPH_BodyInterface_CreateAndAddBody(bi, floorSettings, JPH_Activation_DontActivate);
    JPH_BodyCreationSettings_Destroy(floorSettings);
    printf("1. Suelo (box estático) creado. ID=%u\n", floorId);

    /* === 2. Crear esfera (dinámica) === */
    JPH_SphereShape* sphereShape = JPH_SphereShape_Create(0.5f);
    JPH_RVec3 spherePos = { 0.0, 5.0, 0.0 };
    JPH_BodyCreationSettings* sphereSettings = JPH_BodyCreationSettings_Create3(
        (const JPH_Shape*)sphereShape, &spherePos, NULL, JPH_MotionType_Dynamic, LAYER_MOVING);
    JPH_BodyID sphereId = JPH_BodyInterface_CreateAndAddBody(bi, sphereSettings, JPH_Activation_Activate);
    JPH_BodyCreationSettings_Destroy(sphereSettings);
    printf("2. Esfera (dinámica) creada. ID=%u\n", sphereId);

    /* === 3. Crear cápsula (dinámica) === */
    JPH_CapsuleShape* capsuleShape = JPH_CapsuleShape_Create(0.5f, 0.3f);
    JPH_RVec3 capsulePos = { 2.0, 3.0, 0.0 };
    JPH_BodyCreationSettings* capsuleSettings = JPH_BodyCreationSettings_Create3(
        (const JPH_Shape*)capsuleShape, &capsulePos, NULL, JPH_MotionType_Dynamic, LAYER_MOVING);
    JPH_BodyID capsuleId = JPH_BodyInterface_CreateAndAddBody(bi, capsuleSettings, JPH_Activation_Activate);
    JPH_BodyCreationSettings_Destroy(capsuleSettings);
    printf("3. Cápsula (dinámica) creada. ID=%u\n", capsuleId);

    /* === 4. Dar velocidad inicial a la esfera === */
    JPH_Vec3 vel = { 0.0f, -2.0f, 0.0f };
    JPH_BodyInterface_SetLinearVelocity(bi, sphereId, &vel);
    printf("4. Velocidad inicial a esfera: (0, -2, 0)\n\n");

    /* === 5. Optimizar broadphase === */
    JPH_PhysicsSystem_OptimizeBroadPhase(phys);
    printf("5. Broadphase optimizado.\n\n");

    /* === 6. Simular === */
    printf("6. Simulando 120 frames (2s @ 60Hz):\n");
    for (int i = 0; i < 120; i++) {
        JPH_PhysicsSystem_Update(phys, 1.0f / 60.0f, 1, allocator, jobSystem);
        if (i % 30 == 0 || i == 119) {
            JPH_RVec3 spos, cpos;
            JPH_BodyInterface_GetPosition(bi, sphereId, &spos);
            JPH_BodyInterface_GetPosition(bi, capsuleId, &cpos);
            printf("   frame %3d: esfera y=%.3f  capsula y=%.3f\n",
                   i, (float)spos.y, (float)cpos.y);
        }
    }
    printf("\n");

    /* === 7. Leer transform === */
    JPH_RVec3 spos;
    JPH_BodyInterface_GetPosition(bi, sphereId, &spos);
    JPH_Vec3 svel;
    JPH_BodyInterface_GetLinearVelocity(bi, sphereId, &svel);
    printf("7. Esfera final: pos=(%.3f, %.3f, %.3f) vel=(%.3f, %.3f, %.3f)\n",
           (float)spos.x, (float)spos.y, (float)spos.z, svel.x, svel.y, svel.z);

    /* === 8. Raycast === */
    JPH_RVec3 rayOrigin = { 0.0, 10.0, 0.0 };
    JPH_Vec3 rayDir = { 0.0f, -1.0f, 0.0f };
    JPH_RayCastResult rayResult;
    rayResult.bodyID = 0xFFFFFFFF;
    rayResult.fraction = 2.0f;
    const JPH_NarrowPhaseQuery* nq = JPH_PhysicsSystem_GetNarrowPhaseQuery(phys);
    bool rayHit = JPH_NarrowPhaseQuery_CastRay(nq, &rayOrigin, &rayDir, &rayResult, NULL, NULL, NULL);
    if (rayHit) {
        printf("8. Raycast: hit bodyID=%u fraction=%.3f\n", rayResult.bodyID, rayResult.fraction);
    } else {
        printf("8. Raycast: sin hit\n");
    }
    printf("\n");

    /* === 9. Mover cuerpo === */
    JPH_RVec3 newPos = { 5.0, 2.0, 0.0 };
    JPH_BodyInterface_SetPosition(bi, capsuleId, &newPos, JPH_Activation_Activate);
    JPH_RVec3 checkPos;
    JPH_BodyInterface_GetPosition(bi, capsuleId, &checkPos);
    printf("9. Cápsula movida a (5, 2, 0). Pos actual: (%.3f, %.3f, %.3f)\n",
           (float)checkPos.x, (float)checkPos.y, (float)checkPos.z);
    printf("\n");

    /* === 10. Remover cuerpos === */
    JPH_BodyInterface_RemoveAndDestroyBody(bi, sphereId);
    JPH_BodyInterface_RemoveAndDestroyBody(bi, capsuleId);
    JPH_BodyInterface_RemoveAndDestroyBody(bi, floorId);
    printf("10. Cuerpos removidos.\n\n");

    /* === Cleanup === */
    JPH_PhysicsSystem_Destroy(phys);
    JPH_ObjectVsBroadPhaseLayerFilter_Destroy(objVsBp);
    JPH_BroadPhaseLayerInterface_Destroy(bpLayer);
    JPH_ObjectLayerPairFilter_Destroy(layerPairFilter);
    JPH_JobSystem_Destroy(jobSystem);
    JPH_TempAllocator_Destroy(allocator);
    JPH_UnregisterTypes();
    JPH_DestroyFactory();

    printf("=== Demo completada ===\n");
    return 0;
}
