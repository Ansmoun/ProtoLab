#include "raylib.h"
#include "raymath.h"

#include "fps_core.h"
#include "fps_procedural.h"
#include "garena_raylib.h"
#include "gvfx.h"
#include "gprofile.h"
#include "rla_synth.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FpsProcedural procedural;
static FpsMap map;
static FpsPlayer player;
static FpsInput input;
static FpsCombat combat;
static FpsTargetSet range;
static FpsStats stats;
static GARaylibRenderer renderer;
static Camera3D camera;
static int frame_number;
static int shot_frames;
static int orbit;
static int primitives;
static const char* shot_path;
static GVFx effects;
static int profile_update_zone, profile_draw_zone;
static RLA_SynthClip shot_clip;
static Sound shot_sound;
static bool shot_sound_ready;
static bool fire_previous;

static uint64_t profile_clock(void)
{
    return (uint64_t)(GetTime() * 1000000000.0);
}

static void setup_effects(void)
{
    (void)GV_Init(&effects);
    (void)GPR_Init();
    GPR_SetClock(profile_clock);
    profile_update_zone = GPR_Zone("fps.update");
    profile_draw_zone = GPR_Zone("fps.draw");
}

static void setup_audio(void)
{
    if (shot_frames) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    if (RLA_SynthNoise(&shot_clip, 0.12f, 0.35f, 0x46415321u) != 0) return;
    Wave wave = { 0 };
    wave.frameCount = shot_clip.count;
    wave.sampleRate = shot_clip.sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = shot_clip.pcm;
    shot_sound = LoadSoundFromWave(wave);
    shot_sound_ready = IsSoundValid(shot_sound);
}

static void setup_world(void)
{
    fps_player_init(&player, 0.0f, 24.0f);
    player.y = GARENA_MapHeight(&procedural.map, player.x, player.z);
    player.yaw = 0.0f;
    player.pitch = 0.0f;
    fps_weapons_init(&combat);
    combat.actual = FPS_W_RIFLE;
    fps_stats_init(&stats);
    memset(&range, 0, sizeof range);
    range.count = 4;
    range.targets[0] = (FpsTarget){ 0.0f, 0.9f, 12.0f, 0.35f, 0.9f, 0.35f, 100, true };
    range.targets[1] = (FpsTarget){ -16.0f, 0.9f, 0.0f, 0.35f, 0.9f, 0.35f, 100, true };
    range.targets[2] = (FpsTarget){ 16.0f, 0.9f, -4.0f, 0.35f, 0.9f, 0.35f, 100, true };
    range.targets[3] = (FpsTarget){ 0.0f, 0.9f, -16.0f, 0.35f, 0.9f, 0.35f, 100, true };
    for (int i = 0; i < range.count; i++) {
        range.targets[i].y = GARENA_MapHeight(&procedural.map, range.targets[i].x,
                                         range.targets[i].z) + range.targets[i].hy;
    }
    (void)fps_procedural_spawn(&procedural, &range);
}

static void update_world(float dt)
{
    GPR_BeginFrame();
    GPR_ZoneBegin(profile_update_zone);
    memset(&input, 0, sizeof input);
    if (!shot_frames) {
        input.move_x = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
        input.move_z = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
        input.jump = IsKeyPressed(KEY_SPACE);
        input.sprint = IsKeyDown(KEY_LEFT_SHIFT);
        input.crouch = IsKeyDown(KEY_LEFT_CONTROL);
        input.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        input.ads = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
        input.reload = IsKeyPressed(KEY_R);
        input.lean = IsKeyDown(KEY_E) - IsKeyDown(KEY_Q);
        Vector2 mouse = GetMouseDelta();
        input.mdx = mouse.x;
        input.mdy = mouse.y;
    }
    fps_player_update(&player, &map, &input, &stats, dt);
    FpsHitEvent hit = fps_combat_update(&combat, &player, &map, &range, &stats, &input, dt);
    if (hit.impact) {
        (void)GV_Flash(&effects, hit.point, 0.35f, 0xffd070ffu, 0.12f);
        (void)GV_Decal(&effects, hit.point, hit.normal, 0.12f, 0x303030ffu, 2.0f);
    }
    if (input.fire && !fire_previous && shot_sound_ready) PlaySound(shot_sound);
    fire_previous = input.fire;
    (void)GV_Tick(&effects, dt);
    range.targets[0].x = sinf((float)frame_number * 0.025f) * 3.0f;
    range.targets[0].z = 12.0f + cosf((float)frame_number * 0.017f) * 1.5f;
    range.targets[0].y = GARENA_MapHeight(&procedural.map, range.targets[0].x,
                                     range.targets[0].z) + range.targets[0].hy;
    fps_procedural_sync(&procedural, &range, &player, dt);
    frame_number++;
    GPR_ZoneEnd();
}

