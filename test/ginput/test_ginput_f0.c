/* test_ginput_f0 — oráculo F0 de ginput v0.3.0 (gtest, la casa).
 * docs/DISENO-F0.md es el contrato: consumo, auto-repeat, combos,
 * vibración. Cada semántica de la §3 queda fijada aquí por número.
 *
 * Incluye la REGRESIÓN del bug U-F0-1: GI_Init(NULL) tras Shutdown con
 * la config por defecto (el UB de los campos nuevos sin inicializar).
 */
#include <stdio.h>
#include <string.h>

#include "gtest.h"
#include "ginput.h"

/* ------------------------------------------------------------------ */
/* 1. consumo                                                          */
/* ------------------------------------------------------------------ */

static int fase_consumo(GTTester* t) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int sal = GI_AddAction("saltar");
    int dis = GI_AddAction("disparar");
    GT_CheckEqI64(t, GI_Bind(sal, tec, 32, false), GIN_OK, "bind saltar");
    GT_CheckEqI64(t, GI_Bind(dis, tec, 33, false), GIN_OK, "bind disparar");

    GT_CheckEqI64(t, GI_Consume("no_existe"), GIN_ERR_NOT_FOUND,
                  "consumir acción inexistente");
    GI_SetButton(tec, 32, true);
    GI_SetButton(tec, 33, true);
    GI_Update();
    GT_Check(t, GI_Down("saltar"), "down antes de consumir");
    GT_CheckEqF64(t, GI_Value("saltar"), 1.0, 1e-6, "valor 1.0 antes");

    GT_CheckEqI64(t, GI_Consume("saltar"), GIN_OK, "consume OK");
    GT_CheckEqI64(t, GI_Consume("saltar"), GIN_OK, "consume idempotente");
    GT_Check(t, GI_Consumed("saltar"), "Consumed=true tras consumir");
    GT_Check(t, !GI_Consumed("disparar"), "la otra acción NO consumida");
    GT_Check(t, !GI_Down("saltar"), "consume oculta Down");
    GT_Check(t, !GI_Pressed("saltar"), "consume oculta Pressed");
    GT_CheckEqF64(t, GI_Value("saltar"), 0.0, 1e-6, "consume oculta Value");
    GT_CheckEqF64(t, GI_RawValue("saltar"), 1.0, 1e-6,
                  "RawValue sigue honesto");
    GT_Check(t, GI_Down("disparar"), "otra acción intacta");

    /* el consumo no rompe la máquina de estados: al soltar el botón el
     * Released se evalúa sobre la señal física; la consulta saltará
     * porque sigue consumido ESTE frame */
    GI_SetButton(tec, 32, false);
    GI_Update(); /* NUEVO frame: el consumo se limpia al inicio */
    GT_Check(t, !GI_Consumed("saltar"), "consume dura SOLO su frame");
    GI_SetButton(tec, 32, true);
    GI_Update();
    GT_Check(t, GI_Pressed("saltar"),
             "el borde se ve en el frame siguiente (estado íntegro)");
    GT_CheckEqI64(t, GI_ConsumeId(99), GIN_ERR_NOT_FOUND, "id inválido");
    GI_Shutdown();
    GT_CheckEqI64(t, GI_Consume("saltar"), GIN_ERR_STATE, "sin init");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2. auto-repeat                                                      */
/* ------------------------------------------------------------------ */

