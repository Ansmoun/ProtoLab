#ifndef FPS_PROCEDURAL_H
#define FPS_PROCEDURAL_H

#include "fps_core.h"
#include "garena.h"

#define FPS_PROC_MAX_ACTORS 8

typedef struct FpsProcedural {
    GarenaWorld world;
    GarenaMap map;
    GarenaEntity actors[FPS_PROC_MAX_ACTORS];
    GarenaEntity weapons[FPS_PROC_MAX_ACTORS];
    GarenaEntity view_weapon;
    int actor_count;
    int animation[FPS_PROC_MAX_ACTORS];
    float last_x[FPS_PROC_MAX_ACTORS];
    float last_z[FPS_PROC_MAX_ACTORS];
} FpsProcedural;

int fps_procedural_init(FpsProcedural* procedural);
void fps_procedural_shutdown(FpsProcedural* procedural);
int fps_procedural_map_to_fps(const GarenaMap* source, FpsMap* destination);
int fps_procedural_spawn(FpsProcedural* procedural, const FpsTargetSet* range);
void fps_procedural_sync(FpsProcedural* procedural, const FpsTargetSet* range,
                         const FpsPlayer* player, float dt);
const GarenaWorld* fps_procedural_world(const FpsProcedural* procedural);
GarenaEntity fps_procedural_view_weapon(const FpsProcedural* procedural);

#endif
