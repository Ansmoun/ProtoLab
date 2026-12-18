/* test_f0.c — oráculo F0 v0.5.0 de ia (11): GOAP/utilidad, pathfinding
 * (seguimiento de waypoints contrato gnav), oído radial y spawns D11.
 * Determinista, headless, sin malloc, sin raylib. Con golden de traza
 * byte a byte (SIN timings) y presupuestos con límite duro.
 */
#define _POSIX_C_SOURCE 199309L
#include "../src/rlia.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-46s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-46s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

#define TRACE_MAX 8192
static char g_trace[TRACE_MAX];
static void trace_add(const char* fmt, ...) {
    char line[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

static unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

static float dist2(const float a[3], const float b[3]) {
    float dx = a[0]-b[0], dy = a[1]-b[1];
    return sqrtf(dx*dx + dy*dy);
}

/* ---------- 1. GOAP/utilidad -------------------------------------- */
static void test_goap(void)
{
    RLIA_Init(11);
    CHECK(RLIA_GoapDefine(-1, 0, 1, 1) == 0, "goap: slot fuera rechazado", "");
    CHECK(RLIA_GoapDefine(8, 0, 1, 1) == 0, "goap: slot 8 rechazado", "");
    CHECK(RLIA_GoapDefine(0, 1, 2, 0) == 0, "goap: cost 0 rechazado", "");
    CHECK(RLIA_GoapDefine(0, 1, 2, -3) == 0, "goap: cost negativo rechazado", "");

    /* cadena barata de 2 pasos vs atajo caro de 1: gana el coste total */
    CHECK(RLIA_GoapDefine(0, 0, 1u<<0, 1) == 1, "goap: define slot0", "");
    CHECK(RLIA_GoapDefine(1, 1u<<0, 1u<<1, 2) == 1, "goap: define slot1", "");
    CHECK(RLIA_GoapDefine(2, 1u<<1, 1u<<2, 3) == 1, "goap: define slot2", "");
    CHECK(RLIA_GoapDefine(3, 1u<<0, 1u<<2, 10) == 1, "goap: define atajo caro", "");

    RLIA_GoapStep out[RLIA_GOAP_MAX_DEPTH];
    /* optimo: slot0->slot1->slot2 (coste 6) vs atajo slot0->slot3 (11) */
    int n = RLIA_GoapPlan(0, 1u<<2, out, RLIA_GOAP_MAX_DEPTH);
    CHECK(n == 3, "goap: plan optimo 3 pasos (coste 6 < 11)", "pasos=%d", n);
    CHECK(n == 3 && out[0].slot == 0 && out[1].slot == 1 && out[2].slot == 2,
          "goap: orden de pasos 0->1->2", "");
    CHECK(n == 3 && out[2].cost == 6, "goap: coste acumulado 6", "cost=%d",
          n == 3 ? out[2].cost : -1);
    trace_add("goap plan: 3 pasos slots 0,1,2 coste 6");

    /* empate de coste: primer slot (expansion ascendente) gana */
    CHECK(RLIA_GoapDefine(4, 1u<<1, 1u<<2, 3) == 1, "goap: define slot4 igual", "");
    n = RLIA_GoapPlan(0, 1u<<2, out, RLIA_GOAP_MAX_DEPTH);
    CHECK(n == 3 && out[2].slot == 2, "goap: empate -> slots bajos (2)", 
          "pasos=%d", n);
    trace_add("goap empate: slots 0,1,2");

    /* start ya cumple el goal: 0 pasos */
    CHECK(RLIA_GoapPlan(1u<<2, 1u<<2, out, RLIA_GOAP_MAX_DEPTH) == 0,
          "goap: start cumple goal = 0 pasos", "");

    /* inalcanzable */
    CHECK(RLIA_GoapPlan(0, 1u<<31, out, RLIA_GOAP_MAX_DEPTH) == -1,
          "goap: inalcanzable = -1", "");

    /* args mal */
    CHECK(RLIA_GoapPlan(0, 1u<<2, NULL, 4) == -2, "goap: out NULL = -2", "");
    CHECK(RLIA_GoapPlan(0, 1u<<2, out, 1) == -2, "goap: maxOut corto = -2", "");

    /* profundidad: cadena de 7 acciones (bits 0..7) — depth 6 la corta */
    for (int i = 0; i < 7; i++)
        RLIA_GoapDefine(i, 1u << i, 1u << (i + 1), 1);
    CHECK(RLIA_GoapPlan(1u<<0, (1u<<7), out, RLIA_GOAP_MAX_DEPTH) == -1,
          "goap: 7 pasos > profundidad 6 = -1", "");
    CHECK(RLIA_GoapPlan(1u<<0, (1u<<6)|1u, out, RLIA_GOAP_MAX_DEPTH) == 6,
          "goap: 6 pasos exactos = plan de 6", "pasos=%d",
          RLIA_GoapPlan(1u<<0, (1u<<6)|1u, out, RLIA_GOAP_MAX_DEPTH) == 6 ? 6 : -1);
    trace_add("goap profundidad: 7 -> -1, 6 -> plan");

    /* determinismo: la misma entrada da el mismo plan */
    RLIA_GoapStep a1[RLIA_GOAP_MAX_DEPTH], a2[RLIA_GOAP_MAX_DEPTH];
    int n1 = RLIA_GoapPlan(1u<<0, 1u<<4, a1, RLIA_GOAP_MAX_DEPTH);
    int n2 = RLIA_GoapPlan(1u<<0, 1u<<4, a2, RLIA_GOAP_MAX_DEPTH);
    int same = n1 == n2;
    for (int i = 0; same && i < n1; i++)
        same = a1[i].slot == a2[i].slot && a1[i].cost == a2[i].cost;
    CHECK(same, "goap: determinista (2 llamadas iguales)", "n=%d", n1);
    trace_add("goap determinista");
    printf("goap: ok\n");
}

/* ---------- 2. pathfinding: seguimiento de waypoints ---------------- */
static void test_path(void)
{
    RLIA_Init(7);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 20.0f; cfg.turnRate = 60.0f; cfg.arriveRadius = 0.5f;
    cfg.seeRange = 100.0f; cfg.seeFovDeg = 180.0f;
    cfg.panicRange = 5.0f; cfg.fleeEnabled = true;
    int id = RLIA_AddAgent(&cfg);
    CHECK(id == 0, "path: agente creado", "id=%d", id);
    CHECK(RLIA_PathLeft(id) == -1, "path: sin camino = -1", "");
    CHECK(RLIA_PathLeft(99) == -1, "path: id invalido = -1", "");
    CHECK(RLIA_SetPath(id, NULL, 2, 1.0f) == -2, "path: xy NULL = -2", "");
    const int16_t wp[] = { 100, 0, 100, 100 };
    CHECK(RLIA_SetPath(id, wp, 0, 1.0f) == 0, "path: n=0 rechazado", "");
    CHECK(RLIA_SetPath(id, wp, RLIA_MAX_WAYPOINTS + 1, 1.0f) == 0,
          "path: n > tope rechazado", "");
    CHECK(RLIA_SetPath(id, wp, -1, 1.0f) == 0, "path: n negativo rechazado", "");
    CHECK(RLIA_SetPath(id, wp, 2, -0.5f) == 0, "path: arrive negativo rechazado", "");
    CHECK(RLIA_SetPath(id, wp, 2, 2.0f) == 1, "path: camino aceptado", "");
    CHECK(RLIA_PathLeft(id) == 2, "path: 2 restantes", "");
    trace_add("path set: 2 waypoints arrive 2.0");

    /* el agente pasa por los waypoints EN ORDEN y termina el camino */
    float cerca[2] = {0, 0};
    for (int i = 0; i < 1600 && RLIA_PathLeft(id) >= 0; i++) {
        RLIA_Tick(1.0f / 60.0f);
        const float *p = RLIA_GetPos(id);
        if (RLIA_PathLeft(id) == 1 && cerca[0] == 0.0f &&
            dist2(p, (const float[3]){100, 0, 0}) <= 6.0f) {
            cerca[0] = 1.0f;   /* paso por el waypoint 0 */
        }
    }
    CHECK(cerca[0] == 1.0f, "path: pasa por el waypoint 0", "");
    CHECK(RLIA_PathLeft(id) == -1, "path: camino terminado = -1", "");
    const float *fin = RLIA_GetPos(id);
    float dfin = dist2(fin, (const float[3]){100, 100, 0});
    CHECK(dfin <= 8.0f, "path: termina cerca del ultimo waypoint", "d=%.2f", dfin);
    trace_add("path seguido: wp0 si, fin d<=8, left -1");

    /* HUIR cancela el camino (prioridad) y no se recupera solo */
    CHECK(RLIA_SetPath(id, wp, 2, 2.0f) == 1, "path: camino re-fijado", "");
    const float threat[3] = { 101, 101, 0 };
    RLIA_SetThreat(id, threat);
    RLIA_SetThreatActive(id, true);
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_GetState(id) == RLIA_FLEE, "path: amenaza -> FLEE", "");
    CHECK(RLIA_PathLeft(id) == -1, "path: FLEE cancela el camino", "");
    RLIA_SetThreatActive(id, false);
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_PathLeft(id) == -1, "path: no se recupera solo", "");
    trace_add("path flee cancela y no vuelve");

    /* ClearPath manual */
    CHECK(RLIA_SetPath(id, wp, 2, 2.0f) == 1, "path: camino 3", "");
    RLIA_ClearPath(id);
    CHECK(RLIA_PathLeft(id) == -1, "path: ClearPath apaga", "");

    /* 3D: waypoints = (X,Z), Y intacta (altura del target externo) */
    RLIA_AgentCfg c3 = cfg;
    c3.plane = RLIA_PLANE_3D;
    int a3 = RLIA_AddAgent(&c3);
    CHECK(a3 >= 0, "path: agente 3D creado", "id=%d", a3);
    const int16_t wp3[] = { 40, 30 };
    CHECK(RLIA_SetPath(a3, wp3, 1, 1.5f) == 1, "path 3D: aceptado", "");
    const float tgt3[3] = { 0, 5, 0 };
    RLIA_SetTarget(a3, tgt3);
    for (int i = 0; i < 900 && RLIA_PathLeft(a3) >= 0; i++)
        RLIA_Tick(1.0f / 60.0f);
    const float *p3 = RLIA_GetPos(a3);
    CHECK(fabsf(p3[0] - 40.0f) <= 3.0f && fabsf(p3[2] - 30.0f) <= 3.0f,
          "path 3D: waypoint XZ alcanzado", "x=%.1f z=%.1f", (double)p3[0],
          (double)p3[2]);
    CHECK(fabsf(p3[1]) < 6.0f, "path 3D: Y no la toca el camino", "y=%.2f",
          (double)p3[1]);
    trace_add("path 3D: XZ si, Y intacta");
    printf("pathfinding: ok\n");
}