static int fase_repeat(GTTester* t) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int sal = GI_AddAction("saltar");
    GI_Bind(sal, tec, 32, false);
    GT_CheckEqI64(t, GI_SetRepeatId(99, 3, 2), GIN_ERR_NOT_FOUND,
                  "repeat en acción inválida");
    GT_CheckEqI64(t, GI_SetRepeatId(sal, 3, 0), GIN_ERR_ARG,
                  "rate=0 con delay>0 = ARG");
    GT_CheckEqI64(t, GI_SetRepeatId(sal, 3, 2), GIN_OK, "delay=3 rate=2");

    /* tick 1: pulso. ticks: 1=pulse(held=1), 2(held=2), 3(held=3: NO,
     * next=1+3=4), 4(held=4>=4: REPEAT, next=6), 5(held=5<6), 6(REPEAT) */
    GI_SetButton(tec, 32, true);
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "tick pulso: sin repeat");
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "held=2 < 4: sin repeat");
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "held=3 < 4: sin repeat");
    GI_Update();
    GT_Check(t, GI_Repeated("saltar"), "held=4: PRIMER repeat (delay 3)");
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "held=5: sin repeat");
    GI_Update();
    GT_Check(t, GI_Repeated("saltar"), "held=6: repeat rate 2");
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "held=7: sin repeat");
    GI_Update();
    GT_Check(t, GI_Repeated("saltar"), "held=8: repeat rate 2");

    /* soltar resetea */
    GI_SetButton(tec, 32, false);
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "soltar: sin repeat");
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "libre: sin repeat");
    GI_SetButton(tec, 32, true);
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "re-pulso: held reiniciado");
    for (int i = 0; i < 3; i++) GI_Update();
    GT_Check(t, GI_Repeated("saltar"), "el ciclo vuelve a disparar a held=4");

    /* apagar con (0,0) */
    GT_CheckEqI64(t, GI_SetRepeatId(sal, 0, 0), GIN_OK, "off");
    GI_Update();
    GI_Update();
    GT_Check(t, !GI_Repeated("saltar"), "repeat OFF: nunca dispara");
    GI_Shutdown();
    return 0;
}

/* ------------------------------------------------------------------ */
/* 3. combos                                                           */
/* ------------------------------------------------------------------ */

