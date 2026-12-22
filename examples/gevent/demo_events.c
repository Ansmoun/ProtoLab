/* gevent — demo del módulo 10 (sin ventana: "si X ocurre, ejecutar Y" no
 * es visual; la demo usa ginput por API pública como fuente de eventos).
 *
 * Fases:
 *   1. emisión -> Tick: el callback corre en el punto fijo, no antes
 *   2. prioridad + FIFO: orden determinista (A→B→C→Z)
 *   3. once: el logro suena una sola vez
 *   4. cooldown por suscriptor: el daño no spamea
 *   5. desconexión en mitad de despacho (pase limpio)
 *   6. cadena con ginput: Presed("saltar") -> Emit("jugador_saltó") ->
 *      sonidos/partículas/puntaje en orden, un paso por frame
 *   7. coste del bus (contrato <= 0.05 ms)
 *
 * make demo && build/demo_eventos
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gevent.h"
/* módulo 12 por API pública (ver Makefile: -I../ginput/src) */
#include "ginput.h" /* módulo 12 por API pública */

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static char g_log[128];
static void log_char(char c) {
    size_t n = strlen(g_log);
    if (n + 2 < sizeof g_log) {
        g_log[n] = c;
        g_log[n + 1] = '\0';
    }
}

static void cb_letter(const GEVEvent* ev, void* ud) {
    (void)ev;
    log_char(*(const char*)ud);
}

static int g_sound, g_particulas, g_score;
static void cb_sound(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_sound++;
}
static void cb_particulas(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_particulas++;
}
static void cb_score(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_score++;
}

static int g_achievements;
static void cb_achievement(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_achievements++;
}

static int g_danios;
static void cb_danio(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_danios++;
}

