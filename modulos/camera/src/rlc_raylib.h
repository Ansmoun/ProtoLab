// rlc_raylib.h — capa fina de Camara (3): aplica la transformada del nucleo
// a Camera2D/Camera3D de raylib. Nada de decision aqui: el nucleo ya decidio.
#ifndef RLC_RAYLIB_H
#define RLC_RAYLIB_H

#ifndef RLC_DISABLED
#include "rlc.h"
#include "raylib.h"

// vuelca Get2D en un Camera2D (target/zoom/rotation)
static void RLC_Apply2D(Camera2D *cam)
{
    float x, y, zoom, rot;
    RLC_Get2D(&x, &y, &zoom, &rot);
    if (cam) {
        cam->target.x = x;
        cam->target.y = y;
        cam->zoom = zoom > 0.0f ? zoom : 1.0f;
        cam->rotation = rot;
    }
}

// vuelca Get3D en un Camera3D (position/target/fovy)
static void RLC_Apply3D(Camera3D *cam)
{
    float pos[3], tgt[3], fov;
    RLC_Get3D(pos, tgt, &fov);
    if (cam) {
        cam->position.x = pos[0]; cam->position.y = pos[1]; cam->position.z = pos[2];
        cam->target.x = tgt[0]; cam->target.y = tgt[1]; cam->target.z = tgt[2];
        if (fov > 0.0f) cam->fovy = fov;
    }
}

#else
// ghost: sin cuerpo, compila fuera
typedef struct RLC_RaylibGhost { int unused; } RLC_RaylibGhost;
#endif // RLC_DISABLED
#endif // RLC_RAYLIB_H
