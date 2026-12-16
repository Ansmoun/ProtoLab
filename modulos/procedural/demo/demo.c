// demo.c — demo de Generacion Procedural (9): "el taller de mundos".
// CUATRO mundos con UNA semilla: mazo de Rogue, terreno fBm (heightmap
// listo para Representacion 3D (7)), mapa de biomas y mosaico WFC.
//   ESPACIO   nueva semilla (mundos NUEVOS)
//   R         MISMA semilla (mundos IDENTICOS: el determinismo a la vista)
//   TAB       ciclar panel: mazo / terreno / biomas / WFC
//   F2/F3/F4  octavas del fBm (1/2/4)
// Medicion con Telemetria (14): scopes rlpg_dungeon, rlpg_fbm,
// rlpg_biomas y rlpg_wfc.

#include "rlpg.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "procedural v0.2.1"
#define FW 64
#define FH 40
#define WW 32
#define WH 24

int main(int argc, char **argv)
{
    int shot = 0, frames = 240, view0 = 0;
    const char *shotPath = "/tmp/procedural_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--view") && i + 1 < argc) view0 = atoi(argv[++i]) % 5;
    }

    RLPG_Rng world;
    uint64_t masterSeed = 20261215ull;
    RLPG_Stream(&world, masterSeed, 0);

    RLPG_DungeonCfg cfg = { .gw = 48, .gh = 32, .roomTarget = 12,
                            .minW = 3, .minH = 3, .maxW = 7, .maxH = 7,
                            .tries = 60 };
    RLPG_Dungeon dg;
    int rooms = 0;
    static float field[FW*FH], tmp[FW*FH], hum[FW*FH];
    static uint8_t bio[FW*FH];
    static uint8_t wfc[WW*WH];
    static uint8_t caves[48*48];
    RLPG_CavesCfg ccfg; RLPG_CavesDefault(&ccfg);
    int wfcOk = 0;
    char seedCode[RLPG_SEED_CODE_LEN];
    int octaves = 4;
    RLPG_BiomeTable bt;
    RLPG_BiomeDefault(&bt);
    RLPG_WfcTile ts[16];
    for (int m = 0; m < 16; m++) {
        ts[m].n = (uint8_t)((m & 1) ? 1 : 0);
        ts[m].e = (uint8_t)((m & 2) ? 1 : 0);
        ts[m].s = (uint8_t)((m & 4) ? 1 : 0);
        ts[m].w = (uint8_t)((m & 8) ? 1 : 0);
    }

    /* genera los mundos del maestro (streams separados) */
    #define REGEN() do { \
        { RLT_SCOPE(z, "rlpg_dungeon"); \
            rooms = RLPG_DungeonGen(masterSeed, &cfg, &dg); \
        RLT_ENDZ(z); } \
        { RLT_SCOPE(z, "rlpg_fbm"); \
            RLPG_Fbm2Field(masterSeed, 0, 0, 12.0f, octaves, 0.5f, field, FW, FH); \
            RLPG_Fbm2Field(masterSeed + 1, 0, 0, 9.0f, 3, 0.5f, tmp, FW, FH); \
            RLPG_Fbm2Field(masterSeed + 2, 0, 0, 9.0f, 3, 0.5f, hum, FW, FH); \
        RLT_ENDZ(z); } \
        { RLT_SCOPE(z, "rlpg_biomas"); \
            RLPG_BiomeField(&bt, field, tmp, hum, bio, FW, FH); \
        RLT_ENDZ(z); } \
        { RLT_SCOPE(z, "rlpg_wfc"); \
            wfcOk = RLPG_WfcRun(ts, 16, WW, WH, masterSeed + 3, wfc) == 0; \
        RLT_ENDZ(z); } \
        RLPG_SeedEncode(masterSeed, seedCode); \
        { RLT_SCOPE(z, "rlpg_cuevas"); \
            RLPG_CavesGen(masterSeed + 4, &ccfg, caves); \
        RLT_ENDZ(z); } \
    } while (0)

    RLT_Init(16.6);
    RLT_Budget("rlpg_dungeon", 0.05f);
    RLT_Budget("rlpg_fbm", 0.05f);
    RLT_Budget("rlpg_biomas", 0.05f);
    RLT_Budget("rlpg_wfc", 8.0f);
    RLT_Budget("rlpg_cuevas", 1.0f);
    InitWindow(960, 540, "ProtoLab procedural — " DEMO_VERSION " (el taller de mundos)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);
    REGEN();

    static const Color biomeCol[RLPG_BIOME_MAX] = {
        [RLPG_BIOME_WATER]  = { 40, 80, 170, 255 },
        [RLPG_BIOME_SAND]   = { 205, 185, 110, 255 },
        [RLPG_BIOME_GRASS]  = { 60, 145, 60, 255 },
        [RLPG_BIOME_FOREST] = { 20, 90, 30, 255 },
        [RLPG_BIOME_DESERT] = { 225, 195, 95, 255 },
        [RLPG_BIOME_ROCK]   = { 125, 125, 135, 255 },
        [RLPG_BIOME_SNOW]   = { 240, 242, 248, 255 },
    };
    int view = view0;   /* 0 mazo, 1 terreno, 2 biomas, 3 WFC, 4 cuevas */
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
        if (IsKeyPressed(KEY_TAB)) view = (view + 1) % 5;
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
        } else if (view == 1 || view == 2) {
            /* terreno fBm (heightmap listo para RLR3) o biomas */
            float cw = 960.0f / FW, chh = 380.0f / FH;
            for (int y = 0; y < FH; y++)
                for (int x = 0; x < FW; x++) {
                    Color col;
                    if (view == 1) {
                        float v = field[y * FW + x];
                        unsigned char g = (unsigned char)(v * 255.0f);
                        col = (Color){ (unsigned char)(g * 0.6f), g,
                                       (unsigned char)(g * 0.7f), 255 };
                    } else {
                        col = biomeCol[bio[y * FW + x] % RLPG_BIOME_MAX];
                    }
                    DrawRectangle((int)(x * cw), (int)(60 + y * chh),
                                  (int)cw + 1, (int)chh + 1, col);
                }
        } else if (view == 4) {
            /* cuevas: roca oscura, suelo iluminado (autómatas celulares) */
            float cell = 19.0f;
            float ox = (960 - 48 * cell) / 2, oy = 70;
            for (int y = 0; y < 48; y++)
                for (int x = 0; x < 48; x++) {
                    int wall = caves[y * 48 + x];
                    Color col = wall ? (Color){ 52, 48, 58, 255 }
                                     : (Color){ 205, 172, 120, 255 };
                    DrawRectangle((int)(ox + x * cell), (int)(oy + y * cell),
                                  (int)cell, (int)cell, col);
                }
        } else {
            /* el mosaico WFC: verde=pradera, azul=agua, costas mezcladas */
            float cw = 960.0f / WW, chh = 400.0f / WH;
            for (int y = 0; y < WH; y++)
                for (int x = 0; x < WW; x++) {
                    uint8_t t = wfc[y * WW + x];
                    int water = (t & 1 ? 1 : 0) + (t & 2 ? 1 : 0)
                              + (t & 4 ? 1 : 0) + (t & 8 ? 1 : 0);
                    Color col = { (unsigned char)(90 - water * 15),
                                  (unsigned char)(200 - water * 20),
                                  (unsigned char)(60 + water * 40), 255 };
                    DrawRectangle((int)(x * cw), (int)(60 + y * chh),
                                  (int)cw + 1, (int)chh + 1, col);
                }
        }

        DrawText(TextFormat("semilla: %s (%08llx%08llx)   %s   calidad: octavas=%d",
                 seedCode,
                 (unsigned long long)(masterSeed >> 32),
                 (unsigned long long)(masterSeed & 0xffffffff),
                 view == 0 ? "MAZO ROGUE" : view == 1 ? "TERRENO fBm" :
                 view == 2 ? "BIOMAS" :
                 view == 3 ? (wfcOk ? "WFC" : "WFC (contradiccion)") :
                 "CUEVAS CA",
                 octaves),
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