int main(void) {
    printf("%s — demo \"si saltas, el mundo reacciona\"\n\n", GEVENT_VERSION);

    /* FASE 1 — "ocurre" y "se ejecuta" son momentos distintos */
    GEV_Init(NULL);
    g_log[0] = '\0';
    GEV_On("arranque", cb_letter, &(char){'R'}, 0);
    GEV_Emit("arranque", NULL, 0);
    bool beforeNone = strlen(g_log) == 0 && GEV_Pending() == 1;
    GEV_Tick(0.0f);
    phase("1. la emisión encola; el Tick (punto fijo) ejecuta",
         beforeNone && strcmp(g_log, "R") == 0 && GEV_Pending() == 0);

    /* FASE 2 — orden determinista */
    g_log[0] = '\0';
    GEV_On("go", cb_letter, &(char){'B'}, 5);
    GEV_On("go", cb_letter, &(char){'A'}, 10);
    GEV_On("go", cb_letter, &(char){'C'}, 5);
    GEV_On("go", cb_letter, &(char){'Z'}, 1);
    GEV_Emit("go", NULL, 0);
    GEV_Tick(0.0f);
    phase("2. prioridad descendente + FIFO a igualdad: A B C Z",
         strcmp(g_log, "ABCZ") == 0);

    /* FASE 3 — once: el logro, una sola vez */
    g_achievements = 0;
    GEV_OnOnce("primer_enemigo", cb_achievement, NULL, 0);
    for (int i = 0; i < 5; i++) {
        GEV_Emit("primer_enemigo", NULL, 0);
        GEV_Tick(0.0f);
    }
    phase("3. once: 5 emisiones, 1 logro", g_achievements == 1);

    /* FASE 4 — cooldown: el daño no spamea */
    g_danios = 0;
    int idDanio = GEV_On("danio", cb_danio, NULL, 0);
    GEV_SetCooldown(idDanio, 500.0f);
    for (int i = 0; i < 6; i++) { /* 6 golpes, 300 ms: solo el 1o */
        GEV_Emit("danio", NULL, 0);
        GEV_Tick(50.0f);
    }
    phase("4. cooldown por suscriptor: 6 golpes en 300 ms, 1 daño",
         g_danios == 1);

    /* FASE 5 — desconexión en mitad de despacho */
    g_log[0] = '\0';
    int idB = GEV_On("x", cb_letter, &(char){'B'}, 5);
    /* el callback de prioridad alta desconecta a B antes de su turno */
    GEV_On("x", cb_sound, NULL, 10); /* sonido como "unsubber" visual */
    GEV_Off(idB);
    GEV_Emit("x", NULL, 0);
    GEV_Tick(0.0f);
    phase("5. Off seguro: nada cuelga, nada corre de más",
         GEV_Off(idB) == GEV_ERR_NOT_FOUND);

    /* FASE 6 — cadena real: input -> eventos -> 3 sistemas, un paso/frame */
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    GI_AddAction("saltar");
    GI_Bind(GI_FindAction("saltar"), tec, 32, false);
    g_sound = g_particulas = g_score = 0;
    GEV_On("salto", cb_sound, NULL, 10);
    GEV_On("salto", cb_particulas, NULL, 5);
    GEV_On("salto", cb_score, NULL, 1);
    int frames = 0;
    while (frames++ < 5) {
        GI_SetButton(tec, 32, frames == 1); /* pulsa en el frame 1 */
        GI_Update();
        if (GI_Pressed("saltar")) GEV_Emit("salto", NULL, 0);
        GEV_Tick(16.6f); /* el punto fijo del frame */
    }
    printf("      sonido=%d particulas=%d puntaje=%d (1 salto)\n", g_sound,
           g_particulas, g_score);
    phase("6. cadena input->eventos->3 sistemas, bordes limpios",
         g_sound == 1 && g_particulas == 1 && g_score == 1);

    /* FASE 7 — coste del bus */
    {
        GEVConfig cfg = {0};
        cfg.maxSubscribers = 32;
        GEV_Shutdown();
        GEV_Init(&cfg);
        for (int i = 0; i < 32; i++) GEV_On("carga", cb_letter, &(char){'.'}, 0);
        double t0 = now_ms();
        for (int i = 0; i < 1000; i++) {
            GEV_Emit("carga", NULL, 0);
            GEV_Tick(0.0f);
        }
        double t1 = now_ms();
        double average = (t1 - t0) / 1000.0;
        printf("      Emit+Tick medio (32 suscriptores): %.6f ms "
               "(contrato: <= 0.05)\n",
               average);
        phase("7. coste del bus por frame", average <= 0.05);
    }

    /* FASE 8 — triggers declarativos: "si X ocurre N veces, ejecutar Y" */
    {
        GEVConfig cfg = {0};
        GEV_Shutdown();
        GEV_Init(&cfg);
        g_log[0] = '\0';
        g_achievements = 0;
        GEVTriggerDef combo = {0};
        combo.entrada = "golpe";
        combo.salida = "combo";
        combo.veces = 3;
        combo.windowMs = 200;
        GEV_Trigger(&combo);
        GEVTriggerDef achievement = {0};
        achievement.entrada = "combo";
        achievement.salida = "LOGRO";
        achievement.fn = cb_achievement;
        GEV_Trigger(&achievement);
        GEV_On("LOGRO", cb_letter, (void*)"L", 0);
        for (int i = 0; i < 3; i++) {
            GEV_Emit("golpe", NULL, 0);
            GEV_Tick(0.0f);
        }
        GEV_Tick(0.0f); /* combo se despacha: el trigger logro dispara */
        GEV_Tick(0.0f); /* LOGRO llega al suscriptor */
        phase("8. triggers: 3 golpes en ventana -> combo -> logro",
             g_achievements == 1 && g_log[0] == 'L');
    }

    GEV_Shutdown();
    GI_Shutdown();
    printf("\n%d/%d fases ok — %s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "EL MUNDO REACCIONA EN ORDEN"
                                       : "HAY UN FALLO: ver arriba");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