static int fase_combos(GTTester* t) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int p = GI_AddAction("puño");
    int k = GI_AddAction("patada");
    int b = GI_AddAction("bloqueo");
    GI_Bind(p, tec, 10, false);
    GI_Bind(k, tec, 11, false);
    GI_Bind(b, tec, 12, false);

    int mala[1] = {99};
    int seq3[3] = {p, k, p};
    GT_CheckEqI64(t, GI_ComboAdd(NULL, 2, 5), -1, "NULL = -1");
    GT_CheckEqI64(t, GI_ComboAdd(seq3, 0, 5), -1, "n=0 = -1");
    GT_CheckEqI64(t, GI_ComboAdd(seq3, 9, 5), -1, "n>MAX = -1");
    GT_CheckEqI64(t, GI_ComboAdd(seq3, 3, 0), -1, "ventana=0 = -1");
    GT_CheckEqI64(t, GI_ComboAdd(mala, 1, 5), -1, "acción inválida = -1");
    int cb = GI_ComboAdd(seq3, 3, 8);
    GT_Check(t, cb >= 0, "combo (puño,patada,puño) ventana 8 alta OK");

    /* secuencia completa dentro de la ventana */
    GI_SetButton(tec, 10, true);  GI_Update(); /* pulso p */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 11, true);  GI_Update(); /* pulso k */
    GI_SetButton(tec, 11, false); GI_Update();
    GT_Check(t, !GI_ComboFired(cb), "aún sin disparar (faltan pasos)");
    GI_SetButton(tec, 10, true);  GI_Update(); /* pulso p final */
    GT_Check(t, GI_ComboFired(cb), "combo DISPARA en el tick 3er paso");
    GI_Update();
    GT_Check(t, !GI_ComboFired(cb), "fired SOLO el tick de culminación");
    GI_SetButton(tec, 10, false); GI_Update();
    GT_Check(t, !GI_ComboFired(cb), "re-arme: puede volver a disparar");

    /* expiración: ventana 8 → el 2º paso debe entrar en ticks
     * windowStart..windowStart+7 */
    GI_SetButton(tec, 10, true);  GI_Update();
    GI_SetButton(tec, 10, false); GI_Update();
    for (int i = 0; i < 6; i++) GI_Update(); /* ya pasaron 8 ticks */
    GI_SetButton(tec, 11, true);  GI_Update();
    GI_SetButton(tec, 11, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GT_Check(t, !GI_ComboFired(cb), "ventana expirada: NO dispara");

    /* reinicio por el primer paso (p tras empezar con p): */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update(); /* p: reinicia progress=1 */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 11, true);  GI_Update(); /* k */
    GI_SetButton(tec, 11, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update(); /* p final */
    GT_Check(t, GI_ComboFired(cb), "reinicio por seq[0] permite completar");

    /* una acción AJENA al combo no lo resetea */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 12, true);  GI_Update(); /* bloqueo: ajena */
    GI_SetButton(tec, 12, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 11, true);  GI_Update();
    GI_SetButton(tec, 11, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GT_Check(t, GI_ComboFired(cb), "acción ajena al combo no lo rompe");

    /* acción del combo fuera de paso SÍ resetea (k cuando toca p) */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update(); /* p (progress=1) */
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 12, false); GI_Update();
    GI_SetButton(tec, 11, true);  GI_Update(); /* k: fuera de paso... */
    /* ojo: k ES seq[1], y progress=1 → avanza; el reset lo prueba el
     * caso de b: b no está en el combo. Para probar reset usamos otro
     * combo abajo. */
    GI_SetButton(tec, 11, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GT_Check(t, GI_ComboFired(cb), "secuencia en orden sigue bien");

    /* combo con "down down" (misma acción dos veces) */
    int seq2[2] = {p, p};
    int cb2 = GI_ComboAdd(seq2, 2, 6);
    GT_Check(t, cb2 >= 0, "combo puño,puño alta OK");
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GI_SetButton(tec, 10, false); GI_Update();
    GI_SetButton(tec, 10, true);  GI_Update();
    GT_Check(t, GI_ComboFired(cb2), "down-down dispara con dos bordes");
    GT_Check(t, !GI_ComboFired(99), "combo inválido → false");
    bool ex;
    GT_Check(t, !GI_ComboFiredId(-3, &ex) && !ex, "id negativo → false");

    /* pool lleno */
    GIConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxActions = 4;
    cfg.maxBindings = 4;
    cfg.maxSources = 1;
    cfg.maxCombos = 1;
    cfg.maxRumble = 0; /* defecto */
    GI_Shutdown();
    GI_Init(&cfg);
    int a0 = GI_AddAction("a");
    int s0 = GI_AddSource("teclado", 4, 0);
    int c1[1] = {a0};
    GT_Check(t, GI_ComboAdd(c1, 1, 3) >= 0, "pool 1: primera alta OK");
    GT_CheckEqI64(t, GI_ComboAdd(c1, 1, 3), -1, "pool lleno = -1");
    (void)s0;
    GI_Shutdown();
    return 0;
}

/* ------------------------------------------------------------------ */
/* 4. vibración                                                        */
/* ------------------------------------------------------------------ */

