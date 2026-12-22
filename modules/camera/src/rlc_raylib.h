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
        if (cam->up.x == 0.0f && cam->up.y == 0.0f && cam->up.z == 0.0f)
            cam->up = (Vector3){ 0.0f, 1.0f, 0.0f };   // 'up' a cero = matriz degenerada
    }
}

// v0.3.0 (R4): color de limpieza = cielo en la direccion de vista de la camara
// y tonemap/exposure de raylib (RLSW: backend de shaders pendiente, tonemap CPU).
static void RLC_ApplyEnv3D(Camera3D *cam)
{
    if (!cam) return;
    float dir[3] = {
        cam->target.x - cam->position.x,
        cam->target.y - cam->position.y,
        cam->target.z - cam->position.z
    };
    float sky[4];
    RLC_SkyColor(dir, sky);
    Color c;
    c.r = (unsigned char)(sky[0] * 255.0f + 0.5f);
    c.g = (unsigned char)(sky[1] * 255.0f + 0.5f);
    c.b = (unsigned char)(sky[2] * 255.0f + 0.5f);
    c.a = 255;
    ClearBackground(c);
}

// niebla lineal por objeto (tecnica de la epoca, CPU): lerp color->niebla
// segun RLC_FogFactor(dist). Devuelve el color ya mezclado para DrawCube etc.
static Color RLC_ObjectFog(Color base, float dist)
{
    float rgba[4] = { base.r / 255.0f, base.g / 255.0f,
                      base.b / 255.0f, base.a / 255.0f };
    float out[4];
    RLC_FogColor(rgba, dist, out);
    Color c;
    c.r = (unsigned char)(out[0] * 255.0f + 0.5f);
    c.g = (unsigned char)(out[1] * 255.0f + 0.5f);
    c.b = (unsigned char)(out[2] * 255.0f + 0.5f);
    c.a = (unsigned char)(out[3] * 255.0f + 0.5f);
    return c;
}

#else
// ghost: sin cuerpo, compila fuera
typedef struct RLC_RaylibGhost { int unused; } RLC_RaylibGhost;
#endif // RLC_DISABLED
#endif // RLC_RAYLIB_H
