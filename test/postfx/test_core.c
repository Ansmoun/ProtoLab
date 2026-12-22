// test_core.c — tests deterministas del nucleo de Post-proceso (sin GPU):
// orden canonico, presupuesto con degradacion, presets, coste.

#define _POSIX_C_SOURCE 199309L

#include "../../modules/postfx/src/rlp.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fails++; \
    printf("FALLO: %s (linea %d)\n", msg, __LINE__); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 1e-6)

static double wall_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

int main(void)
{
    RLP_Eff e;

    // --- orden canonico (Add inserta en su sitio) -----------------------------
    RLP_Init();
    int a = RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);   // fuera de orden a proposito
    int b = RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
    int c = RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_MID);
    int d = RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
    CHECK(a == RLP_SCANLINE && b == RLP_QUANTIZE && c == RLP_VIGNETTE && d == RLP_DITHER,
          "Add devuelve el id por tipo");
    CHECK(RLP_N() == 4, "4 efectos declarados");
    int order_ok = 1;
    for (int i = 0; i < RLP_N(); i++) {
        RLP_Get(i, &e);
        if (e.type != i) order_ok = 0;    // el id del tipo = su posicion canonica
    }
    CHECK(order_ok, "cadena en orden canonico (palette,quant,dither,scanline,vignette)");
    RLP_Get(RLP_QUANTIZE, &e);
    CHECK(NEAR(e.intensity, 0.8f) && e.priority == RLP_PRI_HIGH, "intensidad y prioridad guardadas");

    // --- duplicado: actualiza, no duplica -------------------------------------
    RLP_Add(RLP_DITHER, 0.7f, RLP_PRI_HIGH);
    CHECK(RLP_N() == 4, "un efecto por tipo (sin duplicados)");
    RLP_Get(RLP_DITHER, &e);
    CHECK(NEAR(e.intensity, 0.7f), "duplicado actualiza intensidad");

    // --- presupuesto: degrada LOW primero, a igual prioridad el mas caro ------
    RLP_Tick();
    CHECK(RLP_ActiveN() == 4 && NEAR(RLP_BudgetUsed(), 0.02f + 0.03f + 0.01f + 0.01f),
          "sin presupuesto: todos activos");
    RLP_SetBudget(0.06f);                  // suma 0.07: sobra 0.01
    RLP_Tick();
    CHECK(RLP_ActiveN() == 3, "presupuesto 0.06: se apaga uno");
    RLP_Get(RLP_SCANLINE, &e);             // scanline es MID: debe caer primero
    CHECK(e.active == 0, "cae el de prioridad MID (scanline)");
    RLP_Get(RLP_DITHER, &e);
    CHECK(e.active == 1, "sobrevive el HIGH barato");
    CHECK(NEAR(RLP_BudgetUsed(), 0.06f), "uso = presupuesto");

    // a igual prioridad, cae el de mayor peso
    RLP_Shutdown();
    RLP_Init();
    RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);      // 0.03
    RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);    // 0.02
    RLP_SetWeight(RLP_DITHER, 0.05f);             // el dither ahora pesa mas
    RLP_SetBudget(0.02f);
    RLP_Tick();
    RLP_Get(RLP_DITHER, &e);
    CHECK(e.active == 0, "a igual prioridad cae el mas caro (dither 0.05)");
    RLP_Get(RLP_QUANTIZE, &e);
    CHECK(e.active == 1, "sobrevive el barato (quantize 0.02)");

    // intensidad 0 = apagado (parametrizacion, no todo-o-nada)
    RLP_Shutdown();
    RLP_Init();
    RLP_Add(RLP_VIGNETTE, 0.0f, RLP_PRI_MID);
    RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
    RLP_Tick();
    CHECK(RLP_ActiveN() == 1, "intensidad 0 no corre");

    // --- presets de calidad ----------------------------------------------------
    RLP_Shutdown();
    RLP_Init();
    RLP_SetQuality(1);
    RLP_Tick();
    CHECK(RLP_ActiveN() == 2, "calidad 1: cuantizar+dither");
    RLP_SetQuality(3);
    RLP_Tick();
    CHECK(RLP_N() == 5, "calidad 3: la cadena completa");
    RLP_SetQuality(0);
    RLP_Tick();
    CHECK(RLP_ActiveN() == 0, "calidad 0: post apagado");

    // --- toggle EN VIVO (M3-4) + bloom -----------------------------------------
    RLP_Shutdown();
    RLP_Init();
    int bloom = RLP_Add(RLP_BLOOM, 0.7f, RLP_PRI_LOW);   // peso 0.15: caro
    int vineta = RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_MID); // peso 0.01
    RLP_Tick();
    CHECK(RLP_N() == 2, "bloom+vineta declarados");
    CHECK(RLP_ActiveN() == 2, "ambos corren sin presupuesto");
    RLP_SetActive(bloom, 0);                             // toggle a mano
    RLP_Tick();
    CHECK(RLP_ActiveN() == 1, "bloom apagado EN VIVO: 1 activo");
    RLP_Get(RLP_BLOOM, &e);
    CHECK(e.on == 0 && NEAR(e.intensity, 0.7f), "toggle no toca intensidad");
    RLP_SetActive(bloom, 1);                             // vuelve sin re-declarar
    RLP_Tick();
    CHECK(RLP_ActiveN() == 2, "bloom re-encendido EN VIVO");

    // toggle EN VIVO de la vineta (A4: bloom+vignette toggle en vivo)
    RLP_SetActive(vineta, 0);
    RLP_Tick();
    CHECK(RLP_ActiveN() == 1, "vineta apagada EN VIVO: solo bloom");
    RLP_Get(RLP_VIGNETTE, &e);
    CHECK(e.on == 0 && NEAR(e.intensity, 0.4f), "toggle de vineta no toca intensidad");
    RLP_SetActive(vineta, 1);
    RLP_Tick();
    CHECK(RLP_ActiveN() == 2, "vineta re-encendida EN VIVO");

    // bloom caro + presupuesto: el sacrificio lo mata primero (PRI_LOW)
    RLP_SetBudget(0.10f);                                // 0.15 > 0.10
    RLP_Tick();
    RLP_Get(RLP_BLOOM, &e);
    CHECK(e.active == 0, "presupuesto apaga bloom (0.15 > 0.10)");
    RLP_Get(RLP_VIGNETTE, &e);
    CHECK(e.active == 1, "la vineta barata sobrevive");
    // y el toggle a mano gana al presupuesto: bloom off => presupuesto sobra
    RLP_SetActive(bloom, 0);
    RLP_Tick();
    CHECK(NEAR(RLP_BudgetUsed(), 0.01f), "bloom off: presupuesto usado 0.01");
    RLP_SetActive(bloom, 1);
    RLP_Tick();
    CHECK(NEAR(RLP_BudgetUsed(), 0.01f), "bloom on: degradado otra vez (0.01)");

    // determinismo del toggle: la cadena es funcion del estado, ×2 idéntico
    RLP_Shutdown();
    RLP_Init();
    RLP_Add(RLP_BLOOM, 0.7f, RLP_PRI_LOW);
    RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
    RLP_SetBudget(0.10f);
    RLP_Tick();
    int f1 = RLP_ActiveN(); float u1 = RLP_BudgetUsed();
    RLP_Tick();
    int f2 = RLP_ActiveN(); float u2 = RLP_BudgetUsed();
    CHECK(f1 == f2 && NEAR(u1, u2), "cadena ×2 idéntica (M3-4/R10 espíritu)");

    // --- coste propio (restriccion: <= 0.01 ms por Tick) -----------------------
    RLP_Shutdown();
    RLP_Init();
    RLP_SetQuality(3);
    RLP_SetBudget(0.06f);
    const int FRAMES = 100000;
    double t0 = wall_ms();
    for (int f = 0; f < FRAMES; f++) RLP_Tick();
    double perTick = (wall_ms() - t0) / (double)FRAMES;
    CHECK(perTick < 0.01, "coste: Tick < 0.01 ms");
    printf("coste medido: %.6f ms/Tick (%d ticks)\n", perTick, FRAMES);

    RLP_Shutdown();
    printf("%d/%d checks ok\n", g_checks - g_fails, g_checks);
    return g_fails ? 1 : 0;
}
