#ifndef GARENA_RAYLIB_H
#define GARENA_RAYLIB_H

#include "garena.h"
#include "raylib.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GARaylibRenderer {
    Mesh cube;
    Mesh sphere;
    Mesh cylinder;
    Material material;
    bool ready;
} GARaylibRenderer;

int GARaylibInit(GARaylibRenderer* renderer);
void GARaylibShutdown(GARaylibRenderer* renderer);
Color GARaylibColor(uint32_t color);
void GARaylibDrawMap(const GARaylibRenderer* renderer, const GarenaMap* map);
void GARaylibDrawEntity(const GARaylibRenderer* renderer, const GarenaWorld* world,
                        GarenaEntity id);
void GARaylibDrawEntityPrimitives(const GarenaWorld* world, GarenaEntity id);

#ifdef __cplusplus
}
#endif

#endif
