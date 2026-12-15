/* ganchos — demo del módulo 20 (sin ventana: un punto de enganche es
 * matemática; la demo demuestra el ciclo completo que un juego necesita).
 *
 * Fases:
 *   1. tabla de datos: un coche se declara con GADef[], no con código
 *   2. jerarquía viva: el chasis se mueve y gira, las ruedas viajan pegadas
 *   3. slots: alerón y antena en el MISMO ancla, acoplamiento rígido exacto
 *   4. retardo: la bufanda/premio cuelga con damp y converge (sin física)
 *   5. escala: pieza sobre un modelo gigante, con y sin compensación
 *   6. 2D: la misma tabla alimenta un HUD (cañón sobre sprite girado)
 *   7. coste: Resolve de 128 anclas + 128 acoplamientos <= 0.05 ms
 *
 * make demo && build/demo_ganchos
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ganchos.h"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", nombre);
    if (ok) g_fases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static GAVec3 v3(float x, float y, float z) {
    GAVec3 v = {x, y, z};
    return v;
}

static GAVec3 v3s(float s) {
    return v3(s, s, s);
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static bool nearv(GAVec3 a, GAVec3 b, float eps) {
    return nearf(a.x, b.x, eps) && nearf(a.y, b.y, eps) &&
           nearf(a.z, b.z, eps);
}

int main(void) {
    printf("== ganchos %s — demo ==\n\n", GANCHOS_VERSION);

    /* ---- fase 1: la tabla de datos del coche -------------------------- */
    /* chasis (hospedador) -> eje delantero -> rueda FL; alerón en el maletero */
    GADef coche[] = {
        {"chasis", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"eje_del", 0, v3(1.2f, 0, -0.8f), {0, 0, 0, 1}, v3s(1)},
        {"rueda_fl", 1, v3(0, 0, -0.4f), {0, 0, 0, 1}, v3s(1)},
        {"maletero", 0, v3(-1.5f, 0, 0.6f), {0, 0, 0, 1}, v3s(1)},
    };
    GA_Init(NULL);
    bool f1 = GA_DefineAll(coche, 4) == 0 && GA_Count() == 4 &&
              GA_Id("rueda_fl") == 2;
    fase("1. tabla de datos: el coche se declara con GADef[], no con codigo",
         f1);

    /* ---- fase 2: jerarquía viva ---------------------------------------- */
    GATransform host;
    host.pos = v3(10, 5, 0);
    host.rot = (GAQuat){0, 0, 0, 1};
    host.scale = v3s(1);
    GA_SetHostTransform(0, &host);
    GA_Resolve(1.0f / 60.0f);
    bool f2 = nearv(GA_GetWorld(2)->pos, v3(11.2f, 5.0f, -1.2f), 1e-4f);
    fase("2. jerarquia: el chasis se mueve y la rueda viaja pegada (2 niveles)",
         f2);

    /* ---- fase 3: slots y rígido ---------------------------------------- */
    GAAttachDef aleron = {"aleron", GA_Id("maletero"), v3(0, 0, 0.2f),
                          {0, 0, 0, 1}, v3s(1), GA_RIGID, 0,
                          GA_SCALE_INHERIT};
    GAAttachDef antena = {"antena", GA_Id("maletero"), v3(0.3f, 0, 0.2f),
                          {0, 0, 0, 1}, v3s(1), GA_RIGID, 0, GA_SCALE_INHERIT};
    int a = GA_Attach(&aleron);
    int n = GA_Attach(&antena);
    GA_SetHostTransform(0, &host); /* contrato: alimentar cada frame */
    GA_Resolve(0.0f);
    bool f3 = a >= 0 && n >= 0 &&
              nearf(GA_GetAttachWorld(a)->pos.x, 8.5f, 1e-4f) &&
              nearf(GA_GetAttachWorld(n)->pos.x, 8.8f, 1e-4f);
    fase("3. slots: aleron y antena en el MISMO ancla, rigido exacto", f3);

    /* ---- fase 4: retardo (prendas ligeras) ----------------------------- */
    GAAttachDef banderin = {"banderin", GA_Id("maletero"), v3(0, 0, 0.5f),
                            {0, 0, 0, 1}, v3s(1), GA_SMOOTH, 8.0f,
                            GA_SCALE_INHERIT};
    int b = GA_Attach(&banderin);
    float xFin = 0;
    for (int i = 0; i < 120; i++) { /* el coche acelera 20 unidades */
        host.pos.x = 10.0f + (float)i * 0.1f;
        GA_SetHostTransform(0, &host);
        GA_Resolve(1.0f / 60.0f);
    }
    xFin = GA_GetAttachWorld(b)->pos.x;
    /* lag estacionario del damp = v/tasa = (0.1*60)/8 = 0.75: esperado */
    bool f4 = b >= 0 && nearf(xFin, host.pos.x - 1.5f, 1.0f) &&
              xFin > 19.0f && xFin < 20.5f; /* siguió al coche, con retardo */
    fase("4. retardo: el banderin cuelga con damp y sigue al coche", f4);

    /* ---- fase 5: escala del padre -------------------------------------- */
    GADef gigante[] = {
        {"gigante", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    GA_Init(NULL);
    GA_DefineAll(gigante, 1);
    host.pos = v3(0, 0, 0);
    host.rot = (GAQuat){0, 0, 0, 1};
    host.scale = v3(3, 1, 1); /* escala NO uniforme: skew clásico */
    GA_SetHostTransform(0, &host);
    GAAttachDef sombra = {"sombra", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1),
                          GA_RIGID, 0, GA_SCALE_INHERIT};
    GAAttachDef pieza = {"pieza", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1),
                         GA_RIGID, 0, GA_SCALE_COMPENSATE};
    int s = GA_Attach(&sombra);
    int p = GA_Attach(&pieza);
    GA_Resolve(0.0f);
    bool f5 = nearv(GA_GetAttachWorld(s)->scale, v3(3, 1, 1), 1e-5f) &&
              nearv(GA_GetAttachWorld(p)->scale, v3s(1), 1e-5f) &&
              nearf(GA_GetAttachWorld(p)->pos.x, 3.0f, 1e-5f);
    fase("5. escala: compensacion anti-skew parametrizable por acoplamiento",
         f5);

    /* ---- fase 6: salida 2D del mismo núcleo ---------------------------- */
    GA_Init(NULL);
    GADef hud[] = {
        {"sprite", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"cañon", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    GA_DefineAll(hud, 2);
    host.pos = v3(100, 50, 0);
    host.rot = GA_QuatFromZRot(1.5707963f);
    host.scale = v3s(2);
    GA_SetHostTransform(0, &host);
    GA_Resolve(0.0f);
    float x, y, rot, sxy;
    GA_Get2D(GA_Id("cañon"), &x, &y, &rot, &sxy);
    bool f6 = nearf(x, 100.0f, 1e-3f) && nearf(y, 52.0f, 1e-3f) &&
              nearf(rot, 1.5707963f, 1e-4f) && nearf(sxy, 2.0f, 1e-5f);
    fase("6. 2D: la misma tabla alimenta un HUD (cañon sobre sprite girado)",
         f6);

    /* ---- fase 7: coste -------------------------------------------------- */
    GAConfig cfg;
    cfg.maxAnchors = 256;
    cfg.maxAttachments = 256;
    cfg.smoothDefaultRate = 0;
    GA_Init(&cfg);
    char nombre[32];
    GADef d;
    d.nombre = nombre;
    d.pos = v3(0.5f, 0, 0);
    d.rot = GA_QuatFromZRot(0.01f);
    d.scale = v3s(1);
    for (int i = 0; i < 128; i++) {
        snprintf(nombre, sizeof nombre, "a%03d", i);
        d.parent = i == 0 ? -1 : i - 1;
        GA_Define(&d);
    }
    GAAttachDef ad;
    ad.pos = v3(0.1f, 0.1f, 0);
    ad.rot = (GAQuat){0, 0, 0, 1};
    ad.scale = v3s(1);
    ad.smooth = GA_RIGID;
    ad.rate = 0;
    ad.scaleMode = GA_SCALE_INHERIT;
    for (int i = 0; i < 128; i++) {
        snprintf(nombre, sizeof nombre, "s%03d", i);
        ad.nombre = nombre;
        ad.anchor = i;
        GA_Attach(&ad);
    }
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GA_Resolve(1.0f / 60.0f);
    double ms = (now_ms() - t0) / REPS;
    printf("     (128 anclas en cadena + 128 acoplamientos = %.4f ms; "
           "contrato <= 0.05)\n",
           ms);
    fase("7. coste: una pasada O(n+m) dentro del presupuesto", ms <= 0.05);

    GA_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_fases_ok, g_fases_total,
           g_fases_ok == g_fases_total ? "" : "  <<< HAY FALLOS");
    return g_fases_ok == g_fases_total ? 0 : 1;
}
