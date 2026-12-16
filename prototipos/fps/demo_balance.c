/* demo_balance.c — O-F6: arnés de balance (sin ventana).
 *
 * 1. TTK analítico de la escalera de armas del jugador contra 100 hp
 *    (el jugador acierta: hits = ceil(100/dmg), TTK = (hits-1)*fireSec).
 * 2. TTK medido del bot contra el jugador por dificultad (EASY/NORMAL/
 *    HARD): media de 5 semillas, jugador quieto y callado, bot en
 *    combate. Debe cumplirse TTK(EASY) > TTK(NORMAL) > TTK(HARD).
 * Sale con código != 0 si el orden se rompe. */
#include <stdio.h>
#include <string.h>

#include "fps_core.h"

static float ttk_bot_vs_player(FP_Diff d, uint32_t seed) {
    FP_Sim s;
    FP_SimInit(&s, seed);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, d);
    cfg.hearRange = 0.0f; /* el jugador no dispara: solo visión */
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 10, 12), &cfg, 100, 1);
    s.playerPos = FP_MapCellCenter(&s.map, 16, 12);
    s.bots[0].yaw = 0.0f; /* mira directo al jugador */
    FP_Input in = {0};
    float dmg0 = 100.0f;
    for (int t = 0; t < 60 * 60; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        float hp = s.playerAlive ? s.playerHp : 0.0f;
        if (hp < dmg0) {
            dmg0 = hp;
        } else if (hp == 100.0f && dmg0 <= 0.0f) {
            /* reapareció: primera muerte registrada */
            return (float)t / 60.0f;
        }
        if (!s.playerAlive) return (float)t / 60.0f;
    }
    return -1.0f; /* no mató en 60 s */
}

int main(void) {
    int fail = 0;

    printf("=== Escalera de armas del jugador (bot 100 hp, punteria perfecta) ===\n");
    printf("%-4s %-6s %-7s %-6s %-5s %-8s\n", "tier", "dmg", "cad(s)", "alc", "cono", "TTK(s)");
    FP_Sim tmp;
    FP_SimSetup(&tmp, 1u, FP_MODE_ARMS, 0);
    for (int i = 0; i < tmp.ladderN; i++) {
        const FP_Gun* g = &tmp.ladder[i];
        int hits = (int)((FP_PLAYER_HP + g->dmg - 1.0f) / g->dmg);
        float ttk = (float)(hits - 1) * g->fireSec;
        printf("%-4d %-6.0f %-7.2f %-6.0f %-5.1f %-8.2f\n",
               i, (double)g->dmg, (double)g->fireSec, (double)g->range,
               (double)g->hitAngleDeg, (double)ttk);
    }

    printf("\n=== TTK del bot contra el jugador (100 hp, media de 5 semillas) ===\n");
    const char* names[3] = {"EASY", "NORMAL", "HARD"};
    float ttk[3] = {0, 0, 0};
    for (int d = 0; d < 3; d++) {
        float acc = 0.0f;
        int n = 0;
        for (int k = 0; k < 5; k++) {
            float t = ttk_bot_vs_player((FP_Diff)d, 1000u + (uint32_t)k);
            if (t >= 0.0f) {
                acc += t;
                n++;
            }
        }
        ttk[d] = n > 0 ? acc / (float)n : -1.0f;
        printf("%-7s TTK medio = %6.2f s (n=%d)\n", names[d], (double)ttk[d], n);
        if (n < 5 || ttk[d] < 0.0f) {
            printf("FALLO: %s no completa la medida\n", names[d]);
            fail = 1;
        }
    }
    if (!(ttk[0] > ttk[1] && ttk[1] > ttk[2])) {
        printf("FALLO: el orden de dificultad no se cumple "
               "(EASY %.2f NORMAL %.2f HARD %.2f)\n",
               (double)ttk[0], (double)ttk[1], (double)ttk[2]);
        fail = 1;
    }
    printf("\n=== Duelo IA vs IA: HARD vs EASY (7 semillas) ===\n");
    int winsH = 0, winsE = 0;
    for (int k = 0; k < 7; k++) {
        FP_Sim s;
        FP_SimInit(&s, 3000u + (uint32_t)k);
        FP_BotCfg ch, ce;
        FP_BotCfgDefault(&ch, FP_DIFF_HARD);
        FP_BotCfgDefault(&ce, FP_DIFF_EASY);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &ch, 100, 1);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &ce, 100, 2);
        s.bots[0].yaw = 0.0f;         /* se miran entre sí: duelo justo */
        s.bots[1].yaw = 3.14159265f;
        s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
        FP_Input in = {0}; /* jugador pasivo */
        for (int t = 0; t < 60 * 120 && s.bots[0].alive && s.bots[1].alive;
             t++)
            FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (s.bots[0].alive) winsH++;
        else if (s.bots[1].alive) winsE++;
    }
    printf("HARD gana %d, EASY gana %d\n", winsH, winsE);
    if (!(winsH > winsE)) {
        printf("FALLO: HARD no domina a EASY en duelo\n");
        fail = 1;
    }

    printf(fail ? "BALANCE FALLIDO\n" : "BALANCE OK\n");
    return fail;
}
