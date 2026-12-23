/* demo_gphys3d.c — Demo del módulo gphys3d (física 3D sobre Jolt vía joltc).
 *
 * Verifica:
 *   1. Creación de mundo y cuerpos (suelo, caja dinámica, personaje cápsula)
 *   2. Caída de la caja bajo gravedad y reposo sobre el suelo
 *   3. Movimiento del personaje y lectura de transform
 *   4. Raycast vertical hacia el suelo
 *
 * Sin raylib: demo de consola con asserts. Exit 0 = todo OK.
 *
 * Compilar (desde repo root):
 *   make -C examples/demo_gphys3d demo
 * Ejecutar:
 *   make -C examples/demo_gphys3d run
 */
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include "gphys3d.h"

#define FLOOR_TOP_Y   (-0.5f)  /* suelo: centro y=-1.0, half-height 0.5 */
#define BOX_HALF      0.5f
#define REST_Y        (FLOOR_TOP_Y + BOX_HALF)  /* y=0.0 esperado */
#define TOL           0.1f     /* tolerancia de penetración */

int main(void)
{
    printf("=== demo_gphys3d ===\n\n");

    /* 1. Mundo */
    gphys3d_world_t* world = gphys3d_world_create();
    assert(world != NULL);
    printf("1. World creado\n");

    /* 2. Suelo estático: box 20x1x20 en y=-1.0 (top en y=-0.5) */
    gphys3d_body_t* floor = gphys3d_add_static_box(world,
        10.0f, 0.5f, 10.0f,  0.0f, -1.0f, 0.0f);
    assert(floor != NULL);
    printf("2. Suelo estático creado (top en y=%.1f)\n", FLOOR_TOP_Y);

    /* 3. Caja dinámica que cae desde y=5.0 */
    gphys3d_body_t* box = gphys3d_add_dynamic_box(world,
        BOX_HALF, BOX_HALF, BOX_HALF,  0.0f, 5.0f, 0.0f,  1.0f);
    assert(box != NULL);
    printf("3. Caja dinámica creada en y=5.0 (masa 1.0)\n");

    /* 4. Personaje (cápsula) */
    gphys3d_body_t* player = gphys3d_add_character(world,
        0.3f, 1.8f,  3.0f, 2.0f, 0.0f);
    assert(player != NULL);
    printf("4. Personaje (cápsula r=0.3 h=1.8) creado en (3, 2, 0)\n");

    /* 5. Simular 120 frames @ 60Hz */
    printf("5. Simulando 120 frames (2s @ 60Hz):\n");
    for (int i = 0; i < 120; i++) {
        gphys3d_world_step(world, 1.0f / 60.0f);
        if (i % 30 == 0 || i == 119) {
            float pos[3], quat[4];
            gphys3d_body_get_transform(box, pos, quat);
            printf("   frame %3d: caja y=%.3f\n", i, pos[1]);
        }
    }
    printf("\n");

    /* 6. Assert: la caja cayó y descansa sobre el suelo */
    float pos[3], quat[4];
    gphys3d_body_get_transform(box, pos, quat);
    printf("6. Caja final: y=%.3f (esperado ~%.3f)\n", pos[1], REST_Y);
    assert(pos[1] < 5.0f - 1.0f);              /* cayó al menos 1 unidad */
    assert(fabsf(pos[1] - REST_Y) < TOL);      /* descansa cerca del reposo */
    printf("   OK: cayó y descansa sobre el suelo\n");

    /* 7. Personaje: leer transform y verificar que está sobre el suelo */
    gphys3d_body_get_transform(player, pos, quat);
    printf("7. Personaje: pos=(%.2f, %.2f, %.2f)\n", pos[0], pos[1], pos[2]);
    assert(pos[1] > FLOOR_TOP_Y);              /* no atravesó el suelo */
    printf("   OK: personaje no atravesó el suelo\n");

    /* 8. Raycast vertical desde y=10 hacia abajo */
    float from[3] = { 0.0f, 10.0f, 0.0f };
    float dir[3]  = { 0.0f, -1.0f, 0.0f };
    gphys3d_raycast_t hit = gphys3d_raycast(world, from, dir, 20.0f);
    printf("8. Raycast desde y=10: hit=%d t=%.3f punto_y=%.3f\n",
           hit.hit, hit.t, hit.point[1]);
    assert(hit.hit == 1);
    /* Debe impactar en la caja (ahora en el suelo, top ~y=0.5) o en el suelo */
    assert(hit.point[1] < 1.0f && hit.point[1] > FLOOR_TOP_Y - TOL);
    printf("   OK: raycast impactó a y=%.3f\n", hit.point[1]);

    /* 9. Cleanup */
    gphys3d_world_destroy(world);
    printf("\n9. World destruido\n");

    printf("\n=== demo_gphys3d: TODAS LAS VERIFICACIONES PASARON ===\n");
    return 0;
}
