/* f3_probe.c — evidencia F3 del MANIFIESTO-PARIDAD: "NPC persigue
 * evitando muros (A* sobre grid)". Composición SOLO por APIs públicas:
 * GNAV (A* en grid) planifica, RL_AI (FSM SEEK) persigue por waypoints.
 * Determinista: misma entrada → misma traza ×2 (memcmp). Headless. */
#include "../../modules/ai/src/rl_ai.h"
#include "../../modules/gnav/src/gnav.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define W 32
#define H 32

static unsigned char solid[W * H];
static int16_t work[GNAV_WORK_BYTES(W, H) / sizeof(int16_t)];

int main(int argc, char **argv)
{
    int dump = argc > 1 && !strcmp(argv[1], "--dump");
    FILE *tr = dump ? fopen(argv[2], "wb") : NULL;

    /* muro vertical con hueco abajo (el NPC rodea, no atraviesa) */
    memset(solid, 0, sizeof solid);
    for (int y = 0; y < 24; y++) solid[y * W + 16] = 1;

    /* ---- plan A*: (4,4) -> (27,27) rodeando el muro ---- */
    GNavGrid g;
    GNAV_Init(&g, W, H, solid, work);
    int16_t path[256];
    int n = 0;
    GNavResult r = GNAV_Path(&g, 4, 4, 27, 27, 1, path, 256, &n);
    if (r != GNAV_OK) { printf("F3 FALLO: A* rc=%d\n", (int)r); return 1; }

    /* el camino NO pisa muro ( waypoints intermedios ) */
    for (int i = 0; i < n; i++) {
        int x = path[i * 2], y = path[i * 2 + 1];
        if (solid[y * W + x]) { printf("F3 FALLO: waypoint (%d,%d) en muro\n", x, y); return 1; }
    }

    /* ---- NPC: FSM SEEK de RL_AI persigue los waypoints ---- */
    RL_AI_Init(42u);
    RL_AI_AgentCfg cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.pos[0] = 4.0f; cfg.pos[1] = 4.0f;
    cfg.maxSpeed = 6.0f; cfg.turnRate = 8.0f; cfg.arriveRadius = 0.4f;
    cfg.seeRange = 64.0f; cfg.seeFovDeg = 180.0f; cfg.panicRange = 0.0f;
    cfg.seekEnabled = true; cfg.plane = RL_AI_PLANE_2D;
    int npc = RL_AI_AddAgent(&cfg);
    if (npc < 0) { printf("F3 FALLO: sin agente\n"); return 1; }

    const float DT = 1.0f / 60.0f;         /* paso fijo */
    int wp = 0;
    for (int tick = 0; tick < 60 * 60; tick++) {   /* tope 60 s simulados */
        float tgt[3] = { (float)path[wp * 2], (float)path[wp * 2 + 1], 0.0f };
        RL_AI_SetTarget(npc, tgt);
        RL_AI_Tick(DT);
        const float *p = RL_AI_GetPos(npc);
        RL_AI_State st = RL_AI_GetState(npc);
        if (tr) { float rec[3] = { p[0], p[1], (float)st };
                  fwrite(rec, sizeof rec, 1, tr); }
        float dx = tgt[0] - p[0], dy = tgt[1] - p[1];
        if (sqrtf(dx * dx + dy * dy) < 0.5f && wp < n - 1) wp++;
        if (wp == n - 1) {
            dx = (float)path[n * 2 - 2] - p[0];
            dy = (float)path[n * 2 - 1] - p[1];
            if (sqrtf(dx * dx + dy * dy) < 0.6f) break;
        }
    }

    /* ---- verificación: llegó al destino persiguiendo (SEEK activo) ---- */
    const float *p = RL_AI_GetPos(npc);
    float dx = (float)path[n * 2 - 2] - p[0];
    float dy = (float)path[n * 2 - 1] - p[1];
    float dist = sqrtf(dx * dx + dy * dy);
    int ok = dist < 1.0f && RL_AI_GetState(npc) == RL_AI_SEEK;
    printf("F3 %s: NPC en (%.2f,%.2f), destino (%d,%d), dist %.3f, estado %s, %d waypoints A*\n",
           ok ? "OK" : "FALLO", p[0], p[1], path[n * 2 - 2], path[n * 2 - 1],
           dist, RL_AI_StateName(npc), n);
    if (tr) fclose(tr);
    return ok ? 0 : 1;
}