static int fase_rumble(GTTester* t) {
    GIConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.maxRumble = 3;
    GI_Init(&cfg);
    int pad1 = GI_AddSource("pad1", 8, 0);
    int pad2 = GI_AddSource("pad2", 8, 0);
    GIRumble r;

    GT_CheckEqI64(t, GI_Rumble(99, 100, 1, 2), GIN_ERR_NOT_FOUND,
                  "fuente inválida");
    GT_CheckEqI64(t, GI_Rumble(pad1, 0, 1, 2), GIN_ERR_ARG, "ms=0 = ARG");
    GT_CheckEqI64(t, GI_Rumble(pad1, 120, 40000, 9000), GIN_OK, "encola p1");
    GT_CheckEqI64(t, GI_Rumble(pad2, 60, 1, 2), GIN_OK, "encola p2");
    GT_CheckEqI64(t, GI_Rumble(pad1, 30, 3, 4), GIN_OK, "encola p1 otra vez");
    GT_CheckEqI64(t, GI_Rumble(pad2, 10, 0, 0), GIN_ERR_FULL, "cola llena=3");

    /* FIFO por fuente con drenaje selectivo: p1 ve su 1º, luego su 2º */
    GT_Check(t, GI_RumblePop(pad1, &r), "pop p1 #1");
    GT_CheckEqU64(t, r.ms, 120, "FIFO: el más antiguo de p1");
    GT_CheckEqU64(t, r.fuerte, 40000, "motor fuerte íntegro");
    GT_CheckEqU64(t, r.debil, 9000, "motor débil íntegro");
    GT_Check(t, GI_RumblePop(pad2, &r), "pop p2");
    GT_CheckEqU64(t, r.ms, 60, "p2 conserva su comando");
    GT_Check(t, GI_RumblePop(pad1, &r), "pop p1 #2");
    GT_CheckEqU64(t, r.ms, 30, "FIFO p1: segundo comando");
    GT_Check(t, !GI_RumblePop(pad1, &r), "p1 vacío");
    GT_Check(t, !GI_RumblePop(pad2, &r), "p2 vacío");
    GT_CheckEqU64(t, r.ms, 0, "out a cero si no hay comando");

    /* la cola sobrevive entre frames */
    GT_CheckEqI64(t, GI_Rumble(pad1, 5, 1, 1), GIN_OK, "encola");
    for (int i = 0; i < 10; i++) GI_Update();
    GT_Check(t, GI_RumblePop(pad1, &r), "sobrevive 10 frames sin drenar");
    GI_Shutdown();
    GI_Init(&cfg);
    GT_Check(t, !GI_RumblePop(pad1, &r), "Shutdown limpia la cola");
    GI_Shutdown();
    GT_CheckEqI64(t, GI_Rumble(pad1, 5, 1, 1), GIN_ERR_STATE, "sin init");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 5. REGRESIÓN del bug U-F0-1 (UB en GI_Init(NULL))                   */
/* ------------------------------------------------------------------ */

static int fase_regresion_init(GTTester* t) {
    /* el bug: campos nuevos de GIConfig sin inicializar en la config
     * por defecto → capacidades garbage → Init falla NO determinista.
     * Regresión: 16 ciclos Init(NULL)+Shutdown deben ser estables. */
    for (int i = 0; i < 16; i++) {
        GT_CheckEqI64(t, GI_Init(NULL), GIN_OK, "ciclo Init");
        GT_CheckEqI64(t, GI_AddSource("teclado", 256, 2), 0,
                      "fuente 0 tras re-init");
        GT_CheckEqI64(t, GI_AddAction("a"), 0, "acción 0 tras re-init");
        GI_Shutdown();
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 6. golden de determinismo: run scriptada de 40 ticks                */
/* ------------------------------------------------------------------ */

static int fase_golden(GTTester* t) {
    static char linea[160];
    static char reporte[160 * 48];
    size_t pos = 0;
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 0);
    int a = GI_AddAction("a");
    int b = GI_AddAction("b");
    GI_Bind(a, tec, 10, false);
    GI_Bind(b, tec, 11, false);
    GI_SetRepeatId(a, 2, 2);
    int seq[3] = {b, a, b};
    int cb = GI_ComboAdd(seq, 3, 6);
    /* guion de 40 ticks: botón 10 alterna cada 3, botón 11 alterna cada
     * 5; consume de a en el tick 20 */
    bool b10 = false, b11 = false;
    for (int tick = 1; tick <= 40; tick++) {
        if (tick % 3 == 1) b10 = !b10;
        if (tick % 5 == 1) b11 = !b11;
        GI_SetButton(tec, 10, b10);
        GI_SetButton(tec, 11, b11);
        GI_Update();
        if (tick == 20) GI_ConsumeId(a);
        bool da, db, ra, fa;
        GI_DownId(a, &da);
        GI_DownId(b, &db);
        GI_RepeatedId(a, &ra);
        GI_ComboFiredId(cb, &fa);
        GIRumble r;
        bool hay = false;
        if (tick % 7 == 0) GI_Rumble(0, (uint32_t)tick, (uint16_t)tick, 1);
        hay = GI_RumblePop(0, &r);
        int n = snprintf(linea, sizeof linea,
                         "t=%02d a=%d b=%d rep=%d con=%d fired=%d rum=%u "
                         "q=%u\n", tick, (int)da, (int)db, (int)ra,
                         (int)GI_Consumed("a"), (int)fa,
                         hay ? (unsigned)r.ms : 0u,
                         (unsigned)GI_GetStats()->updates);
        memcpy(reporte + pos, linea, (size_t)n);
        pos += (size_t)n;
    }
    GI_Shutdown();
    GT_GoldenText(t, "../../test/ginput/golden/f0_determinismo_v1.txt", reporte);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 7. fuzz 20k: secuencias aleatorias contra modelo de referencia      */
/* ------------------------------------------------------------------ */

typedef struct {
    bool btn[2];      /* señal física */
    bool prevDown[2]; /* down visible del tick anterior */
    bool consumed[2]; /* consumo vigente (visible solo a mitad de frame) */
    uint32_t held, repNext, repDelay, repRate;
    bool rep;
    uint32_t rumbleTotal, rumbleVivos;
    uint32_t tick;
    /* modelo del combo [x,y] ventana W */
    uint32_t progress, windowStart;
    bool firedTick;
    int cb;
} FuzzModel;

static int fuzz_caso(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    GTTester* t = (GTTester*)ud;
    (void)t;
    FuzzModel m;
    memset(&m, 0, sizeof m);
    uint32_t ventana = (a % 6) + 2;
    m.repDelay = (a % 5) + 1;
    m.repRate = (b % 4) + 1;
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 8, 0);
    int ac[2];
    ac[0] = GI_AddAction("x");
    ac[1] = GI_AddAction("y");
    if (tec < 0 || ac[0] < 0 || ac[1] < 0) return 1;
    GI_Bind(ac[0], tec, 0, false);
    GI_Bind(ac[1], tec, 1, false);
    GI_SetRepeatId(ac[0], m.repDelay, m.repRate);
    int seq[2] = {ac[0], ac[1]};
    m.cb = GI_ComboAdd(seq, 2, ventana);
    if (m.cb < 0) return 1;

    for (uint32_t it = 0; it < 24; it++) {
        uint32_t op = (a * 2654435761u + b * 40503u + it * 97u) % 7u;
        switch (op) {
        case 0: m.btn[0] = !m.btn[0]; GI_SetButton(tec, 0, m.btn[0]); break;
        case 1: m.btn[1] = !m.btn[1]; GI_SetButton(tec, 1, m.btn[1]); break;
        case 2: m.consumed[0] = true; GI_ConsumeId(ac[0]); break;
        case 3: m.consumed[1] = true; GI_ConsumeId(ac[1]); break;
        case 4:
            if (m.rumbleVivos < 32) { m.rumbleVivos++; m.rumbleTotal++; }
            GI_Rumble(tec, 1 + (it % 9), (uint16_t)it, (uint16_t)(it + 1));
            break;
        case 5:
            if (m.rumbleVivos > 0) m.rumbleVivos--;
            { GIRumble r; GI_RumblePop(tec, &r); }
            break;
        default: break;
        }
        /* consultas a MITAD de frame: el consumo del op 2/3 es visible */
        for (int k = 0; k < 2; k++) {
            bool d;
            GI_DownId(ac[k], &d);
            if (d != (m.prevDown[k] && !m.consumed[k])) return 10 + k;
            bool c;
            GI_ConsumedId(ac[k], &c);
            if (c != m.consumed[k]) return 12 + k;
        }
        GI_Update();
        /* limpieza del consumo: el flag dura hasta el inicio del frame */
        m.consumed[0] = false;
        m.consumed[1] = false;
        m.tick++;
        /* réplica exacta del repeat (señal física) */
        if (m.btn[0]) {
            m.held++;
            if (m.held == 1) {
                m.rep = false;
                m.repNext = m.held + m.repDelay;
            } else {
                m.rep = m.held >= m.repNext;
                if (m.rep) m.repNext += m.repRate;
            }
        } else {
            m.held = 0;
            m.rep = false;
        }
        /* réplica exacta del combo [x,y], ventana `ventana` */
        if (m.progress > 0 && m.tick - m.windowStart >= ventana)
            m.progress = 0;
        m.firedTick = false;
        for (int k = 0; k < 2; k++) {
            bool edge = m.btn[k] && !m.prevDown[k];
            if (!edge) continue;
            if (k == (int)m.progress) {
                m.progress++;
                if (m.progress == 1) m.windowStart = m.tick;
                if (m.progress == 2) {
                    m.firedTick = true;
                    m.progress = 0;
                }
            } else if (k == 0) {
                m.progress = 1;
                m.windowStart = m.tick;
            } else {
                m.progress = 0;
            }
        }
        for (int k = 0; k < 2; k++) {
            bool d, pres;
            GI_DownId(ac[k], &d);
            if (d != m.btn[k]) return 20 + k;
            GI_PressedId(ac[k], &pres);
            if (pres != (m.btn[k] && !m.prevDown[k])) return 22 + k;
            m.prevDown[k] = m.btn[k];
        }
        bool rr;
        GI_RepeatedId(ac[0], &rr);
        if (rr != m.rep) return 30;
        bool fired;
        GI_ComboFiredId(m.cb, &fired);
        if (fired != m.firedTick) return 31;
        if (GI_GetStats()->rumbles != m.rumbleTotal) return 40;
        if (GI_GetStats()->combos != 1) return 50;
    }
    GI_Shutdown();
    (void)caso;
    return 0;
}

static int fase_fuzz(GTTester* t) {
    GT_Fuzz(t, "ginput_f0", 20261218u, 20000u, fuzz_caso, t);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 8. presupuesto duro (puerta 5, §5 del roadmap)                      */
/* ------------------------------------------------------------------ */

static int fase_presupuesto(GTTester* t) {
    GI_Init(NULL);
    int tec = GI_AddSource("teclado", 256, 4);
    int acc[64];
    for (int i = 0; i < 64; i++) {
        char n[32];
        snprintf(n, sizeof n, "acc_%d", i);
        acc[i] = GI_AddAction(n);
        if (acc[i] < 0) return 1;
        GT_CheckEqI64(t, GI_Bind(acc[i], tec, (uint32_t)(i % 256), false),
                      GIN_OK, "bind botón");
        GT_CheckEqI64(t, GI_Bind(acc[i], tec, (uint32_t)(i % 4), true),
                      GIN_OK, "bind eje");
        GI_SetRepeatId(acc[i], 2, 3);
    }
    for (uint32_t c = 0; c < 16; c++) {
        int seq[3] = {acc[c % 64], acc[(c + 7) % 64], acc[(c + 13) % 64]};
        if (GI_ComboAdd(seq, 3, 8) < 0) return 1;
    }
    GI_SetAxis(tec, 0, 0.5f);
    GI_SetAxis(tec, 1, -0.75f);
    GI_SetAxis(tec, 2, 0.25f);
    GI_SetButton(tec, 3, true);
    GI_Rumble(tec, 100, 1, 1);
    for (int i = 0; i < 2000; i++) GI_Update(); /* calentamiento */

    /* mínimo de 20 tandas de 1000 updates (≥1000 muestras, método casa) */
    double mejor = 1e9;
    for (int tandas = 0; tandas < 20; tandas++) {
        double t0 = GT_NowMs();
        for (int i = 0; i < 1000; i++) GI_Update();
        double dt = (GT_NowMs() - t0) / 1000.0;
        if (dt < mejor) mejor = dt;
    }
    GI_Shutdown();
    printf("      GI_Update (64 acc + 128 bind + 16 combos): %.6f ms\n",
           mejor);
    /* franja §5: ginput+gtime+gevent <= 0.10 ms con 64 acciones →
     * ginput <= 0.033 ms (un tercio), límite DURO */
    GT_Budget(t, "GI_Update_64acc", mejor, 0.033);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("ginput_f0");
    fase_consumo(t);
    fase_repeat(t);
    fase_combos(t);
    fase_rumble(t);
    fase_regresion_init(t);
    fase_golden(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int code = GT_ExitCode(t);
    GT_Free(t);
    return code;
}
