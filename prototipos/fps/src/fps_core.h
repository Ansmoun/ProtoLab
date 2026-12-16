/* fps_core.h — núcleo headless del FPS (B-F1): jugador + movimiento + colisión
 *
 * C99 puro, determinista, sin raylib, sin malloc. La capa raylib (demo_fps.c)
 * solo dibuja y bombea entrada; TODO el estado del juego vive aquí y corre
 * dentro del update de la fachada gmotor (paso fijo 60 Hz).
 *
 * Colisión 3D: STUB local (stubs/fps_collide3d_stub.h) mientras llega la
 * capacidad gphys-3D pedida por el buzón (colisión AABB 3D + raycast 3D).
 */
#ifndef FPS_CORE_H
#define FPS_CORE_H

#include <stdbool.h>

#define FPS_VERSION "fps B-F1 v0.1.0"

/* Tuneo de movimiento (unidades = metros, estilo CS moderno) */
#define FPS_WALK_SPEED    4.6f
#define FPS_SPRINT_SPEED  7.0f
#define FPS_CROUCH_SPEED  2.5f
#define FPS_ACCEL_GROUND  60.0f
#define FPS_ACCEL_AIR     8.0f
#define FPS_FRICTION      8.0f
#define FPS_JUMP_VEL      6.4f
#define FPS_GRAVITY       19.6f
#define FPS_STEP_HEIGHT   0.55f

#define FPS_STAND_HEIGHT  1.80f
#define FPS_CROUCH_HEIGHT 1.20f
#define FPS_STAND_EYE     1.62f
#define FPS_CROUCH_EYE    1.05f
#define FPS_PLAYER_RADIUS 0.35f
#define FPS_EYE_LERP      12.0f  /* suavizado de altura de ojos al agacharse */

#define FPS_MAX_BOXES 256

typedef struct FpsBox {
    float x, y, z;        /* centro */
    float hx, hy, hz;     /* semi-extensiones */
} FpsBox;

typedef struct FpsMap {
    FpsBox boxes[FPS_MAX_BOXES];
    int    count;
} FpsMap;

typedef struct FpsPlayer {
    float x, y, z;        /* y = pies */
    float vx, vy, vz;
    float yaw, pitch;     /* radianes */
    float height;
    float eye;            /* altura de ojos suavizada */
    bool  grounded, crouching, sprinting;

    /* estado del frame anterior para interpolación de render (alpha) */
    float px, py, pz;
    float peye;
} FpsPlayer;

/* entrada del frame (la capa raylib la arma desde ginput) */
typedef struct FpsInput {
    float move_x, move_z;  /* -1..1 en ejes locales (strafe, forward) */
    bool  jump, sprint, crouch;
    float mdx, mdy;        /* delta de ratón en píxeles */
} FpsInput;

void fps_map_clear(FpsMap *m);
int  fps_map_add(FpsMap *m, float x, float y, float z,
                 float hx, float hy, float hz);

void fps_player_init(FpsPlayer *p, float x, float z);
/* un paso fijo de dt (60 Hz); gira, acelera, fricciona, integra y resuelve */
void fps_player_update(FpsPlayer *p, const FpsMap *map, const FpsInput *in,
                       float dt);

/* ojos interpolados para el render (alpha 0..1) */
void fps_player_render_pose(const FpsPlayer *p, float alpha,
                            float *ex, float *ey, float *ez,
                            float *yaw, float *pitch);

/* sensibilidad de ratón (rad por píxel) */
#define FPS_MOUSE_SENS 0.0022f

#endif
