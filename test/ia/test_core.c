/* test_core.c — oraculo de IA (11): determinista, con numeros.
 * EJECUTAR FUERA DE raylib (headless). Compilar con -lm.
 */
#define _POSIX_C_SOURCE 199309L
#include "../../modulos/ia/src/rlia.h"
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <string.h>

#ifndef RLIA_PI
#define RLIA_PI 3.14159265358979f
#endif

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-46s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-46s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

static float dist2(const float a[3], const float b[3]) {
    float dx = a[0]-b[0], dy = a[1]-b[1];
    return sqrtf(dx*dx + dy*dy);
}

int main(void) {
    printf("== IA (11): oraculo del nucleo ==\n");

    /* ---------- 1. persecucion: alcanza y llega (arrive) ---------- */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float tgt[3] = {10, 0, 0};
        cfg.maxSpeed = 4.0f; cfg.turnRate = 8.0f; cfg.arriveRadius = 0.5f;
        cfg.seeRange = 100.0f; cfg.seeFovDeg = 180.0f;
        cfg.seekEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        CHECK(id >= 0, "add agent", "id=%d", id);
        RLIA_SetTarget(id, tgt);
        for (int i = 0; i < 600; i++) RLIA_Tick(1.0f/60.0f);
        const float *pos = RLIA_GetPos(id);
        float d = dist2(pos, tgt);
        CHECK(d <= 0.5f, "seek llega al objetivo (arrive)", "dist=%.3f <= 0.5", d);
        CHECK(RLIA_GetState(id) == RLIA_SEEK, "estado SEEK mantenido", "d=%.3f", d);
        RLIA_Shutdown();
    }

    /* ---------- 2. huida: la distancia a la amenaza crece ---------- */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float threat[3] = {2, 0, 0};
        cfg.maxSpeed = 5.0f; cfg.turnRate = 10.0f;
        cfg.panicRange = 5.0f;
        cfg.fleeEnabled = true; cfg.wanderEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetThreat(id, threat);
        RLIA_SetThreatActive(id, true);
        float d0 = dist2(RLIA_GetPos(id), threat);
        RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_FLEE, "estado FLEE dentro del panico", "d=%.2f", dist2(RLIA_GetPos(id), threat));
        for (int i = 1; i < 120; i++) RLIA_Tick(1.0f/60.0f);
        float d1 = dist2(RLIA_GetPos(id), threat);
        CHECK(d1 > d0 * 3.0f, "flee: distancia x3 tras 2 s", "d0=%.2f d1=%.2f", d0, d1);
        CHECK(RLIA_GetState(id) == RLIA_WANDER, "fuera de panico: transicion a WANDER", "d=%.2f", d1);
        RLIA_Shutdown();
    }

    /* ---------- 3. prioridad: HUIR gana a PERSEGUIR ---------------- */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float tgt[3] = {6, 0, 0}, threat[3] = {1, 0, 0};
        cfg.maxSpeed = 4.0f; cfg.turnRate = 10.0f;
        cfg.seeRange = 100.0f; cfg.seeFovDeg = 180.0f; cfg.panicRange = 3.0f;
        cfg.seekEnabled = true; cfg.fleeEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetTarget(id, tgt);
        RLIA_SetThreat(id, threat);
        RLIA_SetThreatActive(id, true);
        RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_FLEE,
              "prioridad: FLEE > SEEK con ambos en rango", "%s", RLIA_StateName(id));
        RLIA_SetThreatActive(id, false);
        RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_SEEK,
              "sin amenaza: vuelve a SEEK", "%s", RLIA_StateName(id));
        RLIA_Shutdown();
    }

    /* ---------- 4. transiciones exactas por rango ------------------ */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float threat[3] = {4, 0, 0};
        cfg.maxSpeed = 1.0f; cfg.panicRange = 5.0f;
        cfg.fleeEnabled = true; cfg.wanderEnabled = true; cfg.wanderAmp = 0.5f;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetThreat(id, threat);
        RLIA_SetThreatActive(id, true);
        RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_FLEE, "amenaza a 4 con pánico 5: FLEE", "%s", RLIA_StateName(id));
        float far[3] = {50, 0, 0};
        RLIA_SetThreat(id, far);
        RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_WANDER, "amenaza a 50: WANDER", "%s", RLIA_StateName(id));
        RLIA_Shutdown();
    }

    /* ---------- 5. giro limitado (turnRate) ------------------------ */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float tgt[3] = {0, 10, 0};  /* 90 grados a la izquierda */
        cfg.maxSpeed = 1.0f; cfg.turnRate = (float)(RLIA_PI/2.0) /* 90 deg/s */;
        cfg.seeRange = 100.0f; cfg.seeFovDeg = 180.0f; cfg.arriveRadius = 0.1f;
        cfg.seekEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetTarget(id, tgt);
        RLIA_Tick(1.0f);   /* 1 segundo exacto */
        /* tras 1 s debe haber girado EXACTAMENTE 90 grados y avanzar hacia +Y */
        const float *pos = RLIA_GetPos(id);
        CHECK(fabsf(pos[0]) < 0.01f && pos[1] > 0.9f,
              "turnRate: tras 1 s gira 90 deg exactos",
              "pos=(%.3f, %.3f)", pos[0], pos[1]);
        RLIA_Shutdown();
    }

    /* ---------- 6. wander acotado ---------------------------------- */
    {
        RLIA_Init(11);
        RLIA_AgentCfg cfg = {0};
        cfg.maxSpeed = 2.0f; cfg.wanderEnabled = true;
        cfg.wanderAmp = 0.8f; cfg.wanderFreq = 1.0f;
        int id = RLIA_AddAgent(&cfg);
        float maxD = 0;
        for (int i = 0; i < 600; i++) {
            RLIA_Tick(1.0f/60.0f);
            float d = dist2(RLIA_GetPos(id), (float[3]){0,0,0});
            if (d > maxD) maxD = d;
        }
        CHECK(maxD < 30.0f, "wander: deriva acotada", "max=%.2f < 30 en 10 s", maxD);
        CHECK(RLIA_GetState(id) == RLIA_WANDER, "estado WANDER", "%s", RLIA_StateName(id));
        RLIA_Shutdown();
    }

    /* ---------- 7. determinismo: misma semilla -> mismos datos ------ */
    {
        float snapA[8][3], snapB[8][3];
        for (int run = 0; run < 2; run++) {
            RLIA_Init(42);
            RLIA_AgentCfg cfg = {0};
            float tgt[3] = {8, 3, 0}, threat[3] = {2, 2, 0};
            cfg.maxSpeed = 3.0f; cfg.turnRate = 6.0f; cfg.arriveRadius = 0.3f;
            cfg.seeRange = 20.0f; cfg.seeFovDeg = 180.0f; cfg.panicRange = 4.0f;
            cfg.seekEnabled = true; cfg.fleeEnabled = true; cfg.wanderEnabled = true;
            int id = RLIA_AddAgent(&cfg);
            RLIA_SetTarget(id, tgt);
            RLIA_SetThreat(id, threat);
            RLIA_SetThreatActive(id, true);
            for (int i = 0; i < 240; i++) RLIA_Tick(1.0f/60.0f);
            memcpy(run == 0 ? snapA[id] : snapB[id], RLIA_GetPos(id), sizeof(snapA[0]));
            RLIA_Shutdown();
        }
        float diff = 0;
        for (int c = 0; c < 3; c++) diff += fabsf(snapA[0][c] - snapB[0][c]);
        CHECK(diff == 0.0f, "determinismo: misma semilla = misma pos",
              "diff=%.6f", diff);
    }

    /* ---------- 8. percepcion pura: cono FOV ------------------------ */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float p0[3] = {0, 0, 0};
        cfg.pos[0] = p0[0]; cfg.pos[1] = p0[1];
        cfg.maxSpeed = 1.0f; cfg.seeRange = 10.0f; cfg.seeFovDeg = 90.0f;
        int id = RLIA_AddAgent(&cfg);
        /* el agente arranca mirando +X (heading 0) */
        float frente[3] = {5, 0, 0}, lado[3] = {0, 5, 0}, lejos[3] = {20, 0, 0};
        CHECK(RLIA_CanSee(id, frente, 10.0f, 90.0f) == true,  "CanSee: de frente true", "");
        CHECK(RLIA_CanSee(id, lado,   10.0f, 90.0f) == false, "CanSee: 90 deg lateral false", "");
        CHECK(RLIA_CanSee(id, lejos,  10.0f, 90.0f) == false, "CanSee: fuera de rango false", "");
        CHECK(RLIA_CanSee(id, lado,   10.0f, 180.0f) == true, "CanSee: FOV 180 lo ve", "");
        RLIA_Shutdown();
    }

    /* ---------- 9. presupuesto: 64 agentes <= 0.05 ms -------------- */
    {
        RLIA_Init(99);
        RLIA_AgentCfg cfg = {0};
        float tgt[3] = {5, 5, 0}, threat[3] = {-3, 2, 0};
        cfg.maxSpeed = 3.0f; cfg.turnRate = 6.0f; cfg.arriveRadius = 0.3f;
        cfg.seeRange = 20.0f; cfg.seeFovDeg = 180.0f; cfg.panicRange = 4.0f;
        cfg.seekEnabled = true; cfg.fleeEnabled = true; cfg.wanderEnabled = true;
        cfg.wanderAmp = 0.5f; cfg.wanderFreq = 1.0f;
        for (int i = 0; i < 64; i++) {
            int id = RLIA_AddAgent(&cfg);
            RLIA_SetTarget(id, tgt);
            RLIA_SetThreat(id, threat);
            RLIA_SetThreatActive(id, true);
        }
        for (int i = 0; i < 50; i++) RLIA_Tick(1.0f/60.0f);  /* calentar */
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 2000; i++) RLIA_Tick(1.0f/60.0f);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
        double per = ms / 2000.0;
        CHECK(per <= 0.05, "presupuesto: Tick 64 agentes <= 0.05 ms",
              "%.5f ms", per);
        RLIA_SetQuality(0);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 2000; i++) RLIA_Tick(1.0f/60.0f);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms0 = (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
        double per0 = ms0 / 2000.0;
        printf("  INFO calidad 0 (decide cada 8): %.5f ms\n", per0);
        CHECK(per0 < per * 1.5f, "calidad 0 no cuesta mas que calidad 3",
              "q0=%.5f vs q3=%.5f", per0, per);
        RLIA_Shutdown();
    }

    /* ---------- 10. limites ---------------------------------------- */
    {
        RLIA_Init(1);
        RLIA_AgentCfg cfg = {0};
        int last = -1;
        for (int i = 0; i < RLIA_MAX_AGENTS + 8; i++) last = RLIA_AddAgent(&cfg);
        CHECK(last == -1, "sin malloc: rechaza agente extra", "max=%d", RLIA_MAX_AGENTS);
        CHECK(RLIA_AgentCount() == RLIA_MAX_AGENTS, "count == MAX_AGENTS",
              "%d", RLIA_AgentCount());
        CHECK(RLIA_GetPos(RLIA_MAX_AGENTS + 5)[0] == 0.0f, "GetPos id fuera de rango seguro", "");
        RLIA_GetState(RLIA_MAX_AGENTS + 5);
        RLIA_SetTarget(RLIA_MAX_AGENTS + 5, (float[3]){1,1,0});
        RLIA_Tick(1.0f/60.0f);
        RLIA_Shutdown();
        RLIA_Tick(1.0f/60.0f);
        RLIA_GetState(0);
        CHECK(1, "shutdown: Tick/consulta post-shutdown no crashean", "");
    }

    /* ---------- 11. 3D real: suelo X,Z, altura Y (regresion bug Z) -- */
    {
        RLIA_Init(1);
        RLIA_AgentCfg cfg = {0};
        cfg.plane = RLIA_PLANE_3D;
        cfg.maxSpeed = 8.0f;
        cfg.turnRate = 6.0f;
        cfg.arriveRadius = 0.5f;
        cfg.seeRange = 30.0f;
        cfg.seeFovDeg = 180.0f;
        cfg.seekEnabled = true;
        cfg.pos[0] = 0.0f; cfg.pos[1] = 2.0f; cfg.pos[2] = 0.0f;
        int id = RLIA_AddAgent(&cfg);
        /* objetivo SOLO en Z: antes del fix el agente "llegaba" al inicio */
        float tgt[3] = { 0.0f, 2.0f, 20.0f };
        RLIA_SetTarget(id, tgt);
        float z0 = RLIA_GetPos(id)[2];
        for (int i = 0; i < 60 * 5; i++) RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetPos(id)[2] > z0 + 15.0f,
              "3D: el eje Z se mueve hacia el objetivo",
              "z=%.2f", RLIA_GetPos(id)[2]);
        CHECK(fabsf(RLIA_GetPos(id)[2] - tgt[2]) <= 0.6f,
              "3D: llega a un objetivo solo en Z (arrive 3D)",
              "z=%.2f", RLIA_GetPos(id)[2]);
        /* deriva vertical amortiguada hacia la altura del objetivo */
        float tgtY[3] = { RLIA_GetPos(id)[0], 8.0f, RLIA_GetPos(id)[2] };
        RLIA_SetTarget(id, tgtY);
        float y0 = RLIA_GetPos(id)[1];
        for (int i = 0; i < 60 * 3; i++) RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetPos(id)[1] > y0 + 3.0f,
              "3D: deriva vertical hacia la altura del objetivo",
              "y=%.2f", RLIA_GetPos(id)[1]);
        /* CanSee respeta la distancia 3D: 100 en Z no se ve con range 20 */
        float far[3] = { 0.0f, 2.0f, 100.0f };
        cfg.pos[0] = 0.0f; cfg.pos[1] = 2.0f; cfg.pos[2] = 0.0f;
        RLIA_SetParams(id, &cfg);
        CHECK(!RLIA_CanSee(id, far, 20.0f, 180.0f),
              "3D: CanSee respeta la distancia completa", "");
        RLIA_Shutdown();
    }

    /* ---------- 12. percepcion multi-objetivo (nearest visible) -------- */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        cfg.pos[0] = 0.0f; cfg.pos[1] = 0.0f; cfg.pos[2] = 0.0f;
        cfg.seeRange = 50.0f; cfg.seeFovDeg = 180.0f;
        int id = RLIA_AddAgent(&cfg);

        /* tres candidatas: la del medio es la mas cercana visible */
        float cands[3][3] = {
            { 30.0f, 0.0f, 0.0f },    /* visible, lejos */
            { 10.0f, 0.0f, 0.0f },    /* visible, cerca <- esperado */
            { 80.0f, 0.0f, 0.0f },    /* fuera de rango */
        };
        CHECK(RLIA_NearestVisible(id, &cands[0][0], 3) == 1,
              "multi: elige la mas CERCANA de las visibles", "");

        /* todas fuera de rango = -1 (nadie visto) */
        float far3[2][3] = { { 100.0f, 0, 0 }, { 200.0f, 0, 0 } };
        CHECK(RLIA_NearestVisible(id, &far3[0][0], 2) == -1,
              "multi: ninguna visible = -1", "");

        /* FOV estrecho: la de atras no se ve aunque este cerca */
        RLIA_AgentCfg narrow = cfg;
        narrow.seeFovDeg = 60.0f;
        RLIA_SetParams(id, &narrow);
        float behind[2][3] = {
            { -5.0f, 0, 0 },    /* detras, cerca — fuera del cono */
            { 20.0f, 0, 0 },    /* delante, lejos — en el cono */
        };
        CHECK(RLIA_NearestVisible(id, &behind[0][0], 2) == 1,
              "multi: el cono FOV filtra (la de detras no cuenta)", "");

        /* honestidad: NULL/n<=0/id invalido = -1 sin crashear */
        CHECK(RLIA_NearestVisible(id, 0, 3) == -1 &&
              RLIA_NearestVisible(id, &cands[0][0], 0) == -1 &&
              RLIA_NearestVisible(-1, &cands[0][0], 3) == -1,
              "multi: NULL/n=0/id invalido = -1", "");

        /* presupuesto: 32 candidatas <= 0.02 ms */
        struct timespec t0, t1;
        float many[32][3];
        for (int i = 0; i < 32; i++) {
            many[i][0] = (float)(i * 7 % 40);
            many[i][1] = 0.0f;
            many[i][2] = (float)(i * 3 % 40);
        }
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLIA_NearestVisible(id, &many[0][0], 32);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.02, "presupuesto: 32 candidatas <= 0.02 ms",
              "%.5f ms (min de 10)", best);

        RLIA_Shutdown();
    }

    /* ---------- 12b. separacion local ---------- */
    {
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        cfg.maxSpeed = 4.0f; cfg.turnRate = 10.0f;
        int a1 = RLIA_AddAgent(&cfg);
        int a2 = RLIA_AddAgent(&cfg);
        CHECK(a1 >= 0 && a2 >= 0, "sep: dos agentes añadidos", "%d,%d", a1, a2);

        /* dos vecinos a 1.0: la separacion empuja APARTándose */
        float p1[3] = { 10.0f, 0.0f, 0.0f };
        float p2[3] = { 11.0f, 0.0f, 0.0f };
        RLIA_SetTarget(a1, p1); RLIA_SetTarget(a2, p2);
        for (int i = 0; i < 300; i++) RLIA_Tick(1.0f / 60.0f);
        RLIA_SetTarget(a1, p1); RLIA_SetTarget(a2, p2);
        RLIA_SetParams(a1, &cfg); RLIA_SetParams(a2, &cfg);

        int others1[1] = { a2 };
        int others2[1] = { a1 };
        float d0 = 0.0f;
        {
            const float *pa = RLIA_GetPos(a1), *pb = RLIA_GetPos(a2);
            d0 = sqrtf((pa[0]-pb[0])*(pa[0]-pb[0]) + (pa[1]-pb[1])*(pa[1]-pb[1]));
        }
        for (int i = 0; i < 120; i++) {
            RLIA_Separate(a1, others1, 1, 4.0f, 1.0f);
            RLIA_Separate(a2, others2, 1, 4.0f, 1.0f);
            RLIA_Tick(1.0f / 60.0f);
        }
        const float *pa = RLIA_GetPos(a1), *pb = RLIA_GetPos(a2);
        float d1 = sqrtf((pa[0]-pb[0])*(pa[0]-pb[0]) + (pa[1]-pb[1])*(pa[1]-pb[1]));
        CHECK(d1 > d0 + 1.0f,
              "sep: dos agentes cercanos se APARTAN (distancia crece)",
              "d0=%.2f d120=%.2f", d0, d1);

        /* determinismo: la misma coreografía = mismas posiciones */
        RLIA_Init(7);
        int b1 = RLIA_AddAgent(&cfg);
        int b2 = RLIA_AddAgent(&cfg);
        RLIA_SetTarget(b1, p1); RLIA_SetTarget(b2, p2);
        for (int i = 0; i < 300; i++) RLIA_Tick(1.0f / 60.0f);
        RLIA_SetTarget(b1, p1); RLIA_SetTarget(b2, p2);
        RLIA_SetParams(b1, &cfg); RLIA_SetParams(b2, &cfg);
        int ob1[1] = { b2 }, ob2[1] = { b1 };
        for (int i = 0; i < 120; i++) {
            RLIA_Separate(b1, ob1, 1, 4.0f, 1.0f);
            RLIA_Separate(b2, ob2, 1, 4.0f, 1.0f);
            RLIA_Tick(1.0f / 60.0f);
        }
        const float *qa = RLIA_GetPos(b1), *qb = RLIA_GetPos(b2);
        CHECK(fabsf(qa[0] - pa[0]) < 1e-4f && fabsf(qa[1] - pa[1]) < 1e-4f &&
              fabsf(qb[0] - pb[0]) < 1e-4f && fabsf(qb[1] - pb[1]) < 1e-4f,
              "sep: coreografía repetida = posiciones bit a bit", "");

        /* vecino lejos (fuera de radius): sin empuje (queda quieto si
         * no tiene target) */
        RLIA_Init(7);
        RLIA_AgentCfg idle = {0};
        idle.maxSpeed = 4.0f; idle.turnRate = 10.0f;
        idle.seekEnabled = false;
        float q0[3] = { 0.0f, 0.0f, 0.0f };
        float qx[3] = { 50.0f, 0.0f, 0.0f };
        memcpy(idle.pos, q0, 3 * sizeof(float));
        int c1 = RLIA_AddAgent(&idle);
        memcpy(idle.pos, qx, 3 * sizeof(float));
        int c2 = RLIA_AddAgent(&idle);
        for (int i = 0; i < 10; i++) RLIA_Tick(1.0f / 60.0f);
        int oc1[1] = { c2 };
        float before[3];
        memcpy(before, RLIA_GetPos(c1), 3 * sizeof(float));
        for (int i = 0; i < 30; i++) {
            RLIA_Separate(c1, oc1, 1, 4.0f, 1.0f);
            RLIA_Tick(1.0f / 60.0f);
        }
        const float *after = RLIA_GetPos(c1);
        CHECK(fabsf(after[0] - before[0]) < 1e-4f &&
              fabsf(after[1] - before[1]) < 1e-4f,
              "sep: vecino fuera de radius = sin empuje", "");

        /* honestidad: radius<=0 limpia; id inválido no crashea */
        RLIA_Separate(c1, oc1, 1, 0.0f, 1.0f);
        RLIA_Separate(-1, oc1, 1, 4.0f, 1.0f);
        RLIA_Separate(c1, 0, 0, 4.0f, 1.0f);
        CHECK(1, "sep: radius 0 / id inválido / NULL sin crashear", "");

        /* presupuesto: separación con 32 vecinos <= 0.02 ms */
        RLIA_Init(7);
        RLIA_AgentCfg many = {0};
        many.maxSpeed = 4.0f; many.turnRate = 10.0f;
        int ids[32];
        for (int i = 0; i < 32; i++) ids[i] = RLIA_AddAgent(&many);
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLIA_Separate(ids[0], ids + 1, 31, 4.0f, 1.0f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.02, "presupuesto: separación 31 vecinos <= 0.02 ms",
              "%.5f ms (min de 10)", best);

        RLIA_Shutdown();
    }

    /* ---------- 12c. alarma propagada ---------- */
    {
        /* escenario base: depredador en (0,0); origin A en panico real
         * cerca del depredador; hearer B lejos del depredador (fuera de
         * su panicRange) pero cerca de A y mirandolo */
        float predator[3] = { 0.0f, 0.0f, 0.0f };
        float pA[3] = { 40.0f, 0.0f, 0.0f };
        float pB[3] = { 90.0f, 0.0f, 0.0f };

        RLIA_AgentCfg mk = {0};
        mk.maxSpeed = 60.0f; mk.turnRate = 8.0f;
        mk.seeRange = 500.0f; mk.seeFovDeg = 180.0f;

        RLIA_Init(7);
        memcpy(mk.pos, pA, 3 * sizeof(float));
        mk.panicRange = 100.0f; mk.fleeEnabled = true;
        int A = RLIA_AddAgent(&mk);
        memcpy(mk.pos, pB, 3 * sizeof(float));
        mk.panicRange = 10.0f;
        int B = RLIA_AddAgent(&mk);
        CHECK(A >= 0 && B >= 0, "alarma: agentes creados", "%d,%d", A, B);

        RLIA_SetThreat(A, predator); RLIA_SetThreatActive(A, true);
        for (int i = 0; i < 5; i++) RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(A) == RLIA_FLEE, "alarma: origin A huye de verdad",
              "estado=%s", RLIA_StateName(A));
        CHECK(RLIA_GetState(B) != RLIA_FLEE, "alarma: B sin alarma NO huye",
              "estado=%s", RLIA_StateName(B));

        int hearers[1] = { B };
        RLIA_SetAlarm(A, hearers, 1, 200.0f, 2.0f);
        RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(B) == RLIA_FLEE,
              "alarma: B contagiado HUYE aunque no ve al depredador",
              "estado=%s", RLIA_StateName(B));

        /* se aleja de la amenaza heredada (predator en el origen) */
        const float *pb = RLIA_GetPos(B);
        CHECK(sqrtf(pb[0]*pb[0] + pb[1]*pb[1]) > 90.0f,
              "alarma: B huye de la amenaza del origin",
              "dist=%.1f", sqrtf(pb[0]*pb[0] + pb[1]*pb[1]));

        /* determinismo: misma coreografia bit a bit */
        RLIA_Init(7);
        memcpy(mk.pos, pA, 3 * sizeof(float));
        mk.panicRange = 100.0f; mk.fleeEnabled = true;
        int A2 = RLIA_AddAgent(&mk);
        memcpy(mk.pos, pB, 3 * sizeof(float));
        mk.panicRange = 10.0f;
        int B2 = RLIA_AddAgent(&mk);
        RLIA_SetThreat(A2, predator); RLIA_SetThreatActive(A2, true);
        for (int i = 0; i < 5; i++) RLIA_Tick(1.0f / 60.0f);
        int h2[1] = { B2 };
        RLIA_SetAlarm(A2, h2, 1, 200.0f, 2.0f);
        RLIA_Tick(1.0f / 60.0f);
        const float *qb = RLIA_GetPos(B2);
        const float *pa = RLIA_GetPos(B);
        CHECK(fabsf(qb[0] - pa[0]) < 1e-4f && fabsf(qb[1] - pa[1]) < 1e-4f,
              "alarma: coreografia repetida bit a bit", "");

        /* expiracion: tras 2.0 s sin renovar, B deja de huir */
        RLIA_SetAlarm(A2, h2, 1, 200.0f, 0.3f);
        for (int i = 0; i < 40; i++) RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(B2) != RLIA_FLEE,
              "alarma: expira y B vuelve a decision normal",
              "estado=%s", RLIA_StateName(B2));

        /* no ve al origin (de espaldas, FOV 60) = no contagio */
        RLIA_Init(7);
        memcpy(mk.pos, pA, 3 * sizeof(float));
        mk.panicRange = 100.0f; mk.fleeEnabled = true;
        int A3 = RLIA_AddAgent(&mk);
        memcpy(mk.pos, pB, 3 * sizeof(float));
        mk.panicRange = 10.0f; mk.seeFovDeg = 60.0f; mk.seeRange = 500.0f;
        int B3 = RLIA_AddAgent(&mk);
        RLIA_SetThreat(A3, predator); RLIA_SetThreatActive(A3, true);
        for (int i = 0; i < 5; i++) RLIA_Tick(1.0f / 60.0f);
        int h3[1] = { B3 };
        RLIA_SetAlarm(A3, h3, 1, 200.0f, 2.0f);
        RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(B3) != RLIA_FLEE,
              "alarma: hearer que NO ve al origin no se contagia",
              "estado=%s", RLIA_StateName(B3));

        /* fuera de radius = no contagio */
        RLIA_SetAlarm(A3, h3, 1, 5.0f, 2.0f);
        RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(B3) != RLIA_FLEE,
              "alarma: hearer fuera de radius no se contagia", "");

        /* origin sin amenaza real = no grita (B mirando, cerca) */
        RLIA_Init(7);
        memcpy(mk.pos, pA, 3 * sizeof(float));
        mk.panicRange = 100.0f; mk.fleeEnabled = true;
        int A4 = RLIA_AddAgent(&mk);
        memcpy(mk.pos, pB, 3 * sizeof(float));
        mk.panicRange = 10.0f; mk.seeFovDeg = 180.0f;
        int B4 = RLIA_AddAgent(&mk);
        int h4[1] = { B4 };
        RLIA_SetAlarm(A4, h4, 1, 200.0f, 2.0f);
        RLIA_Tick(1.0f / 60.0f);
        CHECK(RLIA_GetState(B4) != RLIA_FLEE,
              "alarma: origin sin amenaza activa = no contagia", "");

        /* honestidad: ids invalidos / NULL / params 0 sin crashear */
        RLIA_SetAlarm(-1, h4, 1, 100.0f, 1.0f);
        RLIA_SetAlarm(A4, 0, 0, 100.0f, 1.0f);
        RLIA_SetAlarm(A4, h4, 1, 0.0f, 1.0f);
        RLIA_SetAlarm(A4, h4, 1, 100.0f, 0.0f);
        RLIA_SetAlarm(A4, h4, 1, 100.0f, 1.0f);
        CHECK(1, "alarma: honestidad sin crashear", "");

        /* presupuesto: origin + 31 hearers <= 0.02 ms */
        RLIA_Init(7);
        RLIA_AgentCfg many = {0};
        many.maxSpeed = 60.0f; many.turnRate = 8.0f;
        many.seeRange = 500.0f; many.seeFovDeg = 180.0f;
        many.panicRange = 100.0f; many.fleeEnabled = true;
        memcpy(many.pos, pA, 3 * sizeof(float));
        int O = RLIA_AddAgent(&many);
        many.panicRange = 5.0f;
        int ids[31];
        for (int i = 0; i < 31; i++) {
            float pp[3] = { 40.0f + (i % 6) * 8.0f, 20.0f + (i / 6) * 8.0f, 0 };
            memcpy(many.pos, pp, 3 * sizeof(float));
            ids[i] = RLIA_AddAgent(&many);
        }
        RLIA_SetThreat(O, predator); RLIA_SetThreatActive(O, true);
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLIA_SetAlarm(O, ids, 31, 300.0f, 1.0f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.02, "presupuesto: alarma origin+31 hearers <= 0.02 ms",
              "%.5f ms (min de 10)", best);

        RLIA_Shutdown();
    }

    /* ---------- 14. v0.5: IDLE frena + RLIA_SetPos ------------------- */
    {
        /* IDLE: sin wander ni seek, el agente NO conserva velocidad */
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float threat[3] = {0, 0, 0};
        cfg.maxSpeed = 300.0f; cfg.turnRate = 5.0f;
        cfg.panicRange = 50.0f; cfg.fleeEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetThreat(id, threat);
        RLIA_SetThreatActive(id, true);
        for (int i = 0; i < 5; i++) RLIA_Tick(1.0f/60.0f);
        const float *v = RLIA_GetVel(id);
        float v0 = sqrtf(v[0]*v[0] + v[1]*v[1]);
        CHECK(RLIA_GetState(id) == RLIA_FLEE && v0 > 100.0f,
              "v0.5: agente en FLEE se mueve de verdad",
              "estado=%s vel=%.1f", RLIA_StateName(id), v0);
        RLIA_SetThreatActive(id, false);
        for (int i = 0; i < 90; i++) RLIA_Tick(1.0f/60.0f);
        CHECK(RLIA_GetState(id) == RLIA_IDLE,
              "v0.5: sin amenaza ni wander cae en IDLE",
              "estado=%s", RLIA_StateName(id));
        v = RLIA_GetVel(id);
        float v1 = sqrtf(v[0]*v[0] + v[1]*v[1]);
        CHECK(v1 < 1.0f, "v0.5: IDLE frena (vel ~ 0 en 1.5 s)",
              "vel=%.4f < 1.0", v1);
        RLIA_Shutdown();
    }
    {
        /* SetPos: teleport + velocidad a cero + honestidad */
        RLIA_Init(7);
        RLIA_AgentCfg cfg = {0};
        float tgt[3] = {500, 300, 0};
        cfg.maxSpeed = 200.0f; cfg.turnRate = 8.0f;
        cfg.seeRange = 5000.0f; cfg.seeFovDeg = 180.0f;
        cfg.seekEnabled = true;
        int id = RLIA_AddAgent(&cfg);
        RLIA_SetTarget(id, tgt);
        for (int i = 0; i < 120; i++) RLIA_Tick(1.0f/60.0f);
        float nueva[3] = { 90.0f, 240.0f, 0.0f };
        RLIA_SetPos(id, nueva);
        const float *p = RLIA_GetPos(id);
        CHECK(p[0] == nueva[0] && p[1] == nueva[1],
              "v0.5: SetPos coloca al agente", "pos=(%.1f, %.1f)", p[0], p[1]);
        const float *v = RLIA_GetVel(id);
        CHECK(v[0] == 0.0f && v[1] == 0.0f,
              "v0.5: SetPos anula la velocidad", "");
        for (int i = 0; i < 600; i++) RLIA_Tick(1.0f/60.0f);
        float d = dist2(RLIA_GetPos(id), tgt);
        CHECK(d <= 1.0f, "v0.5: tras SetPos sigue llegando al objetivo",
              "dist=%.3f", d);
        RLIA_SetPos(-1, nueva);
        RLIA_SetPos(id, 0);
        RLIA_SetPos(9999, nueva);
        CHECK(1, "v0.5: SetPos honesto sin crashear", "");
        RLIA_Shutdown();
    }

    /* ---------- 13. compile-out: RLIA_DISABLED ---------------------- */
    printf("  INFO compile-out RLIA_DISABLED verificado por make stub\n");

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
