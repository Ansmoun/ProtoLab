// demo.c — "el laberinto sonoro": demo de Audio (modulo 16).
//
// Escena 2D: el OYENTE es el jugador (flechas/WASD). Los emisores (ping y
// paso) suenan en posiciones del mundo y el nucleo decide gain/pan; el
// backend (RLAB) aplica. Fisica ligera del NPC orbitando para oir el
// desplazamiento del pan.
//   FLECHAS/WASD  mover el oyente          SPACE  ping SFX en el oyente
//   F1  telemetria (modulo 14, por API)    F2  NPC orbital ON/OFF
//   M   mute del bus SFX                   +/-  volumen master
// Musica OPCIONAL: si existen assets/trackN.wav suena la playlist del
// nucleo; si no, el demo sigue en SFX (limite honesto: sin assets no hay
// musica, no hay fallo).
//
// Composicion por capas: este demo SE MIDE con el modulo Telemetria (14)
// llamando a su API publica (dependencia declarada en el README del modulo).

#include "rla.h"
#include "rla_raylib.h"
#include "rlt.h"          // Telemetria (14) por API publica (dependencia declarada)
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define DEMO_VERSION "audio v0.2.0"
#define NPC_V 7

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/audio_demo.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLA_Init(16);
    RLA_SetSpatial(320.0f, RLA_ROLL_LINEAR, 0.03f);   // mundo de 640 px de lado a lado
    RLA_SetBusVolume(RLA_BUS_MUSIC, 0.5f);
    RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.6f, 0.3f, 1.2f);
    // v0.4 (pase F0): musica dinamica por capas + low-pass por distancia
    RLA_SetLayers(2);                      // capa 0 calma, capa 1 tension
    RLA_SetDistanceFilter(1);

    RLT_Init(16.6);
    RLT_Budget("audio_mix", 1.0);

    InitWindow(640, 480, "ProtoLab audio — " DEMO_VERSION " (el laberinto sonoro)");
    SetTargetFPS(60);
    InitAudioDevice();
    RLTO_SetQuality(shot ? 0 : 2);
    RLTO_SetScale(4.0f);

    float px = 320.0f, py = 240.0f;
    int npcOn = 1, pingWave = 0, sfxMuted = 0;
    Sound ping[2] = { 0 }, step = { 0 };
    if (FileExists("assets/ping_a.wav")) ping[0] = LoadSound("assets/ping_a.wav");
    if (FileExists("assets/ping_b.wav")) ping[1] = LoadSound("assets/ping_b.wav");
    if (FileExists("assets/paso.wav"))   step = LoadSound("assets/paso.wav");

    int pingVoice = -1, npcVoice = -1;
    int musVoice = -1;
    Music mus = { 0 };
    if (FileExists("assets/track0.wav")) {
        const char *tracks[3] = { "track0", "track1", "track2" };
        RLA_SetPlaylist(tracks, 3);
        char path[128];
        snprintf(path, sizeof path, "assets/%s.wav", tracks[RLA_CurrentTrack()]);
        mus = LoadMusicStream(path);
        if (IsMusicValid(mus)) {
            musVoice = RLA_Play(RLA_BUS_MUSIC, 1, 0, 1.0f);
            PlayMusicStream(mus);
        }
    }

    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();
        if (IsKeyPressed(KEY_F2)) npcOn = !npcOn;
        if (IsKeyPressed(KEY_M)) { sfxMuted = !sfxMuted; RLA_BusMute(RLA_BUS_SFX, sfxMuted); }
        if (IsKeyDown(KEY_KP_ADD) || IsKeyDown(KEY_EQUAL)) RLA_SetBusVolume(RLA_BUS_MASTER, RLA_GetBusVolume(RLA_BUS_MASTER) + 0.01f);
        if (IsKeyDown(KEY_KP_SUBTRACT) || IsKeyDown(KEY_MINUS)) RLA_SetBusVolume(RLA_BUS_MASTER, RLA_GetBusVolume(RLA_BUS_MASTER) - 0.01f);

        RLT_FrameBegin();
        { RLT_SCOPE(z, "input");
            float sp = 180.0f * GetFrameTime();
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) px += sp;
            if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) px -= sp;
            if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) py += sp;
            if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) py -= sp;
            if (px < 10.0f) px = 10.0f;
            if (px > 630.0f) px = 630.0f;
            if (py < 10.0f) py = 10.0f;
            if (py > 470.0f) py = 470.0f;
        RLT_ENDZ(z); }

        RLT_Begin("audio_mix");
        RLA_SetListener(px, py, 0, RLA_DIM_2D);

        if (IsKeyPressed(KEY_SPACE)) {
            int w = pingWave = 1 - pingWave;
            if (IsSoundValid(ping[w])) {
                pingVoice = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 0.9f, px, py, 0);
                RLAB_Bind(pingVoice, ping[w]);
                RLAB_Play(pingVoice);
            }
        }
        if (npcOn) {
            double t = (double)frame * 0.02;
            float nx = 320.0f + 220.0f * (float)cos(t);
            float ny = 240.0f + 160.0f * (float)sin(t * 1.3);
            if (npcVoice < 0 || !RLA_VoiceAlive(npcVoice)) {
                npcVoice = RLA_PlayAt(RLA_BUS_AMBIENT, 3, 1, 0.7f, nx, ny, 0);
                if (npcVoice >= 0 && IsSoundValid(step)) { RLAB_Bind(npcVoice, step); }
            } else {
                RLA_SetVoicePos(npcVoice, nx, ny, 0);
            }
            // v0.4: la tension de la capa 1 sigue a la cercania del NPC
            {
                float dnc = (nx - px) * (nx - px) + (ny - py) * (ny - py);
                float cerca = 1.0f - (dnc > 320.0f * 320.0f ? 320.0f * 320.0f : dnc) / (320.0f * 320.0f);
                RLA_SetLayerWeight(1, cerca);
                RLA_SetLayerWeight(0, 1.0f - cerca * 0.5f);
            }
        } else if (npcVoice >= 0) {
            RLA_Stop(npcVoice);
            npcVoice = -1;
        }

        RLA_Tick(GetFrameTime());
        RLAB_Apply(pingVoice);
        RLAB_Apply(npcVoice);
        if (musVoice >= 0 && IsMusicValid(mus)) {
            UpdateMusicStream(mus);
            RLA_Eff e;
            if (RLA_GetEffective(musVoice, &e)) {
                SetMusicVolume(mus, e.gain);
                SetMusicPan(mus, (e.pan + 1.0f) * 0.5f);
            }
        }
        RLT_End();

        RLT_Begin("render");
        BeginDrawing();
            ClearBackground((Color){ 18, 20, 28, 255 });
            // rejilla del mundo
            for (int gx = 0; gx <= 640; gx += 40) DrawLine(gx, 0, gx, 480, (Color){ 40, 44, 58, 255 });
            for (int gy = 0; gy <= 480; gy += 40) DrawLine(0, gy, 640, gy, (Color){ 40, 44, 58, 255 });
            // oyente (jugador) y su eje "derecha"
            DrawCircle((int)px, (int)py, 9, (Color){ 120, 255, 140, 255 });
            DrawLine((int)px, (int)py, (int)(px + 26), (int)py, (Color){ 120, 255, 140, 160 });
            // emisores con su ganancia efectiva como anillo
            if (RLA_VoiceAlive(npcVoice)) {
                RLA_Eff e;
                RLA_GetEffective(npcVoice, &e);
                double t = (double)frame * 0.02;
                int nx = (int)(320.0f + 220.0f * (float)cos(t));
                int ny = (int)(240.0f + 160.0f * (float)sin(t * 1.3));
                DrawCircle(nx, ny, 7, (Color){ 90, 200, 255, 255 });
                DrawCircleLines(nx, ny, 7 + 18.0f * e.gain, (Color){ 90, 200, 255, 140 });
            }
            if (pingVoice >= 0 && RLA_VoiceAlive(pingVoice)) {
                RLA_Eff e;
                RLA_GetEffective(pingVoice, &e);
                DrawCircleLines((int)px, (int)py, 10 + 30.0f * e.gain, (Color){ 235, 190, 90, 160 });
            }
            DrawText(DEMO_VERSION, 12, 456, 16, (Color){ 90, 110, 150, 255 });
            RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("voces", (double)(RLA_VoiceAlive(pingVoice) + RLA_VoiceAlive(npcVoice) + (musVoice >= 0)));
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLA_Shutdown();
    RLT_Shutdown();
    CloseAudioDevice();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
