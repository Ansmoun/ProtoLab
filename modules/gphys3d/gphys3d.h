/* gphys3d.h — ProtoLab módulo: Física 3D (wrapper sobre Jolt vía joltc).
 *
 * API C99 pura sobre Jolt Physics 3D. Linkeo dinámico contra libjoltc.so.
 * Coexiste con gphys (2D) — no se tocan entre sí.
 *
 * Dependencias: joltc.h + libjoltc.so (vendor/joltc/, symlink a gphys/vendor/)
 */
#ifndef GPHYS3D_H
#define GPHYS3D_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Tipos opacos */
typedef struct gphys3d_world_s gphys3d_world_t;
typedef struct gphys3d_body_s  gphys3d_body_t;

/* Ciclo de vida */
gphys3d_world_t* gphys3d_world_create(void);
void             gphys3d_world_destroy(gphys3d_world_t* w);
void             gphys3d_world_step(gphys3d_world_t* w, float dt);

/* Bodies —_boxes (half extents) */
gphys3d_body_t* gphys3d_add_static_box(gphys3d_world_t* w,
    float hx, float hy, float hz, float px, float py, float pz);
gphys3d_body_t* gphys3d_add_dynamic_box(gphys3d_world_t* w,
    float hx, float hy, float hz, float px, float py, float pz, float mass);

/* Character — capsule */
gphys3d_body_t* gphys3d_add_character(gphys3d_world_t* w,
    float radius, float height, float px, float py, float pz);

/* Transform */
void gphys3d_body_get_transform(const gphys3d_body_t* b, float* pos3, float* quat4);

void gphys3d_body_set_linear_velocity(gphys3d_body_t* b, const float v[3]);
void gphys3d_body_get_linear_velocity(const gphys3d_body_t* b, float v_out[3]);
void gphys3d_body_apply_impulse(gphys3d_body_t* b, const float impulse[3]);

/* Raycast */
typedef struct {
    int   hit;
    float point[3];
    float normal[3];
    float t;
    gphys3d_body_t* body;
} gphys3d_raycast_t;

gphys3d_raycast_t gphys3d_raycast(gphys3d_world_t* w,
    float from[3], float dir[3], float max_dist);

#ifdef __cplusplus
}
#endif

#endif /* GPHYS3D_H */
