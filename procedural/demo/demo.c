// demo.c — demo de Generacion Procedural (9): "el taller de mundos".
// DOS mundos con UNA semilla: un mazo de Rogue (salas + pasillos) y un
// terreno fBm (que es un heightmap listo para Representacion 3D (7)).
//   ESPACIO   nueva semilla (mundos NUEVOS)
//   R         MISMA semilla (mundos IDENTICOS: el determinismo a la vista)
//   TAB       alternar panel mazo / panel terreno
//   F2/F3/F4  octavas del fBm (1/2/4)
// Medicion con Telemetria (14): scopes rlpg_dungeon y rlpg_fbm.

#include "rlpg.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "procedural v0.1.0"
#define FW 64
#define FH 40

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/procedural_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLPG_Rng world;
    uint64_t masterSeed = 20261215ull;
    RLPG_Stream(&world, masterSeed, 0);

    RLPG_DungeonCfg cfg = { .gw = 48, .gh = 32, .roomTarget = 12,
                            .minW = 3, .minH = 3, .maxW = 7, .maxH = 7,
                            .tries = 60 };
    RLPG_Dungeon dg;
    int rooms = 0;
    static float field[FW*FH];
    int octaves = 4;

    /* genera ambos mundos del maestro (streams separados) */
    #define REGEN() do { \
        { RLT_SCOPE(z, "rlpg_dungeon"); \
            rooms = RLPG_DungeonGen(masterSeed, &cfg, &dg); \
        RLT_ENDZ(z); } \
        { RLT_SCOPE(z, "rlpg_fbm"); \
            RLPG_Fbm2Field(masterSeed, 0, 0, 12.0f, octaves, 0.5f, field, FW, FH); \
        RLT_ENDZ(z); } \
    } while (0)

    RLT_Init(16.6);
    RLT_Budget("rlpg_dungeon", 0.05f);
    RLT_Budget("rlpg_fbm", 0.05f);
    InitWindow(960, 540, "ProtoLab procedural — " DEMO_VERSION " (el taller de mundos)");
    SetTargetFPS(60);
    RLTO_SetQuality(2);
    REGEN();

    int view = 0;   /* 0 = mazo, 1 = terreno */
    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();

        if (IsKeyPressed(KEY_SPACE)) {
            RLPG_NextU32(&world);          /* el stream maestro avanza */
            masterSeed = (uint64_t)RLPG_NextU32(&world) << 32
                       | RLPG_NextU32(&world);
            REGEN();
        }
        if (IsKeyPressed(KEY_R)) REGEN();  /* MISMA semilla: mundos identicos */
        if (IsKeyPressed(KEY_TAB)) view = !view;
        if (IsKeyPressed(KEY_F2)) { octaves = 1; REGEN(); }
        if (IsKeyPressed(KEY_F3)) { octaves = 2; REGEN(); }
        if (IsKeyPressed(KEY_F4)) { octaves = 4; REGEN(); }

        RLT_Begin("render");
        ClearBackground((Color){ 14, 13, 18, 255 });

        if (view == 0) {
            /* el mazo: celda 20x14 px centrado */
            float cell = 19.0f;
            float ox = (960 - cfg.gw * cell) / 2, oy = 70;
            for (int y = 0; y < dg.gh; y++)
                for (int x = 0; x < dg.gw; x++) {
                    uint8_t c = dg.grid[y * dg.gw + x];
                    if (!c) continue;
                    Color col = c == 1 ? (Color){ 70, 90, 130, 255 }
                                       : (Color){ 130, 100, 60, 255 };
                    DrawRectangle((int)(ox + x * cell), (int)(oy + y * cell),
                                  (int)cell, (int)cell, col);
                }
            for (int r = 0; r < dg.roomCount; r++) {
                RLPG_Room *o = &dg.rooms[r];
                DrawRectangleLinesEx((Rectangle){ ox + o->x * cell, oy + o->y * cell,
                                                  o->w * cell, o->h * cell },
                                     2.0f, (Color){ 120, 180, 255, 255 });
            }
        } else {
            /* el terreno fBm: heightmap en escala (listo para RLR3) */
            float cw = 960.0f / FW, chh = 380.0f / FH;
            for (int y = 0; y < FH; y++)
                for (int x = 0; x < FW; x++) {
                    float v = field[y * FW + x];
                    unsigned char g = (unsigned char)(v * 255.0f);
                    DrawRectangle((int)(x * cw), (int)(60 + y * chh),
                                  (int)cw + 1, (int)chh + 1,
                                  (Color){ (unsigned char)(g * 0.6f), g,
                                           (unsigned char)(g * 0.7f), 255 });
                }
        }

        DrawText(TextFormat("semilla: %08llx%08llx   %s   calidad: octavas=%d",
                 (unsigned long long)(masterSeed >> 32),
                 (unsigned long long)(masterSeed & 0xffffffff),
                 view ? "TERRENO fBm" : "MAZO ROGUE", octaves),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText(TextFormat("salas: %d   ESPACIO nueva semilla   R misma semilla (identico)   TAB vista",
                 rooms),
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("salas", (double)rooms);
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
