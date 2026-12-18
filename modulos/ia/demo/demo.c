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
//   --goap   pase F0 v0.5.0: el cazador PLANIFICA con GOAP (BUSCAR ->
//            PERSEGUIR sobre mascaras de hechos) y sigue waypoints de un
//            A* real de gnav; las rutas se dibujan en verde
// El demo SE MIDE con Telemetria (14) por su API publica.

#include "rlia.h"
#include "rlia_raylib.h"
#include "../../gnav/src/gnav.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "ia v0.5.0"

static RLIA_AgentCfg preyCfg(float x, float y) {
    RLIA_AgentCfg c;
    memset(&c, 0, sizeof c);
    c.pos[0] = x; c.pos[1] = y;
    c.maxSpeed = 90.0f; c.turnRate = 4.0f; c.arriveRadius = 4.0f;
    c.seeRange = 260.0f; c.seeFovDeg = 180.0f; c.panicRange = 130.0f;
    c.wanderAmp = 0.6f; c.wanderFreq = 0.5f;
    c.fleeEnabled = true; c.wanderEnabled = true;
    c.plane = RLIA_PLANE_2D;
    return c;
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240, goapOn = 0;
    const char *shotPath = "/tmp/ia_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--goap")) goapOn = 1;
    }

    RLIA_Init(20261215u);
    RLIA_SetQuality(3);

    float hunt[3] = { 300, 260, 0 };

    // presas: personalidad "cobarde" (panico corto, erran sin rumbo)
    for (int i = 0; i < 9; i++) {
        RLIA_AgentCfg c = preyCfg(150 + (i % 3) * 90.0f, 120 + (i / 3) * 110.0f);
        RLIA_AddAgent(&c);
    }
    // depredador: personalidad "cazador" (persigue el punto de caza)
    RLIA_AgentCfg hunter;
    memset(&hunter, 0, sizeof hunter);
    hunter.pos[0] = 700; hunter.pos[1] = 420;
    hunter.maxSpeed = 120.0f; hunter.turnRate = 3.0f; hunter.arriveRadius = 12.0f;
    hunter.seeRange = 2000.0f; hunter.seeFovDeg = 180.0f;
    hunter.seekEnabled = true;
    int idHunter = RLIA_AddAgent(&hunter);
    RLIA_SetTarget(idHunter, hunt);

    // --- pase F0 v0.5.0 (--goap): GOAP + waypoints de gnav ------------
    // acciones como dato: BUSCAR localiza, PERSEGUIR caza
    if (goapOn) {
        RLIA_GoapDefine(0, 0,       1u << 0, 2);   /* BUSCAR    */
        RLIA_GoapDefine(1, 1u << 0, 1u << 1, 3);   /* PERSEGUIR */
    }
    // grid gnav 48x27 de 20 px (el mundo de la demo), obstaculos fijos
    enum { GW = 48, GH = 27, CS = 20 };
    static unsigned char solid[GW * GH];
    static GNavGrid gnav;
    static int16_t gnav_ws[GNAV_WORK_BYTES(GW, GH) / sizeof(int16_t)];
    int16_t route[RLIA_MAX_WAYPOINTS * 2];
    int routeN = 0, routeI = 0;
    uint32_t facts = 0;
    RLIA_GoapStep plan[RLIA_GOAP_MAX_DEPTH];
    int planN = 0, planI = 0;
    if (goapOn) {
        for (int gy = 0; gy < GH; gy++)
            for (int gx = 0; gx < GW; gx++)
                solid[gy * GW + gx] =
                    ((gx > 8 && gx < 12 && gy > 3 && gy < 14) ||
                     (gx > 20 && gx < 26 && gy > 10 && gy < 18) ||
                     (gx > 34 && gx < 39 && gy > 5 && gy < 16) ||
                     (gx > 14 && gx < 33 && gy > 21 && gy < 25)) ? 1 : 0;
        GNAV_Init(&gnav, GW, GH, solid, gnav_ws);
        // el cazador nace en la esquina inferior derecha (cell 45,24)
        routeN = 0;
    }

    RLT_Init(16.6);
    RLT_Budget("ia_tick", 0.05f);

    InitWindow(960, 540, "ProtoLab ia — " DEMO_VERSION " (la caceria)");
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
    RLIA_DrawCfg dc = RLIA_DrawCfgDefault();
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
        if (IsKeyPressed(KEY_F2)) RLIA_SetQuality(0);
        if (IsKeyPressed(KEY_F3)) RLIA_SetQuality(2);
        if (IsKeyPressed(KEY_F4)) RLIA_SetQuality(3);
        if (IsKeyPressed(KEY_E)) sepOn = !sepOn;
        if (IsKeyPressed(KEY_R)) alarmOn = !alarmOn;
        if (IsKeyPressed(KEY_G)) packOn = !packOn;
        if (packOn != packApplied) {
            for (int i = 0; i < 9; i++) {
                RLIA_AgentCfg rc = preyCfg(0, 0);
                rc.seekEnabled = packOn;
                if (packOn) rc.seeRange = 2000.0f;
                RLIA_SetParams(i, &rc);
            }
            packApplied = packOn;
        }
        if (packOn) {
            float lead[3] = { 480 + cosf(packT * 0.5f) * 300.0f,
                              270 + sinf(packT * 0.5f) * 160.0f, 0 };
            RLIA_SetTarget(0, lead);
            const float *lp = RLIA_GetPos(0);
            for (int i = 1; i < 9; i++) RLIA_SetTarget(i, lp);
        }
        if (sepOn)
            for (int i = 0; i < 9; i++)
                RLIA_Separate(preyIds[i], preyIds, 9, 42.0f, 0.6f);
        if (alarmOn && threatOn)
            for (int i = 0; i < 9; i++)
                if (RLIA_GetState(i) == RLIA_FLEE)
                    RLIA_SetAlarm(i, preyIds, 9, 160.0f, 1.5f);
        RLIA_SetTarget(idHunter, hunt);
        for (int i = 0; i < RLIA_AgentCount() - 1; i++)
            RLIA_SetThreat(i, RLIA_GetPos(idHunter)),
            RLIA_SetThreatActive(i, threatOn);

        // --- goap: plan de hechos + ruta gnav del paso BUSCAR ----------
        if (goapOn) {
            if (planN == 0 || planI >= planN) {
                planN = RLIA_GoapPlan(facts, 1u << 1, plan, RLIA_GOAP_MAX_DEPTH);
                planI = 0;
            }
            if (planN > 0 && planI < planN &&
                plan[planI].slot == 0 && routeN == 0) {
                /* BUSCAR: A* real de gnav hacia una esquina del corral */
                int hx = (int)(RLIA_GetPos(idHunter)[0] / CS);
                int hy = (int)(RLIA_GetPos(idHunter)[1] / CS);
                int tx = 3 + (int)((frame / 240) % 3) * 18;
                int ty = 3 + (int)((frame / 240) % 2) * 18;
                int rn = 0;
                if (GNAV_Path(&gnav, hx, hy, tx, ty, 1, route,
                              RLIA_MAX_WAYPOINTS, &rn) == GNAV_OK) {
                    /* waypoints de celda a mundo (centro de celda) */
                    for (int k = 0; k < rn; k++) {
                        route[k * 2] = route[k * 2] * CS + CS / 2;
                        route[k * 2 + 1] = route[k * 2 + 1] * CS + CS / 2;
                    }
                    routeN = rn; routeI = 0;
                    RLIA_SetPath(idHunter, route, routeN, 14.0f);
                }
            }
            if (routeN > 0 && RLIA_PathLeft(idHunter) == -1) {
                /* ruta terminada: hecho "localizado" y paso siguiente */
                facts |= plan[planI].post;
                planI++;
                routeN = 0;
            }
        }

        RLT_FrameBegin();
        { RLT_SCOPE(z, "ia_tick");
            RLIA_Tick(dt);
        RLT_ENDZ(z); }

        RLT_Begin("render");
        ClearBackground((Color){ 14, 13, 18, 255 });
            // el corral
            DrawRectangleLinesEx((Rectangle){ 40, 40, 880, 460 }, 2.0f,
                                 (Color){ 60, 60, 70, 255 });
            // el punto de caza
            DrawCircleLines((int)hunt[0], (int)hunt[1], 10,
                            (Color){ 240, 240, 240, 160 });
            RLIA_DrawAll2D(&dc);
            if (goapOn && routeN > 0) {
                /* ruta gnav en verde: celdas restantes del camino */
                routeI = routeN - RLIA_PathLeft(idHunter);
                if (routeI < 0) routeI = 0;
                for (int k = routeI; k < routeN; k++)
                    DrawCircle((int)route[k * 2], (int)route[k * 2 + 1], 3,
                               (Color){ 90, 220, 120, 255 });
            }
            if (packOn) {
                const float *lp = RLIA_GetPos(0);
                DrawCircleLines((int)lp[0], (int)lp[1], 16,
                                (Color){ 255, 220, 120, 255 });
            }

        DrawText(TextFormat("agentes: %d calidad: %d amenaza: %s separacion: %s alarma: %s manada: %s",
                            RLIA_AgentCount(), 3, threatOn ? "ON" : "OFF",
                            sepOn ? "ON" : "OFF", alarmOn ? "ON" : "OFF",
                            packOn ? "ON" : "OFF"),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("WASD caza ESPACIO amenaza E separacion R alarma G manada F2-F4 calidad",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        if (goapOn)
            DrawText(TextFormat("v0.5.0 GOAP: hechos=%u paso=%d/%d ruta gnav: %d waypoints",
                                (unsigned)facts, planI + 1, planN > 0 ? planN : 0,
                                RLIA_PathLeft(idHunter)),
                     12, 56, 16, (Color){ 150, 220, 170, 255 });
        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("ia_agentes", (double)RLIA_AgentCount());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLIA_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
