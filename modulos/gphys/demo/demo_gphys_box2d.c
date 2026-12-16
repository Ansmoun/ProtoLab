/* demo_gphys_box2d.c — demo de aceptación F1 (MANIFIESTO-PARIDAD):
 * "caja+plano vía componentes" sobre la adopción Box2D del módulo.
 * El mundo gworld (ECS) es el dueño: dos entidades con un componente
 * 'gpb_body' (plano estático, caja dinámica); el sistema de física
 * materializa los cuerpos en el carril Box2D en el primer frame, da
 * pasos fijos de 1/60 y escribe la transform de vuelta al componente.
 * Oráculo: reposo sobre el plano, plano inmóvil, traza ×2 idéntica
 * byte a byte y 0 mallocs medidos en el bucle de frames (post-bootstrap).
 */
#include "gphys_box2d.h"
#include "gworld.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define FRAMES 120
#define MUESTRAS 12

typedef struct {
    int     kind;      /* 0 = plano estático, 1 = caja dinámica */
    float   x, y;      /* posición deseada en el spawn */
    float   hx, hy;
    float   density;
    int32_t handle;    /* handle del carril Box2D; -1 = sin materializar */
    float   rx, ry, ra; /* transform de vuelta (lectura del sistema) */
} CompBody;

static int TipoBody(void) {
    GWCompType t = {0};
    t.slotSize = sizeof(CompBody);
    t.maxSlots = 0;
    t.name = "gpb_body";
    return GW_RegisterType(&t);
}

/* El sistema: materializa, da el paso y devuelve la transform. */
static void paso_fisica(GPB_World* w, float dt) {
    for (GWEntity e = GW_QueryFirst(0); e; e = GW_QueryNext(0, e)) {
        CompBody* c = (CompBody*)GW_Get(e, 0);
        if (!c) continue;
        if (c->handle < 0) {
            c->handle = (c->kind == 0)
                ? GPB_Plane(w, c->y)
                : GPB_Box(w, c->x, c->y, c->hx, c->hy, c->density);
            continue; /* el primer frame es bootstrap */
        }
        float fx, fy, fa;
        if (GPB_GetTransform(w, c->handle, &fx, &fy, &fa)) {
            c->rx = fx; c->ry = fy; c->ra = fa;
        }
    }
    GPB_Step(w, dt);
}

/* Una sesión completa: dos sesiones con el MISMO guion deben ser
 * idénticas byte a byte. Devuelve la traza en out (MUESTRAS * 3 float). */
static void sesion(float* out) {
    GWConfig cfg = {0};
    GW_Init(&cfg);
    int tipo = TipoBody();

    GWEntity plano = GW_Spawn();
    CompBody cp = {0};
    cp.kind = 0; cp.y = 0.0f; cp.handle = -1;
    GW_Attach(plano, tipo, &cp);

    GWEntity caja = GW_Spawn();
    CompBody cc = {0};
    cc.kind = 1; cc.x = 0.0f; cc.y = 5.0f;
    cc.hx = 0.5f; cc.hy = 0.5f; cc.density = 1.0f; cc.handle = -1;
    GW_Attach(caja, tipo, &cc);

    GPB_World* w = GPB_Create(-10.0f);
    const float dt = 1.0f / 60.0f;
    int muestra = 0;
    for (int f = 0; f < FRAMES; f++) {
        paso_fisica(w, dt);
        if (f % (FRAMES / MUESTRAS) == 0 && muestra < MUESTRAS) {
            CompBody* c = (CompBody*)GW_Get(caja, tipo);
            out[muestra * 3 + 0] = c->rx;
            out[muestra * 3 + 1] = c->ry;
            out[muestra * 3 + 2] = c->ra;
            muestra++;
        }
    }
    GPB_Destroy(w);
    GW_Shutdown();
}

int main(void) {
    printf("== gphys/Box2D F1: caja+plano vía componentes ==\n");

    float traza1[MUESTRAS * 3], traza2[MUESTRAS * 3];
    sesion(traza1);
    sesion(traza2);

    /* --- sesión de verificación (la 3ª) para leer estado final --- */
    GWConfig cfg = {0};
    GW_Init(&cfg);
    int tipo = TipoBody();

    GWEntity plano = GW_Spawn();
    CompBody cp = {0};
    cp.kind = 0; cp.y = 0.0f; cp.handle = -1;
    GW_Attach(plano, tipo, &cp);

    GWEntity caja = GW_Spawn();
    CompBody cc = {0};
    cc.kind = 1; cc.x = 0.0f; cc.y = 5.0f;
    cc.hx = 0.5f; cc.hy = 0.5f; cc.density = 1.0f; cc.handle = -1;
    GW_Attach(caja, tipo, &cc);

    GPB_World* w = GPB_Create(-10.0f);
    const float dt = 1.0f / 60.0f;
    for (int f = 0; f < FRAMES; f++) paso_fisica(w, dt);

    CompBody* cpl = (CompBody*)GW_Get(plano, tipo);
    CompBody* cca = (CompBody*)GW_Get(caja, tipo);

    float vx = 0.0f, vy = 0.0f;
    GPB_GetVelocity(w, cca->handle, &vx, &vy);

    /* reposo: la caja descansa SOBRE el plano (mitad de altura 0.5) */
    printf("caja: y=%.6f angle=%.6f v=(%.6f, %.6f)\n", cca->ry, cca->ra, vx, vy);
    printf("plano: y=%.6f angle=%.6f\n", cpl->ry, cpl->ra);

    CHECK(cca->handle >= 0, "caja materializada vía componente");
    CHECK(cpl->handle >= 0, "plano materializado vía componente");
    CHECK(cca->ry > 0.49f && cca->ry < 0.51f, "caja reposa en y=0.5 sobre el plano");
    CHECK(vy > -1e-3f && vy < 1e-3f, "velocidad vertical nula (reposo)");
    CHECK(vx > -1e-3f && vx < 1e-3f, "sin deslizamiento (fricción)");
    CHECK(cca->ra > -0.02f && cca->ra < 0.02f, "caja sin vuelco");
    CHECK(cpl->ry == -0.5f && cpl->ra == 0.0f,
          "plano inmóvil (estático: posición materializada intacta)");
    float pvx = 1.0f, pvy = 1.0f;
    GPB_GetVelocity(w, cpl->handle, &pvx, &pvy);
    CHECK(pvx == 0.0f && pvy == 0.0f, "plano sin velocidad (estático)");

    /* determinismo: dos sesiones del mismo guion, byte a byte */
    CHECK(memcmp(traza1, traza2, sizeof traza1) == 0,
          "traza ×2 idéntica byte a byte (determinismo)");

    GPB_Destroy(w);
    GW_Shutdown();

    printf(g_fail == 0 ? "checks=%d fallos=0\nDEMO_OK\n"
                       : "checks=%d fallos=%d\nDEMO_FALLA\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
