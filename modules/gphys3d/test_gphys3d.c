/* test_gphys3d.c — Test básico de gphys3d.
 *
 * Verifica: create world, add bodies, step, get transform, raycast.
 *
 * Compilar (desde modules/gphys3d/):
 *   cc -std=c99 -I. -Ivendor/joltc test_gphys3d.c build/libgphys3d.a \
 *       -Lvendor/joltc -ljoltc -lm -lpthread \
 *       -Wl,-rpath,$(CURDIR)/vendor/joltc -o build/test_gphys3d
 *
 * Ejecutar:
 *   LD_LIBRARY_PATH=vendor/joltc ./build/test_gphys3d
 */
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include "gphys3d.h"

int main(void) {
    printf("=== gphys3d test ===\n\n");

    /* 1. Create world */
    gphys3d_world_t* world = gphys3d_world_create();
    assert(world != NULL);
    printf("1. World creado: OK\n");

    /* 2. Add static floor */
    gphys3d_body_t* floor = gphys3d_add_static_box(world,
        10.0f, 0.5f, 10.0f,  0.0f, -1.0f, 0.0f);
    assert(floor != NULL);
    printf("2. Suelo estático (box 10x0.5x10) creado: OK\n");

    /* 3. Add dynamic box */
    gphys3d_body_t* box = gphys3d_add_dynamic_box(world,
        0.5f, 0.5f, 0.5f,  0.0f, 5.0f, 0.0f,  1.0f);
    assert(box != NULL);
    printf("3. Caja dinámica (0.5^3, masa 1.0) creada: OK\n");

    /* 4. Add character (capsule) */
    gphys3d_body_t* capsule = gphys3d_add_character(world,
        0.3f, 1.8f,  2.0f, 3.0f, 0.0f);
    assert(capsule != NULL);
    printf("4. Cápsula (r=0.3, h=1.8) creada: OK\n");

    /* 5. Raycast ANTES de simular */
    printf("5. Raycast ANTES de simular:\n");
    float from[3] = {0.0f, 10.0f, 0.0f};
    float dir[3] = {0.0f, -1.0f, 0.0f};
    gphys3d_raycast_t hit = gphys3d_raycast(world, from, dir, 20.0f);
    printf("   Raycast desde y=10 hacia abajo: hit=%d t=%.3f\n", hit.hit, hit.t);
    if (hit.hit) {
        printf("   OK: raycast impactó a t=%.3f (punto y=%.3f)\n", hit.t, hit.point[1]);
    } else {
        printf("   FALLO: no impactó\n");
    }

    /* 6. Step simulation */
    printf("\n6. Simulando 120 frames (2s @ 60Hz):\n");
    for (int i = 0; i < 120; i++) {
        gphys3d_world_step(world, 1.0f / 60.0f);
        if (i % 30 == 0 || i == 119) {
            float pos[3], quat[4];
            gphys3d_body_get_transform(box, pos, quat);
            printf("   frame %3d: caja y=%.3f\n", i, pos[1]);
        }
    }
    printf("\n");

    /* 7. Verify box fell */
    float pos[3], quat[4];
    gphys3d_body_get_transform(box, pos, quat);
    printf("7. Caja final: pos=(%.3f, %.3f, %.3f)\n", pos[0], pos[1], pos[2]);
    assert(pos[1] < 5.0f); /* debería haber caído */
    printf("   OK: la caja cayó de y=5.0 a y=%.3f\n", pos[1]);

    /* 8. Raycast DESPUÉS de simular */
    printf("\n8. Raycast DESPUÉS de simular:\n");
    hit = gphys3d_raycast(world, from, dir, 20.0f);
    printf("   Raycast desde y=10 hacia abajo: hit=%d t=%.3f\n", hit.hit, hit.t);
    if (hit.hit) {
        printf("   OK: raycast impactó a t=%.3f (punto y=%.3f)\n", hit.t, hit.point[1]);
    } else {
        printf("   FALLO: no impactó\n");
    }

    /* 9. Cleanup */
    gphys3d_world_destroy(world);
    printf("\n9. World destruido: OK\n");

    printf("\n=== Test completado ===\n");
    return 0;
}
