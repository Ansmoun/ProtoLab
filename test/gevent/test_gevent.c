/* gevent — oráculo del módulo 10. Sin ventana, sin dependencias.
 *
 * Cubre: orden por prioridad (mayor primero) y FIFO a igualdad, cola fija
 * con desborde explícito, presupuesto por tick, once, cooldown por
 * suscriptor con reloj inyectado, desconexión segura en mitad de despacho,
 * cadenas por re-emisión (Doom: un paso por tick), EmitNow con profundidad
 * acotada, payload opaco y coste.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gevent.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static char g_log[256];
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

static int g_counter;
static void cb_count(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_counter++;
}

static const char* g_lastPayload;
static void cb_payload(const GEVEvent* ev, void* ud) {
    (void)ud;
    g_lastPayload = (const char*)ev->payload;
}

static void test_order_and_fifo(void) {
    GEV_Init(NULL);
    g_log[0] = '\0';
    /* suscripción en orden B(5), A(10), C(5), Z(1): prioridad 10, 5, 5, 1
     * y a igualdad (5) FIFO: B antes que C */
    GEV_On("go", cb_letter, &(char){'B'}, 5);
    GEV_On("go", cb_letter, &(char){'A'}, 10);
    GEV_On("go", cb_letter, &(char){'C'}, 5);
    GEV_On("go", cb_letter, &(char){'Z'}, 1);
    GEV_Emit("go", NULL, 0);
    CHECK(GEV_Pending() == 1);
    GEV_Tick(0.0f);
    CHECK(strcmp(g_log, "ABCZ") == 0);
    CHECK(GEV_Pending() == 0);
    GEV_Shutdown();
}

static void test_queue_fixed_and_budget(void) {
    GEVConfig cfg = {0};
    cfg.maxQueue = 4;
    cfg.maxPerTick = 2;
    GEV_Init(&cfg);
    g_counter = 0;
    GEV_On("tick_ev", cb_count, NULL, 0);
    for (int i = 0; i < 10; i++) {
        GEVResult r = GEV_Emit("tick_ev", NULL, 0);
        if (i < 4) CHECK(r == GEV_OK);
        else {
            CHECK(r == GEV_ERR_FULL); /* desborde explícito, nunca malloc */
            CHECK(GEV_GetStats()->drops == (uint32_t)(i - 3));
        }
    }
    CHECK(GEV_Pending() == 4);
    GEV_Tick(0.0f);
    CHECK(g_counter == 2); /* presupuesto 2: la mitad espera */
    CHECK(GEV_Pending() == 2);
    GEV_Tick(0.0f);
    CHECK(g_counter == 4);
    GEV_Shutdown();
}

static void test_once(void) {
    GEV_Init(NULL);
    g_counter = 0;
    GEV_OnOnce("logro", cb_count, NULL, 0);
    GEV_Emit("logro", NULL, 0);
    GEV_Tick(0.0f);
    GEV_Emit("logro", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_counter == 1); /* una vez, exactamente */
    CHECK(GEV_Find("logro") == -1);
    GEV_Shutdown();
}

static int g_cooldownHits;
static void cb_cooldown(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_cooldownHits++;
}