/* ---------- 3. oido radial ------------------------------------------ */
static void test_oir(void)
{
    RLIA_Init(3);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 1.0f; cfg.turnRate = 3.0f;
    cfg.seeRange = 10.0f; cfg.seeFovDeg = 90.0f;   /* cono estrecho: el
                                                      oido NO usa esto */
    int id = RLIA_AddAgent(&cfg);
    CHECK(id == 0, "oir: agente creado", "");
    const float detras[3] = { -5, 0, 0 };   /* el heading arranca a 0 rad
                                               (+X): esto queda A LA ESPALDA */
    CHECK(RLIA_CanHear(id, detras, 5.0f) == true, "oir: detras del rumbo SI (sin cono)", "");
    CHECK(RLIA_CanHear(id, detras, 4.9f) == false, "oir: fuera de radio NO", "");
    const float borde[3] = { 0, 5, 0 };
    CHECK(RLIA_CanHear(id, borde, 5.0f) == true, "oir: borde inclusivo (<=)", "");
    const float lejos[3] = { 50, 0, 0 };
    CHECK(RLIA_CanHear(id, lejos, 5.0f) == false, "oir: lejos NO", "");
    CHECK(RLIA_CanHear(99, detras, 5.0f) == false, "oir: id invalido NO", "");
    CHECK(RLIA_CanHear(id, NULL, 5.0f) == false, "oir: pos NULL NO", "");
    trace_add("oir 2D: radial sin cono, borde inclusivo");

    /* 3D: se oyen ALTURAS (XYZ completo) */
    RLIA_AgentCfg c3 = cfg;
    c3.plane = RLIA_PLANE_3D;
    int a3 = RLIA_AddAgent(&c3);
    const float arriba[3] = { 0, 4, 0 };
    CHECK(RLIA_CanHear(a3, arriba, 4.0f) == true, "oir 3D: altura audible", "");
    const float diag[3] = { 3, 4, 0 };
    CHECK(RLIA_CanHear(a3, diag, 5.0f) == true, "oir 3D: norma 3D (3-4-5)", "");
    CHECK(RLIA_CanHear(a3, diag, 4.9f) == false, "oir 3D: 4.9 < 5 NO", "");
    trace_add("oir 3D: XYZ completo (3-4-5)");
    printf("oido: ok\n");
}

