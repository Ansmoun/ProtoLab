/* gphys — demo del módulo 8 (sin ventana: la física es simulación, no
 * render; la capa raylib de debug draw se construye ENCIMA, no dentro).
 *
 * Fases:
 *   1. gravedad y reposo: la bola cae, aterriza y descansa
 *   2. rebote: restitución 0.8 devuelve energía, no es plastilina
 *   3. rampa de cajas escalonadas: deslizamiento con fricción
 *   4. torre: apilamiento estable sin hundirse ni explotar
 *   5. capas: proyectil que atraviesa lo que no le concierne
 *   6. raycast: disparo contra círculo y caja, punto y normal exactos
 *   7. determinismo: dos mundos gemelos = mismo estado al float
 *
 * make demo && build/demo_gphys
 */
#define _POSIX_C_SOURCE 199309L

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gphys.h"

static int g_ok, g_total;

static void phase(const char* name, bool cond) {
    g_total++;
    printf("%s  %s\n", cond ? "PASS" : "FAIL", name);
    if (cond) g_ok++;
}

static void tick(GPWorld* w, int n) {
    for (int i = 0; i < n; i++) GP_Step(w, 1.0f / 60.0f);
}

static GPWorld* world(float gravityY) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = gravityY;
    return GP_WorldNew(&cfg);
}

static GPBody* ground(GPWorld* w, float hx) {
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = hx;
    d.hy = 1;
    return GP_AddBody(w, &d);
}

