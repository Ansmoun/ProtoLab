// demo.c — demo de IA (11): "la caceria".
// Una manada de presas que erra (wander) y HUYE del depredador cuando lo
// tiene a tiro de panico; un depredador que PERSIGUE el punto que mueve el
// jugador. Personalidades = tablas de parametros sobre el MISMO nucleo
// (Pacman: 4 fantasmas, 1 codigo).
//   WASD   mover el punto de caza del depredador
//   ESPACIO activar/apagar la amenaza de las presas (el jugador ES la amenaza)
//   E       activar/apagar la separacion local entre presas (no se amontonan)
//   R       activar/apagar la alarma propagada (el panico se contagia)
//   G       activar/apagar la manada: lider + seguidores (mismo nucleo,
//           distintos roles = composicion de instintos, sin codigo nuevo)
//   F2/F3/F4 escalones de calidad 0-3 (presupuesto visible)
// El demo SE MIDE con Telemetria (14) por su API publica.

#include "rl_ai.h"
#include "rl_ai_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "ai v0.4.0"

static RL_AI_AgentCfg preyCfg(float x, float y) {
    RL_AI_AgentCfg c;
    memset(&c, 0, sizeof c);
    c.pos[0] = x; c.pos[1] = y;
    c.maxSpeed = 90.0f; c.turnRate = 4.0f; c.arriveRadius = 4.0f;
    c.seeRange = 260.0f; c.seeFovDeg = 180.0f; c.panicRange = 130.0f;
    c.wanderAmp = 0.6f; c.wanderFreq = 0.5f;
    c.fleeEnabled = true; c.wanderEnabled = true;
    c.plane = RL_AI_PLANE_2D;
    return c;
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/ai_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RL_AI_Init(20261215u);
    RL_AI_SetQuality(3);

    float hunt[3] = { 300, 260, 0 };

    // presas: personalidad "cobarde" (panico corto, erran sin rumbo)
    for (int i = 0; i < 9; i++) {
        RL_AI_AgentCfg c = preyCfg(150 + (i % 3) * 90.0f, 120 + (i / 3) * 110.0f);
        RL_AI_AddAgent(&c);
    }
    // depredador: personalidad "cazador" (persigue el punto de caza)
    RL_AI_AgentCfg hunter;
    memset(&hunter, 0, sizeof hunter);
    hunter.pos[0] = 700; hunter.pos[1] = 420;
    hunter.maxSpeed = 120.0f; hunter.turnRate = 3.0f; hunter.arriveRadius = 12.0f;
    hunter.seeRange = 2000.0f; hunter.seeFovDeg = 180.0f;
    hunter.seekEnabled = true;
    int idHunter = RL_AI_AddAgent(&hunter);
    RL_AI_SetTarget(idHunter, hunt);

    RLT_Init(16.6);
    RLT_Budget("ai_tick", 0.05f);

    InitWindow(960, 540, "ProtoLab ai — " DEMO_VERSION " (la caceria)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);

    long frame = 0;
    bool threatOn = true;
    bool sepOn = false;
    bool alarmOn = false;
    bool packOn = false, packApplied = false;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--pack")) packOn = true;
    double packT = 0.0;
    int preyIds[9];
    for (int i = 0; i < 9; i++) preyIds[i] = i;
    RL_AI_DrawCfg dc = RL_AI_DrawCfgDefault();
    dc.size = 9.0f;
    dc.drawCone = true;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();
        float dt = shot ? 1.0f / 60.0f : GetFrameTime();
        packT += dt;

        float sp = 220.0f * dt;
        if (IsKeyDown(KEY_W)) hunt[1] -= sp;
        if (IsKeyDown(KEY_S)) hunt[1] += sp;
        if (IsKeyDown(KEY_A)) hunt[0] -= sp;
        if (IsKeyDown(KEY_D)) hunt[0] += sp;
        if (IsKeyPressed(KEY_SPACE)) threatOn = !threatOn;
        if (IsKeyPressed(KEY_F2)) RL_AI_SetQuality(0);
        if (IsKeyPressed(KEY_F3)) RL_AI_SetQuality(2);
        if (IsKeyPressed(KEY_F4)) RL_AI_SetQuality(3);
        if (IsKeyPressed(KEY_E)) sepOn = !sepOn;
        if (IsKeyPressed(KEY_R)) alarmOn = !alarmOn;
        if (IsKeyPressed(KEY_G)) packOn = !packOn;
        if (packOn != packApplied) {
            for (int i = 0; i < 9; i++) {
                RL_AI_AgentCfg rc = preyCfg(0, 0);
                rc.seekEnabled = packOn;
                if (packOn) rc.seeRange = 2000.0f;
                RL_AI_SetParams(i, &rc);
            }
            packApplied = packOn;
        }
        if (packOn) {
            float lead[3] = { 480 + cosf(packT * 0.5f) * 300.0f,
                              270 + sinf(packT * 0.5f) * 160.0f, 0 };
            RL_AI_SetTarget(0, lead);
            const float *lp = RL_AI_GetPos(0);
            for (int i = 1; i < 9; i++) RL_AI_SetTarget(i, lp);
        }
        if (sepOn)
            for (int i = 0; i < 9; i++)
                RL_AI_Separate(preyIds[i], preyIds, 9, 42.0f, 0.6f);
        if (alarmOn && threatOn)
            for (int i = 0; i < 9; i++)
                if (RL_AI_GetState(i) == RL_AI_FLEE)
                    RL_AI_SetAlarm(i, preyIds, 9, 160.0f, 1.5f);
        RL_AI_SetTarget(idHunter, hunt);
        for (int i = 0; i < RL_AI_AgentCount() - 1; i++)
            RL_AI_SetThreat(i, RL_AI_GetPos(idHunter)),
            RL_AI_SetThreatActive(i, threatOn);

        RLT_FrameBegin();
        { RLT_SCOPE(z, "ai_tick");
            RL_AI_Tick(dt);
        RLT_ENDZ(z); }

        RLT_Begin("render");
        ClearBackground((Color){ 14, 13, 18, 255 });
            // el corral
            DrawRectangleLinesEx((Rectangle){ 40, 40, 880, 460 }, 2.0f,
                                 (Color){ 60, 60, 70, 255 });
            // el punto de caza
            DrawCircleLines((int)hunt[0], (int)hunt[1], 10,
                            (Color){ 240, 240, 240, 160 });
            RL_AI_DrawAll2D(&dc);
            if (packOn) {
                const float *lp = RL_AI_GetPos(0);
                DrawCircleLines((int)lp[0], (int)lp[1], 16,
                                (Color){ 255, 220, 120, 255 });
            }

        DrawText(TextFormat("agentes: %d calidad: %d amenaza: %s separacion: %s alarma: %s manada: %s",
                            RL_AI_AgentCount(), 3, threatOn ? "ON" : "OFF",
                            sepOn ? "ON" : "OFF", alarmOn ? "ON" : "OFF",
                            packOn ? "ON" : "OFF"),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("WASD caza ESPACIO amenaza E separacion R alarma G manada F2-F4 calidad",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("ai_agentes", (double)RL_AI_AgentCount());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RL_AI_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