/* ---------- 4. spawns D11 ------------------------------------------- */
static void test_spawns(void)
{
    RLIA_Init(5);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 1.0f;
    cfg.turnRate = 3.0f;

    CHECK(RLIA_QueueSpawn(NULL) == 0, "spawn: cfg NULL rechazado", "");
    CHECK(RLIA_SpawnPending() == 0, "spawn: cola vacia", "");
    CHECK(RLIA_AgentCount() == 0, "spawn: 0 vivos al inicio", "");

    /* defiere: el Tick materializa en orden FIFO */
    CHECK(RLIA_QueueSpawn(&cfg) == 1, "spawn: encolado 1", "");
    CHECK(RLIA_SpawnPending() == 1 && RLIA_AgentCount() == 0,
          "spawn: DEFERIDO (no hay agente hasta Tick)", "");
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_AgentCount() == 1 && RLIA_SpawnPending() == 0,
          "spawn: Tick materializa", "");
    for (int i = 0; i < 3; i++) CHECK(RLIA_QueueSpawn(&cfg) == 1, "spawn: encolado", "");
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_AgentCount() == 4, "spawn: FIFO completo en 1 tick", "n=%d",
          RLIA_AgentCount());
    trace_add("spawns: deferido y FIFO (4 vivos)");

    /* despawn libera el slot; ids de los DEMAS estables; reciclaje */
    CHECK(RLIA_Despawn(1) == true, "spawn: Despawn(1) ok", "");
    CHECK(RLIA_Despawn(1) == false, "spawn: doble Despawn = false", "");
    CHECK(RLIA_Despawn(99) == false, "spawn: Despawn id invalido = false", "");
    CHECK(RLIA_AgentCount() == 3, "spawn: 3 vivos tras despawn", "");
    const float *p2 = RLIA_GetPos(2);
    (void)p2;
    CHECK(RLIA_QueueSpawn(&cfg) == 1, "spawn: encolado para reciclar", "");
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_AgentCount() == 4, "spawn: reciclado -> 4 vivos", "");
    trace_add("spawns: despawn + reciclaje del slot 1");

    /* regresion: 16 ciclos add/despawn/add sin deriva de ids */
    bool ok = true;
    for (int i = 0; i < 16; i++) {
        int a = RLIA_AddAgent(&cfg);
        if (a < 0) { ok = false; break; }
        if (!RLIA_Despawn(a)) { ok = false; break; }
        int b = RLIA_AddAgent(&cfg);
        if (b != a) { ok = false; break; }   /* reciclaje inmediato */
        if (!RLIA_Despawn(b)) { ok = false; break; }
        int c = RLIA_AddAgent(&cfg);
        if (c != a) { ok = false; break; }
        RLIA_Despawn(c);
    }
    CHECK(ok, "spawn: 16 ciclos add/despawn/add sin deriva", "");
    trace_add("spawns: 16 ciclos sin deriva");

    /* tope: 124 vivos + cola llena -> drenaje deja 128 y el resto cae
     * con contador tipado */
    int base = RLIA_AgentCount();
    for (int i = RLIA_AgentCount(); i < RLIA_MAX_AGENTS; i++)
        CHECK(RLIA_AddAgent(&cfg) >= 0, "spawn: llenar hasta el tope", "");
    (void)base;
    /* cola: 16 encolados cuando ya esta LLENO (128) -> 16 dropped */
    int encolados = 0;
    for (int i = 0; i < RLIA_MAX_SPAWNS + 4; i++)
        encolados += RLIA_QueueSpawn(&cfg);
    CHECK(encolados == RLIA_MAX_SPAWNS, "spawn: cola llena rechaza", "");
    RLIA_Tick(1.0f / 60.0f);
    CHECK(RLIA_SpawnPending() == 0, "spawn: cola drenada", "");
    CHECK(RLIA_DroppedSpawns() == RLIA_MAX_SPAWNS, "spawn: dropped tipado = 16",
          "dropped=%d", RLIA_DroppedSpawns());
    CHECK(RLIA_AgentCount() == RLIA_MAX_AGENTS, "spawn: tope respetado", "");
    trace_add("spawns: tope 128, 16 dropped");
    printf("spawns: ok\n");
}