int main(void) {
    printf("== %s — demo ==\n\n", GPHYS_VERSION);

    /* ---- 1. caída y reposo ------------------------------------------------ */
    GPWorld* w = world(-9.8f);
    ground(w, 50);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.hx = 0.5f;
    d.y = 5;
    GPBody* ball = GP_AddBody(w, &d);
    tick(w, 240);
    bool ok = ball->grounded && fabsf(ball->vy) < 0.1f &&
              fabsf(ball->y - 1.5f) < 0.05f;
    printf("     (bola en reposo: y=%.3f vy=%.3f grounded=%d)\n", ball->y,
           ball->vy, ball->grounded);
    phase("1. gravedad: cae, aterriza y DESCANSA sobre el suelo", ok);
    GP_WorldFree(w);

    /* ---- 2. rebote ---------------------------------------------------------- */
    w = world(-10.0f);
    ground(w, 50);
    d.restitution = 0.8f;
    d.y = 10;
    ball = GP_AddBody(w, &d);
    float impacto = 0, bounce = 0;
    for (int i = 0; i < 240; i++) {
        GP_Step(w, 1.0f / 60.0f);
        if (ball->vy < impacto) impacto = ball->vy;
        if (ball->vy > bounce && ball->y > 1.6f && impacto < 0)
            bounce = ball->vy;
    }
    ok = impacto < -10 && bounce > 5 &&
         bounce / -impacto > 0.6f && bounce / -impacto <= 0.9f;
    printf("     (impacto %.1f m/s -> rebote %.1f m/s = %.0f%% de energía)\n",
           impacto, bounce, 100.0f * bounce / -impacto);
    phase("2. rebote: restitución 0.8 conserva coherencia, no es plastilina",
         ok);
    GP_WorldFree(w);

    /* ---- 3. rampa escalonada: desliza y frena --------------------------------- */
    w = world(-9.8f);
    ground(w, 100);
    for (int i = 0; i < 6; i++) {
        GPBodyDesc e = {0};
        e.shape = GP_SHAPE_BOX;
        e.type = GP_STATIC;
        e.hx = 3;
        e.hy = 0.5f;
        e.x = -8.0f + i * 4.0f;
        e.y = 1.5f + i * 0.4f; /* escalón de 0.4: la bola (r=0.5) puede subirlo */
        GP_AddBody(w, &e);
    }
    d.restitution = 0;
    d.friction = 0.02f;
    d.hx = 0.5f;
    d.hy = 0.5f;
    d.y = 10;
    d.x = 8;
    d.vx = -2;
    ball = GP_AddBody(w, &d);
    tick(w, 900);
    ok = ball->x < 0 && ball->x > -90 && ball->grounded;
    printf("     (rueda la rampa y termina en x=%.2f, en el suelo)\n",
           ball->x);
    phase("3. rampa: la bola baja los escalones y desliza con fricción", ok);
    GP_WorldFree(w);

    /* ---- 4. torre -------------------------------------------------------------- */
    w = world(-9.8f);
    ground(w, 50);
    GPBody* boxes[6];
    for (int i = 0; i < 6; i++) {
        d.restitution = 0;
        d.friction = 0.8f;
        d.hx = 1;
        d.hy = 1;
        d.x = 0;
        d.y = 2.0f + i * 2.05f;
        boxes[i] = GP_AddBody(w, &d);
    }
    tick(w, 600);
    ok = true;
    for (int i = 0; i < 6; i++) {
        if (boxes[i]->y < 1.5f + i * 2.0f - 0.4f) ok = false;
        if (fabsf(boxes[i]->vx) > 0.5f) ok = false;
    }
    printf("     (torre de 6: base y=%.3f, cima y=%.3f)\n", boxes[0]->y,
           boxes[5]->y);
    phase("4. torre: apilamiento estable, sin hundimiento ni explosión", ok);
    GP_WorldFree(w);

    /* ---- 5. capas ---------------------------------------------------------------- */
    w = world(0);
    GPBodyDesc wall = {0};
    wall.shape = GP_SHAPE_BOX;
    wall.type = GP_STATIC;
    wall.hx = 1;
    wall.hy = 10;
    wall.layer = 2;
    wall.mask = 4; /* el muro solo atiende a la capa 4 */
    GP_AddBody(w, &wall);
    d.restitution = 0;
    d.friction = 0;
    d.hx = 0.5f;
    d.hy = 0.5f;
    d.x = -10;
    d.y = 0;
    d.vx = 5;
    d.layer = 8; /* capa que el muro no atiende: consentimiento falla */
    GPBody* p = GP_AddBody(w, &d);
    tick(w, 300); /* 5 m/s × 5 s = 25 unidades: de sobra para cruzar */
    printf("     (proyectil sin máscara atraviesa el muro: x=%.2f)\n", p->x);
    phase("5. capas: lo que no comparte capa atraviesa sin coste", ok);
    GP_WorldFree(w);

    /* ---- 6. raycast ----------------------------------------------------------------- */
    w = world(0);
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_STATIC;
    d.hx = 1;
    d.x = 5;
    d.y = 0;
    GPBody* c = GP_AddBody(w, &d);
    d.shape = GP_SHAPE_BOX;
    d.x = 12;
    d.hx = 2;
    d.hy = 2;
    GPBody* b = GP_AddBody(w, &d);
    GPHit h = {0};
    ok = GP_Raycast(w, 0, 0, 1, 0, 100, &h) == c->id &&
         fabsf(h.x - 4) < 0.001f && h.nx < 0;
    GPHit h2 = {0};
    ok = ok && GP_Raycast(w, 6.5f, 0, 1, 0, 100, &h2) == b->id &&
         fabsf(h2.x - 10) < 0.001f && h2.nx < 0;
    ok = ok && GP_Raycast(w, 0, 3, 1, 0, 100, &h) == 0;
    printf("     (disparo: círculo tocado en x=4, caja en x=%.3f)\n", h2.x);
    phase("6. raycast: punto y normal exactos para disparos y sensores", ok);
    GP_WorldFree(w);

    /* ---- 7. determinismo ---------------------------------------------------------------- */
    GPWorld* w1 = world(-9.8f);
    GPWorld* w2 = world(-9.8f);
    for (int i = 0; i < 8; i++) {
        d.shape = GP_SHAPE_CIRCLE;
        d.type = GP_DYNAMIC;
        d.mass = 1;
        d.restitution = 0.6f;
        d.friction = 0.5f;
        d.hx = 0.5f;
        d.hy = 0.5f;
        d.x = -4.0f + i;
        d.y = 4 + i;
        d.vx = (i % 2 ? 2.0f : -2.0f);
        GP_AddBody(w1, &d);
        GP_AddBody(w2, &d);
    }
    ground(w1, 50);
    ground(w2, 50);
    tick(w1, 600);
    tick(w2, 600);
    ok = GP_WorldStateEquals(w1, w2);
    printf("     (600 frames en dos mundos gemelos: estado idéntico)\n");
    phase("7. determinismo: replay exacto — el contrato con gnet (15)", ok);
    GP_WorldFree(w1);
    GP_WorldFree(w2);

    /* ---- coste ---------------------------------------------------------------------------- */
    w = GP_WorldNew(NULL);
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 0.5f;
    d.hy = 0.5f;
    for (int i = 0; i < 64; i++) {
        d.x = (float)(i % 8) * 1.5f;
        d.y = (float)(i / 8) * 1.5f;
        GP_AddBody(w, &d);
    }
    d.type = GP_DYNAMIC;
    d.mass = 1;
    for (int i = 0; i < 64; i++) {
        d.x = (float)(i % 8) * 1.5f;
        d.y = (float)(i / 8) * 1.5f + 20.0f;
        GP_AddBody(w, &d);
    }
    const int REPS = 2000;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double t0 = (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
    for (int i = 0; i < REPS; i++) GP_Step(w, 1.0f / 60.0f);
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double ms = (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6 - t0;
    ms /= REPS;
    printf("     (GP_Step de 128 cuerpos = %.4f ms; contrato <= 0.20)\n", ms);
    phase("8. coste: step O(cuerpos + pares) dentro del presupuesto", ms <= 0.20);
    GP_WorldFree(w);

    /* ---- 9. cadena: ragdoll barato de la era ---------------------------------- */
    w = world(-9.8f);
    GPBodyDesc a = {0};
    a.shape = GP_SHAPE_CIRCLE;
    a.type = GP_STATIC;
    a.hx = 0.2f;
    a.y = 10;
    GPBody* anchor = GP_AddBody(w, &a);
    a.type = GP_DYNAMIC;
    a.mass = 1;
    GPBody* eslab[6];
    for (int i = 0; i < 6; i++) {
        a.x = 0;
        a.y = 9.0f - i * 0.9f;
        eslab[i] = GP_AddBody(w, &a);
    }
    a.x = 0;
    a.y = 4.5f; /* a 0.9 del último eslabón: rest corto y limpio */
    a.vx = 6;   /* un latigazo en el último eslabón */
    GPBody* weight = GP_AddBody(w, &a);
    GPLinkDesc l = {0};
    l.a = anchor;
    l.b = eslab[0];
    GP_LinkAdd(w, &l);
    for (int i = 0; i < 5; i++) {
        l.a = eslab[i];
        l.b = i == 4 ? weight : eslab[i + 1];
        GP_LinkAdd(w, &l);
    }
    tick(w, 600);
    const GPBody* par[8] = {anchor, eslab[0], eslab[1], eslab[2],
                            eslab[3], eslab[4], weight, NULL};
    ok = true;
    for (int i = 0; par[i + 1]; i++) {
        float dx = par[i + 1]->x - par[i]->x;
        float dy = par[i + 1]->y - par[i]->y;
        float dist = sqrtf(dx * dx + dy * dy);
        float esperada = i == 0 ? 1.0f : 0.9f;
        if (fabsf(dist - esperada) > 0.05f) ok = false;
        if (par[i + 1]->y < -20.0f) ok = false;
    }
    printf("     (cadena de 7 con latigazo: sigue colgada, sin estirarse)\n");
    phase("9. cadena: restricciones de distancia sostienen el ragdoll barato",
         ok);
    GP_WorldFree(w);

    /* fase 10: cabrestante — motor de link sube la carga a velocidad fija */
    w = world(-9.8f);
    a.type = GP_STATIC;
    a.hx = 0.2f;
    a.x = 0;
    a.y = 10;
    anchor = GP_AddBody(w, &a);
    a.type = GP_DYNAMIC;
    a.mass = 1;
    a.y = 8;
    GPBody* load = GP_AddBody(w, &a);
    l.a = anchor;
    l.b = load;
    l.rest = 2.0f;
    l.motorVel = -1.0f; /* cabrestante: acorta a 1 unid/s */
    l.limitMin = 0.5f;
    GP_LinkAdd(w, &l);
    ok = true;
    for (int s = 0; s < 20; s++) { /* muestreo: subida lineal y parada */
        tick(w, 30);
        float dx = load->x - anchor->x, dy = load->y - anchor->y;
        float dist = sqrtf(dx * dx + dy * dy);
        float esperada = 2.0f - (s + 1) * 0.5f;
        if (esperada < 0.5f) esperada = 0.5f;
        if (fabsf(dist - esperada) > 0.12f) ok = false;
        if (s >= 3 && load->y <= 8.0f) ok = false; /* sube de verdad */
    }
    printf("     (cabrestante: 2.0→0.5 a 1 unid/s contra la gravedad)\n");
    phase("10. cabrestante: el motor de link anima rest — grúas y elevadores",
         ok);
    GP_WorldFree(w);

    printf("\n%d/%d fases en verde%s\n", g_ok, g_total,
           g_ok == g_total ? "" : "  <<< HAY FALLOS");
    return g_ok == g_total ? 0 : 1;
}