static void test_cooldown_per_suscriptor(void) {
    GEV_Init(NULL);
    g_cooldownHits = 0;
    int id = GEV_On("danio", cb_cooldown, NULL, 0);
    CHECK(GEV_SetCooldown(id, 100.0f) == GEV_OK);
    /* golpe; golpe a 50 ms (dentro de la ventana: salta); golpe a 110 ms
     * (ventana vencida): 2 disparos de 3 emisiones */
    GEV_Emit("danio", NULL, 0);
    GEV_Tick(0.0f); /* dispara 1, cooldown = 100 ms */
    GEV_Emit("danio", NULL, 0);
    GEV_Tick(50.0f); /* dentro de la ventana: salta */
    GEV_Emit("danio", NULL, 0);
    GEV_Tick(60.0f); /* 50 + 60 = 110 >= 100: dispara 2 */
    CHECK(g_cooldownHits == 2);
    CHECK(GEV_GetStats()->skipped >= 1);
    CHECK(GEV_SetCooldown(id, -1.0f) == GEV_ERR_ARG);
    GEV_Shutdown();

    /* el cooldown es POR SUSCRIPTOR: otro suscriptor sin cooldown dispara */
    GEV_Init(NULL);
    g_cooldownHits = 0;
    int a = GEV_On("danio", cb_cooldown, NULL, 0);
    int b = GEV_On("danio", cb_cooldown, NULL, 0);
    GEV_SetCooldown(a, 1000.0f);
    GEV_Emit("danio", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_cooldownHits == 2); /* a dispara 1a vez; b sin cooldown */
    GEV_Emit("danio", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_cooldownHits == 3); /* solo b */
    GEV_Off(a);
    GEV_Off(b);
    GEV_Shutdown();
}

static void cb_unsubber(const GEVEvent* ev, void* ud) {
    (void)ev;
    GEV_Off(*(int*)ud);
}

static void test_off_real(void) {
    GEV_Init(NULL);
    g_log[0] = '\0';
    int idB = GEV_On("x", cb_letter, &(char){'B'}, 5);
    GEV_On("x", cb_unsubber, &idB, 10);
    GEV_On("x", cb_letter, &(char){'C'}, 1);
    GEV_Emit("x", NULL, 0);
    GEV_Tick(0.0f);
    /* el unsubber (prio 10) corre primero y desconecta a B (prio 5):
     * el pase lo salta limpio; C (prio 1) sí corre */
    CHECK(strcmp(g_log, "C") == 0);
    CHECK(GEV_Off(idB) == GEV_ERR_NOT_FOUND);
    GEV_Shutdown();
}

static int g_chain_steps;
static void chain_callback(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_chain_steps++;
    if (g_chain_steps < 3) GEV_Emit("eslabon", NULL, 0); /* cadena de 3 */
}

static void test_chain_doom(void) {
    /* re-emisión desde un callback: UN paso por tick, sin cascada */
    GEV_Init(NULL);
    g_chain_steps = 0;
    GEV_On("eslabon", chain_callback, NULL, 0);
    GEV_Emit("eslabon", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_chain_steps == 1);
    GEV_Tick(0.0f);
    CHECK(g_chain_steps == 2);
    GEV_Tick(0.0f);
    CHECK(g_chain_steps == 3);
    CHECK(GEV_Pending() == 0);
    GEV_Shutdown();
}

static void test_emitnow_profundidad(void) {
    GEVConfig cfg = {0};
    cfg.maxDepth = 1;
    GEV_Init(&cfg);
    g_chain_steps = 0;
    /* EmitNow dentro de EmitNow: con profundidad 1, el anidado pasa a cola */
    GEV_On("eslabon", chain_callback, NULL, 0);
    GEV_EmitNow("eslabon", NULL, 0);
    CHECK(g_chain_steps == 1); /* el primer EmitNow ejecutó */
    GEV_Tick(0.0f);
    CHECK(g_chain_steps == 2); /* el anidado fue a cola, no anidó */
    GEV_Shutdown();
}

static void test_payload(void) {
    GEV_Init(NULL);
    g_lastPayload = NULL;
    GEV_On("msg", cb_payload, NULL, 0);
    static char msg[] = "hola";
    GEV_Emit("msg", msg, 7);
    GEV_Tick(0.0f);
    CHECK(g_lastPayload == msg);
    GEV_Shutdown();
}

