/* hooks — demo del módulo 20 (sin ventana: un punto de enganche es
 * matemática; la demo demuestra el ciclo completo que un juego necesita).
 *
 * Fases:
 *   1. tabla de datos: un coche se declara con GHDef[], no con código
 *   2. jerarquía viva: el chasis se mueve y gira, las ruedas viajan pegadas
 *   3. slots: alerón y antena en el MISMO ancla, acoplamiento rígido exacto
 *   4. retardo: la bufanda/premio cuelga con damp y converge (sin física)
 *   5. escala: pieza sobre un modelo gigante, con y sin compensación
 *   6. 2D: la misma tabla alimenta un HUD (cañón sobre sprite girado)
 *   7. coste: Resolve de 128 anclas + 128 acoplamientos <= 0.05 ms
 *
 * make demo && build/demo_hooks
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "hooks.h"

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

static GHVec3 v3(float x, float y, float z) {
    GHVec3 v = {x, y, z};
    return v;
}

static GHVec3 v3s(float s) {
    return v3(s, s, s);
}

static bool nearf(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static bool nearv(GHVec3 a, GHVec3 b, float eps) {
    return nearf(a.x, b.x, eps) && nearf(a.y, b.y, eps) &&
           nearf(a.z, b.z, eps);
}

int main(void) {
    printf("== hooks %s — demo ==\n\n", HOOKS_VERSION);

    /* ---- fase 1: la tabla de datos del coche -------------------------- */
    /* chasis (hospedador) -> eje delantero -> rueda FL; alerón en el maletero */
    GHDef coche[] = {
        {"chasis", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"eje_del", 0, v3(1.2f, 0, -0.8f), {0, 0, 0, 1}, v3s(1)},
        {"rueda_fl", 1, v3(0, 0, -0.4f), {0, 0, 0, 1}, v3s(1)},
        {"maletero", 0, v3(-1.5f, 0, 0.6f), {0, 0, 0, 1}, v3s(1)},
    };
    GH_Init(NULL);
    bool f1 = GH_DefineAll(coche, 4) == 0 && GH_Count() == 4 &&
              GH_Id("rueda_fl") == 2;
    phase("1. tabla de datos: el coche se declara con GHDef[], no con codigo",
         f1);

    /* ---- fase 2: jerarquía viva ---------------------------------------- */
    GHTransform host;
    host.pos = v3(10, 5, 0);
    host.rot = (GHQuat){0, 0, 0, 1};
    host.scale = v3s(1);
    GH_SetHostTransform(0, &host);
    GH_Resolve(1.0f / 60.0f);
    bool f2 = nearv(GH_GetWorld(2)->pos, v3(11.2f, 5.0f, -1.2f), 1e-4f);
    phase("2. jerarquia: el chasis se mueve y la rueda viaja pegada (2 niveles)",
         f2);

    /* ---- fase 3: slots y rígido ---------------------------------------- */
    GHAttachDef aleron = {"aleron", GH_Id("maletero"), v3(0, 0, 0.2f),
                          {0, 0, 0, 1}, v3s(1), GH_RIGID, 0,
                          GH_SCALE_INHERIT};
    GHAttachDef antena = {"antena", GH_Id("maletero"), v3(0.3f, 0, 0.2f),
                          {0, 0, 0, 1}, v3s(1), GH_RIGID, 0, GH_SCALE_INHERIT};
    int a = GH_Attach(&aleron);
    int n = GH_Attach(&antena);
    GH_SetHostTransform(0, &host); /* contrato: alimentar cada frame */
    GH_Resolve(0.0f);
    bool f3 = a >= 0 && n >= 0 &&
              nearf(GH_GetAttachWorld(a)->pos.x, 8.5f, 1e-4f) &&
              nearf(GH_GetAttachWorld(n)->pos.x, 8.8f, 1e-4f);
    phase("3. slots: aleron y antena en el MISMO ancla, rigido exacto", f3);

    /* ---- fase 4: retardo (prendas ligeras) ----------------------------- */
    GHAttachDef banderin = {"banderin", GH_Id("maletero"), v3(0, 0, 0.5f),
                            {0, 0, 0, 1}, v3s(1), GH_SMOOTH, 8.0f,
                            GH_SCALE_INHERIT};
    int b = GH_Attach(&banderin);
    float xFin = 0;
    for (int i = 0; i < 120; i++) { /* el coche acelera 20 unidades */
        host.pos.x = 10.0f + (float)i * 0.1f;
        GH_SetHostTransform(0, &host);
        GH_Resolve(1.0f / 60.0f);
    }
    xFin = GH_GetAttachWorld(b)->pos.x;
    /* lag estacionario del damp = v/tasa = (0.1*60)/8 = 0.75: esperado */
    bool f4 = b >= 0 && nearf(xFin, host.pos.x - 1.5f, 1.0f) &&
              xFin > 19.0f && xFin < 20.5f; /* siguió al coche, con retardo */
    phase("4. retardo: el banderin cuelga con damp y sigue al coche", f4);

    /* ---- fase 5: escala del padre -------------------------------------- */
    GHDef gigante[] = {
        {"gigante", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    GH_Init(NULL);
    GH_DefineAll(gigante, 1);
    host.pos = v3(0, 0, 0);
    host.rot = (GHQuat){0, 0, 0, 1};
    host.scale = v3(3, 1, 1); /* escala NO uniforme: skew clásico */
    GH_SetHostTransform(0, &host);
    GHAttachDef shadow = {"sombra", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1),
                          GH_RIGID, 0, GH_SCALE_INHERIT};
    GHAttachDef pieza = {"pieza", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1),
                         GH_RIGID, 0, GH_SCALE_COMPENSATE};
    int s = GH_Attach(&shadow);
    int p = GH_Attach(&pieza);
    GH_Resolve(0.0f);
    bool f5 = nearv(GH_GetAttachWorld(s)->scale, v3(3, 1, 1), 1e-5f) &&
              nearv(GH_GetAttachWorld(p)->scale, v3s(1), 1e-5f) &&
              nearf(GH_GetAttachWorld(p)->pos.x, 3.0f, 1e-5f);
    phase("5. escala: compensacion anti-skew parametrizable por acoplamiento",
         f5);

    /* ---- fase 6: salida 2D del mismo núcleo ---------------------------- */
    GH_Init(NULL);
    GHDef hud[] = {
        {"sprite", -1, v3(0, 0, 0), {0, 0, 0, 1}, v3s(1)},
        {"cañon", 0, v3(1, 0, 0), {0, 0, 0, 1}, v3s(1)},
    };
    GH_DefineAll(hud, 2);
    host.pos = v3(100, 50, 0);
    host.rot = GH_QuatFromZRot(1.5707963f);
    host.scale = v3s(2);
    GH_SetHostTransform(0, &host);
    GH_Resolve(0.0f);
    float x, y, rot, sxy;
    GH_Get2D(GH_Id("cañon"), &x, &y, &rot, &sxy);
    bool f6 = nearf(x, 100.0f, 1e-3f) && nearf(y, 52.0f, 1e-3f) &&
              nearf(rot, 1.5707963f, 1e-4f) && nearf(sxy, 2.0f, 1e-5f);
    phase("6. 2D: la misma tabla alimenta un HUD (cañon sobre sprite girado)",
         f6);

    /* ---- fase 7: coste -------------------------------------------------- */
    GHConfig cfg;
    cfg.maxAnchors = 256;
    cfg.maxAttachments = 256;
    cfg.smoothDefaultRate = 0;
    GH_Init(&cfg);
    char name[32];
    GHDef d;
    d.name = name;
    d.pos = v3(0.5f, 0, 0);
    d.rot = GH_QuatFromZRot(0.01f);
    d.scale = v3s(1);
    for (int i = 0; i < 128; i++) {
        snprintf(name, sizeof name, "a%03d", i);
        d.parent = i == 0 ? -1 : i - 1;
        GH_Define(&d);
    }
    GHAttachDef ad;
    ad.pos = v3(0.1f, 0.1f, 0);
    ad.rot = (GHQuat){0, 0, 0, 1};
    ad.scale = v3s(1);
    ad.smooth = GH_RIGID;
    ad.rate = 0;
    ad.scaleMode = GH_SCALE_INHERIT;
    for (int i = 0; i < 128; i++) {
        snprintf(name, sizeof name, "s%03d", i);
        ad.name = name;
        ad.anchor = i;
        GH_Attach(&ad);
    }
    const int REPS = 2000;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GH_Resolve(1.0f / 60.0f);
    double ms = (now_ms() - t0) / REPS;
    printf("     (128 anclas en cadena + 128 acoplamientos = %.4f ms; "
           "contrato <= 0.05)\n",
           ms);
    phase("7. coste: una pasada O(n+m) dentro del presupuesto", ms <= 0.05);

    GH_Shutdown();

    printf("\n%d/%d fases en verde%s\n", g_phases_ok, g_phases_total,
           g_phases_ok == g_phases_total ? "" : "  <<< HAY FALLOS");
    return g_phases_ok == g_phases_total ? 0 : 1;
}