static void update_camera(void)
{
    float cp = cosf(player.pitch);
    Vector3 eye = { player.x, player.y + player.eye, player.z };
    camera.position = eye;
    camera.target = (Vector3){ eye.x - sinf(player.yaw) * cp,
                               eye.y + sinf(player.pitch),
                               eye.z - cosf(player.yaw) * cp };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 75.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    if (orbit) {
        camera.position = (Vector3){ 20.0f, 15.0f, 30.0f };
        camera.target = (Vector3){ 0.0f, 1.0f, 0.0f };
        camera.fovy = 60.0f;
    }
}

static void draw_world(void)
{
    GPR_ZoneBegin(profile_draw_zone);
    update_camera();
    BeginDrawing();
    ClearBackground((Color){ 100, 125, 150, 255 });
    BeginMode3D(camera);
    GARaylibDrawMap(&renderer, &procedural.map);
    for (int i = 0; i < procedural.actor_count; i++) {
        if (primitives) GARaylibDrawEntityPrimitives(&procedural.world, procedural.actors[i]);
        else GARaylibDrawEntity(&renderer, &procedural.world, procedural.actors[i]);
    }
    if (!orbit) {
        if (primitives) GARaylibDrawEntityPrimitives(&procedural.world, procedural.view_weapon);
        else GARaylibDrawEntity(&renderer, &procedural.world, procedural.view_weapon);
    }
    GVView view;
    GV_View(&effects, &view);
    for (uint32_t i = 0; i < view.nFlashes; i++) {
        const GVFlashView* flash = &view.flashes[i];
        Color color = GARaylibColor(flash->color);
        color.a = (unsigned char)(255.0f * flash->intensity);
        DrawSphere((Vector3){ flash->pos[0], flash->pos[1], flash->pos[2] },
                   flash->radius * (1.0f + (1.0f - flash->intensity)), color);
    }
    for (uint32_t i = 0; i < view.nDecals; i++) {
        const GVDecalView* decal = &view.decals[i];
        Color color = GARaylibColor(decal->color);
        color.a = (unsigned char)(255.0f * decal->alpha);
        DrawCube((Vector3){ decal->pos[0], decal->pos[1], decal->pos[2] },
                 decal->size, 0.02f, decal->size, color);
    }
    EndMode3D();
    DrawText("PROTOFPS PROCEDURAL - garena + raylib", 18, 16, 22, RAYWHITE);
    DrawText("WASD mover  RATON mirar  CLIC fuego  DER ADS  R recargar", 18, 46, 16, LIGHTGRAY);
    if (orbit) DrawText("VISTA ORBITAL 3D", 18, 72, 18, YELLOW);
    if (!shot_frames) DrawFPS(GetScreenWidth() - 82, 16);
    EndDrawing();
    GPR_ZoneEnd();
    GPR_EndFrame();
}

int main(void)
{
    int width = 1280, height = 800;
    const char* window = getenv("FPS_WIN");
    if (window) (void)sscanf(window, "%dx%d", &width, &height);
    const char* shot = getenv("FPS_SHOT");
    char path[512] = { 0 };
    if (shot) {
        shot_frames = 120;
        if (sscanf(shot, "%511[^:]:%d", path, &shot_frames) != 2) shot_frames = 120;
        shot_path = path;
    }
    const char* orbit_env = getenv("FPS_ORBIT");
    const char* primitive_env = getenv("FPS_PRIMITIVES");
    orbit = orbit_env != NULL;
    primitives = primitive_env != NULL;

    SetTraceLogLevel(LOG_WARNING);
    InitWindow(width, height, "ProtoLab FPS procedural 3D");
    SetTargetFPS(60);
    if (GARaylibInit(&renderer) != 0 || fps_procedural_init(&procedural) != 0 ||
        fps_procedural_map_to_fps(&procedural.map, &map) != 0) {
        CloseWindow();
        return 1;
    }
    setup_world();
    setup_effects();
    setup_audio();
    if (shot_frames) DisableCursor();

    while (!WindowShouldClose()) {
        update_world(1.0f / 60.0f);
        draw_world();
        if (shot_frames && frame_number >= shot_frames) {
            TakeScreenshot(shot_path);
            break;
        }
        if (shot_frames) continue;
        if (IsKeyPressed(KEY_ESCAPE)) break;
    }

    fps_procedural_shutdown(&procedural);
    GARaylibShutdown(&renderer);
    if (shot_sound_ready) UnloadSound(shot_sound);
    if (!shot_frames && IsAudioDeviceReady()) CloseAudioDevice();
    char report[2048];
    int report_size = GPR_Dump(report, (int)sizeof report);
    if (report_size > 0) {
        if (report_size >= (int)sizeof report) report_size = (int)sizeof report - 1;
        (void)fwrite(report, 1, (size_t)report_size, stdout);
    }
    GPR_Shutdown();
    CloseWindow();
    if (shot_frames) printf("fps procedural captura: %s\n", shot_path);
    return 0;
}