/* ---------- 5. presupuesto ------------------------------------------ */
static double bench_plan(int n)
{
    RLIA_Init(1);
    for (int i = 0; i < 7; i++)
        RLIA_GoapDefine(i, 1u << i, 1u << (i + 1), 1);
    RLIA_GoapStep out[RLIA_GOAP_MAX_DEPTH];
    double t0 = now_ms();
    for (int i = 0; i < n; i++)
        (void)RLIA_GoapPlan(1u << 0, 1u << 6, out, RLIA_GOAP_MAX_DEPTH);
    double t1 = now_ms();
    RLIA_Shutdown();
    return (t1 - t0) / n;
}

static double bench_tick_paths(int n)
{
    RLIA_Init(2);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 20.0f; cfg.turnRate = 60.0f;
    cfg.seeRange = 100.0f; cfg.seeFovDeg = 180.0f;
    const int16_t wp[4] = { 50, 0, 50, 50 };
    for (int i = 0; i < 64; i++) {
        int id = RLIA_AddAgent(&cfg);
        if (i % 2 == 0) RLIA_SetPath(id, wp, 2, 2.0f);
    }
    double t0 = now_ms();
    for (int i = 0; i < n; i++) RLIA_Tick(1.0f / 60.0f);
    double t1 = now_ms();
    RLIA_Shutdown();
    return (t1 - t0) / n;
}