static void test_errors(void) {
    GEV_Init(NULL);
    CHECK(GEV_Emit("", NULL, 0) == GEV_ERR_ARG);
    CHECK(GEV_Emit(NULL, NULL, 0) == GEV_ERR_ARG);
    CHECK(GEV_On("ok", NULL, NULL, 0) == -1);
    {
        char long_name[64];
        memset(long_name, 'x', sizeof long_name);
        long_name[sizeof long_name - 1] = 0;
        CHECK(GEV_Emit(long_name, NULL, 0) == GEV_ERR_ARG);
    }
    CHECK(GEV_Off(999) == GEV_ERR_NOT_FOUND);
    GEV_Shutdown();
    CHECK(GEV_Emit("x", NULL, 0) == GEV_ERR_STATE);
}

static void cb_trigger_count(const GEVEvent* ev, void* ud) {
    (void)ev;
    (void)ud;
    g_counter++;
}

static void test_triggers(void) {
    /* trigger básico: 1 ocurrencia -> acción por defecto (emitir salida) */
    GEV_Init(NULL);
    g_log[0] = '\0';
    g_counter = 0;
    GEVTriggerDef t1 = {0};
    t1.entrada = "boton";
    t1.salida = "salto";
    t1.fn = cb_trigger_count;
    int id = GEV_Trigger(&t1);
    CHECK(id >= 0);
    CHECK(GEV_TriggerCount() == 1);
    GEV_On("salto", cb_letter, "S", 0);
    GEV_Emit("boton", NULL, 0);
    GEV_Tick(0.0f); /* el trigger cuenta, dispara: fn inline + salida a cola */
    CHECK(g_counter == 1);
    CHECK(GEV_Pending() == 1); /* la salida espera al siguiente tick */
    GEV_Tick(0.0f);
    CHECK(strcmp(g_log, "S") == 0); /* la salida se despachó */
    GEV_Shutdown();

    /* veces=3 en ventana: dispara solo al tercer golpe; si la ventana
     * expira antes, la cuenta vuelve a cero */
    GEV_Init(NULL);
    g_counter = 0;
    GEVTriggerDef t2 = {0};
    t2.entrada = "golpe";
    t2.salida = "combo";
    t2.veces = 3;
    t2.windowMs = 100;
    CHECK(GEV_Trigger(&t2) >= 0);
    GEV_On("combo", cb_trigger_count, NULL, 0);
    GEV_Emit("golpe", NULL, 0);
    GEV_Emit("golpe", NULL, 0);
    GEV_Tick(0.0f); /* ventana abierta, contador 2 */
    GEV_Tick(150.0f); /* la ventana expira: contador a cero */
    GEV_Emit("golpe", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_counter == 0); /* no llegó a 3 dentro de la ventana */
    GEV_Emit("golpe", NULL, 0);
    GEV_Emit("golpe", NULL, 0);
    GEV_Emit("golpe", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(GEV_Pending() == 1);
    GEV_Tick(0.0f);
    CHECK(g_counter == 1); /* tres golpes seguidos: combo */
    GEV_Shutdown();

    /* prioridad de triggers sobre el mismo evento: desc, FIFO a igualdad */
    GEV_Init(NULL);
    g_log[0] = '\0';
    GEVTriggerDef ta = {0};
    ta.entrada = "x";
    ta.fn = cb_letter;
    ta.userData = (void*)"B"; /* FIFO: se registra primero, dispara segundo */
    ta.priority = 1;
    CHECK(GEV_Trigger(&ta) >= 0);
    GEVTriggerDef tb = {0};
    tb.entrada = "x";
    tb.fn = cb_letter;
    tb.userData = (void*)"A";
    tb.priority = 9;
    CHECK(GEV_Trigger(&tb) >= 0);
    GEV_Emit("x", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(strcmp(g_log, "AB") == 0);
    CHECK(GEV_TriggerOff(0) == GEV_OK);
    CHECK(GEV_TriggerOff(0) == GEV_ERR_NOT_FOUND);
    CHECK(GEV_TriggerCount() == 1);
    GEV_Shutdown();

    /* errores: sin acción, entrada inválida, presupuesto agotado */
    GEV_Init(NULL);
    GEVConfig cfg = {0};
    cfg.maxTriggers = 1;
    GEV_Shutdown();
    GEV_Init(&cfg);
    GEVTriggerDef mal = {0};
    mal.entrada = "x"; /* ni salida ni fn */
    CHECK(GEV_Trigger(&mal) == -1);
    mal.salida = "y";
    CHECK(GEV_Trigger(&mal) >= 0);
    GEVTriggerDef other = {0};
    other.entrada = "x";
    other.salida = "y";
    CHECK(GEV_Trigger(&other) == -1); /* maxTriggers = 1 agotado */
    GEVTriggerDef long_name = {0};
    long_name.entrada = "esta-cadena-pasa-de-treinta-y-un-bytes";
    long_name.salida = "y";
    CHECK(GEV_Trigger(&long_name) == -1);
    GEV_Shutdown();

    /* EmitNow NO alimenta triggers: solo el punto fijo del tick */
    GEV_Init(NULL);
    g_counter = 0;
    GEVTriggerDef te = {0};
    te.entrada = "ya";
    te.salida = "despues";
    CHECK(GEV_Trigger(&te) >= 0);
    GEV_On("despues", cb_trigger_count, NULL, 0);
    GEV_EmitNow("ya", NULL, 0);
    GEV_Tick(0.0f);
    CHECK(g_counter == 0); /* el trigger no vio el EmitNow */
    GEV_Emit("ya", NULL, 0);
    GEV_Tick(0.0f);
    GEV_Tick(0.0f);
    CHECK(g_counter == 1); /* por la cola sí */
    GEV_Shutdown();

    /* cadena por triggers: X -> Y -> Z, un paso por tick (Doom) */
    GEV_Init(NULL);
    g_log[0] = '\0';
    GEVTriggerDef c1 = {0};
    c1.entrada = "X";
    c1.salida = "Y";
    CHECK(GEV_Trigger(&c1) >= 0);
    GEVTriggerDef c2 = {0};
    c2.entrada = "Y";
    c2.salida = "Z";
    CHECK(GEV_Trigger(&c2) >= 0);
    GEV_On("Z", cb_letter, (void*)"Z", 0);
    GEV_Emit("X", NULL, 0);
    GEV_Tick(0.0f); /* X -> dispara c1, Y en cola */
    GEV_Tick(0.0f); /* Y -> dispara c2, Z en cola */
    GEV_Tick(0.0f); /* Z -> suscriptor */
    CHECK(strcmp(g_log, "Z") == 0);
    CHECK(GEV_Pending() == 0);
    CHECK(GEV_GetStats()->triggerFires == 2);
    GEV_Shutdown();
}

static void test_coste(void) {
    /* contrato: 1000 emisiones + despacho con 32 suscriptores <= 0.05 ms */
    GEVConfig cfg = {0};
    cfg.maxSubscribers = 32;
    GEV_Init(&cfg);
    for (int i = 0; i < 32; i++) GEV_On("carga", cb_count, NULL, i % 4);
    double t0 = now_ms();
    for (int i = 0; i < 1000; i++) {
        GEV_Emit("carga", NULL, 0);
        GEV_Tick(0.0f);
    }
    double t1 = now_ms();
    double average = (t1 - t0) / 1000.0;
    printf("      Emit+Tick medio (32 suscriptores): %.6f ms "
           "(restriccion <= 0.05)\n",
           average);
    CHECK(average < 0.05);
    CHECK(GEV_GetStats()->dispatched == 32000u);
    GEV_Shutdown();
}

int main(void) {
    test_order_and_fifo();
    test_queue_fixed_and_budget();
    test_once();
    test_cooldown_per_suscriptor();
    test_off_real();
    test_chain_doom();
    test_emitnow_profundidad();
    test_payload();
    test_errors();
    test_triggers();
    test_coste();
    printf("gevent oráculo: %d/%d checks ok\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
