#include "fps_procedural.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "fallo en linea %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

int main(void)
{
    FpsProcedural procedural;
    FpsMap map;
    FpsTargetSet range;
    FpsPlayer player;
    CHECK(fps_procedural_init(&procedural) == 0);
    CHECK(procedural.map.box_count > 30);
    CHECK(procedural.map.ramp_count >= 4);
    CHECK(fps_procedural_map_to_fps(&procedural.map, &map) == 0);
    CHECK(map.count > (int)procedural.map.box_count);

    memset(&range, 0, sizeof range);
    range.count = 2;
    range.targets[0] = (FpsTarget){ 0.0f, 0.9f, 8.0f, 0.35f, 0.9f, 0.35f, 60, true };
    range.targets[1] = (FpsTarget){ -8.0f, 0.9f, 0.0f, 0.35f, 0.9f, 0.35f, 60, true };
    CHECK(fps_procedural_spawn(&procedural, &range) == 0);
    CHECK(procedural.actor_count == 2);
    const GarenaEntityData* actor = GARENA_Get(&procedural.world, procedural.actors[0]);
    CHECK(actor && actor->part_count == 11);
    const GarenaEntityData* weapon = GARENA_Get(&procedural.world, procedural.weapons[0]);
    CHECK(weapon && weapon->part_count == 7 && weapon->parent == procedural.actors[0]);

    fps_player_init(&player, 0.0f, 20.0f);
    player.yaw = 0.0f;
    fps_procedural_sync(&procedural, &range, &player, 1.0f / 60.0f);
    actor = GARENA_Get(&procedural.world, procedural.actors[0]);
    CHECK(actor && actor->anim_playing);
    GM_Mat4 matrix;
    CHECK(GARENA_GetPartMatrix(&procedural.world, procedural.actors[0], 2, &matrix) == GARENA_OK);
    GM_Vec3 head = GM_Mat4TransformPoint(&matrix, (GM_Vec3){ 0.0f, 0.0f, 0.0f });
    CHECK(isfinite((double)head.x) && isfinite((double)head.y) && head.y > 1.0f);
    CHECK(GARENA_GetPartMatrix(&procedural.world, procedural.view_weapon, 0, &matrix) == GARENA_OK);

    player.x = 100.0f;
    range.targets[0].x = 2.0f;
    fps_procedural_sync(&procedural, &range, &player, 1.0f / 60.0f);
    actor = GARENA_Get(&procedural.world, procedural.actors[0]);
    CHECK(actor && procedural.animation[0] == GARENA_HUMAN_WALK);
    CHECK(fabsf(actor->position.x - 2.0f) < 0.0001f);

    fps_procedural_shutdown(&procedural);
    CHECK(fps_procedural_world(&procedural) != NULL);
    puts("fps procedural: mapa, maniqui, armas, animacion y viewmodel OK");
    return 0;
}