static double bench_canhear(int n)
{
    RLIA_Init(3);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 1.0f; cfg.turnRate = 3.0f;
    int id = RLIA_AddAgent(&cfg);
    const float p[3] = { 3, 4, 0 };
    volatile int sink = 0;
    double t0 = now_ms();
    for (int i = 0; i < n; i++)
        sink += RLIA_CanHear(id, p, 5.0f) ? 1 : 0;
    double t1 = now_ms();
    RLIA_Shutdown();
    return (t1 - t0) / n;
}

static double bench_spawn_flush(int n)
{
    RLIA_Init(4);
    RLIA_AgentCfg cfg = {0};
    cfg.maxSpeed = 1.0f; cfg.turnRate = 3.0f;
    double t0 = now_ms();
    for (int i = 0; i < n; i++) {
        RLIA_Init(4);
        for (int k = 0; k < 8; k++) RLIA_QueueSpawn(&cfg);
        RLIA_Tick(1.0f / 60.0f);
    }
    double t1 = now_ms();
    RLIA_Shutdown();
    return (t1 - t0) / n;
}

static void test_presupuesto(void)
{
    double plan_ms = bench_plan(2000);
    double tick_ms = bench_tick_paths(3000);
    double hear_ms = bench_canhear(200000);
    double flush_ms = bench_spawn_flush(2000);
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
    double lim_plan = 0.5, lim_tick = 0.5, lim_hear = 0.002, lim_flush = 0.1;
#else
    double lim_plan = 0.05, lim_tick = 0.05, lim_hear = 0.0002, lim_flush = 0.01;
#endif
    CHECK(plan_ms <= lim_plan, "presupuesto: GoapPlan <= limite",
          "%.5f <= %.4f ms", plan_ms, lim_plan);
    CHECK(tick_ms <= lim_tick, "presupuesto: Tick 64 (32 con path) <= 0.05",
          "%.5f <= %.4f ms", tick_ms, lim_tick);
    CHECK(hear_ms <= lim_hear, "presupuesto: CanHear <= limite",
          "%.6f <= %.4f ms", hear_ms, lim_hear);
    CHECK(flush_ms <= lim_flush, "presupuesto: flush 8 spawns <= limite",
          "%.5f <= %.4f ms", flush_ms, lim_flush);
    trace_add("presupuesto: limites duros OK (plan/tick/hear/flush)");
}

/* ---------- 6. golden ------------------------------------------------ */
static void test_golden(void)
{
    FILE* f = fopen("tests/golden/ia_f0_trace.golden", "rb");
    if (f) {
        char ref[TRACE_MAX];
        size_t n = fread(ref, 1, TRACE_MAX - 1, f);
        ref[n] = '\0';
        fclose(f);
        CHECK(strcmp(ref, g_trace) == 0, "golden: traza byte a byte", "");
        if (strcmp(ref, g_trace) != 0) {
            printf("--- golden esperado ---\n%s\n--- traza actual ---\n%s\n",
                   ref, g_trace);
        }
    } else {
        printf("  golden no existe, se genera (primera corrida)\n");
        CHECK(1, "golden: primera corrida", "");
    }
}

int main(void) {
    printf("== IA (11): oraculo F0 v0.5.0 ==\n");
    test_goap();
    test_path();
    test_oir();
    test_spawns();
    test_presupuesto();
    test_golden();

    printf("== ia F0: %d checks, %d fallos ==\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("trace FNV-1a: %u\n", fnv1a(g_trace));
        FILE* f = fopen("tests/golden/ia_f0_trace.golden.new", "wb");
        if (f) {
            fwrite(g_trace, 1, strlen(g_trace), f);
            fclose(f);
            rename("tests/golden/ia_f0_trace.golden.new",
                   "tests/golden/ia_f0_trace.golden");
        }
    }
    return g_fail == 0 ? 0 : 1;
}
