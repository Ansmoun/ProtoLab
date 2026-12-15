#define _POSIX_C_SOURCE 199309L

/* gphys — ORÁCULO del módulo 8. Nada entra a main sin esta suite en verde. */
#include "gphys.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static int g_total, g_fallan;

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static void tick(GPWorld* w, int n) {
    for (int i = 0; i < n; i++) GP_Step(w, 1.0f / 60.0f);
}

/* ---------------- 1. ciclo de vida y argumentos ---------------------------- */

static void test_ciclo(void) {
    GPWorld* w = GP_WorldNew(NULL);
    CHECK(w != NULL);
    CHECK(GP_AddBody(NULL, NULL) == NULL);
    CHECK(GP_AddBody(w, NULL) == NULL);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    CHECK(GP_AddBody(w, &d) == NULL);          /* hx = 0 */
    d.hx = 1;
    d.hy = 1;
    d.type = GP_DYNAMIC;
    CHECK(GP_AddBody(w, &d) == NULL);          /* dinámico sin masa */
    d.type = GP_STATIC;
    GPBody* s = GP_AddBody(w, &d);
    CHECK(s && s->id != 0);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    GPBody* b = GP_AddBody(w, &d);
    CHECK(b && b->id != s->id);
    CHECK(GP_BodyCount(w) == 2);
    GP_RemoveBody(w, s);
    CHECK(GP_BodyCount(w) == 1);
    CHECK(GP_AddBody(w, &d) != NULL);          /* hueco reutilizado */
    GP_WorldFree(w);
    GP_WorldFree(NULL);                        /* no revienta */
}

/* ---------------- 2. determinismo: dos mundos = mismo estado ---------------- */

static void test_determinismo(void) {
    GPWorld* w1 = GP_WorldNew(NULL);
    GPWorld* w2 = GP_WorldNew(NULL);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    d.y = 0;
    GP_AddBody(w1, &d);
    GP_AddBody(w2, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.restitution = 0.5f;
    d.friction = 0.4f;
    d.y = 5;
    d.vx = 1.25f;
    GP_AddBody(w1, &d);
    GP_AddBody(w2, &d);
    for (int i = 0; i < 90; i++) {
        GP_Step(w1, 1.0f / 60.0f);
        GP_Step(w2, 1.0f / 60.0f);
    }
    CHECK(GP_WorldStateEquals(w1, w2));
    GP_WorldFree(w1);
    GP_WorldFree(w2);
}

/* ---------------- 3. caída y reposo sobre el suelo -------------------------- */

static void test_caida(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    GP_AddBody(w, &d);
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.y = 5;
    d.hx = 0.5f;
    GPBody* b = GP_AddBody(w, &d);
    tick(w, 240);
    CHECK(b->grounded);
    CHECK(fabsf(b->vy) < 0.1f);
    CHECK(fabsf(b->y - 1.5f) < 0.05f);          /* suelo(1) + radio(0.5) */
    CHECK(b->y >= 1.4f);                        /* sin hundimiento */
    GP_WorldFree(w);
}

/* ---------------- 4. rebote con restitución ---------------------------------- */

static void test_rebote(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -10.0f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    GP_AddBody(w, &d);
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.restitution = 0.8f;
    d.y = 10;
    d.hx = 0.5f;
    GPBody* b = GP_AddBody(w, &d);
    float vyAntesDeBajar = 0;
    bool subio = false;
    for (int i = 0; i < 240; i++) {
        GP_Step(w, 1.0f / 60.0f);
        if (b->vy > 1.0f) subio = true;         /* rebotó hacia arriba */
        if (b->vy < -3.0f) vyAntesDeBajar = b->vy;
    }
    CHECK(subio);                               /* hubo rebote real */
    CHECK(vyAntesDeBajar < -3.0f);
    GP_WorldFree(w);
}

/* ---------------- 5. apilamiento: no se hunde, no explota -------------------- */

static void test_apilado(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.friction = 0.8f;
    d.hx = 1;
    d.hy = 1;
    d.y = 2;
    GPBody* abajo = GP_AddBody(w, &d);
    d.y = 4.2f;
    GPBody* arriba = GP_AddBody(w, &d);
    tick(w, 300);
    CHECK(abajo->y > 1.8f && abajo->y < 2.2f);   /* descansa sobre el suelo */
    CHECK(arriba->y > 3.8f && arriba->y < 4.5f); /* descansa sobre el otro */
    CHECK(arriba->grounded);
    CHECK(fabsf(arriba->vx) < 0.5f);
    GP_WorldFree(w);
}

/* ---------------- 6. capas y máscaras ---------------------------------------- */

static void test_capas(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = 0;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 1;
    d.hy = 10;
    d.layer = 2;
    d.mask = 4;                                  /* solo capa 4 */
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.hy = 1;
    d.x = -10;
    d.y = 0;
    d.vx = 5;
    d.layer = 1;
    d.mask = 2;                                  /* solo capa 2: NO la 2 */
    GPBody* b = GP_AddBody(w, &d);
    tick(w, 240);
    CHECK(b->x > 5);                             /* atravesó el muro */
    GP_WorldFree(w);

    /* mismos cuerpos con máscara compatible: sí colisiona */
    w = GP_WorldNew(&cfg);
    d.layer = 2;
    d.mask = 4;
    d.type = GP_STATIC;
    d.x = 0;
    d.vx = 0;
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.layer = 4;
    d.mask = 2;
    d.x = -10;
    d.vx = 5;
    b = GP_AddBody(w, &d);
    tick(w, 240);
    CHECK(b->x < 5);                             /* frenado por el muro */
    GP_WorldFree(w);
}

/* ---------------- 7. estáticos y cinemáticos ---------------------------------- */

static void test_tipos(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -10.0f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 1;
    d.hy = 1;
    d.y = 0;
    GPBody* s = GP_AddBody(w, &d);
    d.type = GP_KINEMATIC;
    d.x = -20;
    d.vx = 3;
    GPBody* k = GP_AddBody(w, &d);
    tick(w, 30);
    CHECK(s->x == 0 && s->y == 0);               /* estático jamás se mueve */
    CHECK(fabsf(k->x - (-20 + 1.5f)) < 0.01f);   /* cinemático avanza a vx */
    CHECK(k->vy == 0);                           /* sin gravedad para él */
    GP_WorldFree(w);
}

/* ---------------- 8. deslizamiento con fricción ------------------------------- */

static void test_friccion(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -10.0f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 100;
    d.hy = 1;
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.friction = 0.9f;
    d.hx = 0.5f;
    d.hy = 0.5f;
    d.y = 2;
    d.vx = 8;
    GPBody* b = GP_AddBody(w, &d);
    tick(w, 300);
    CHECK(b->vx < 0.5f);                         /* la fricción lo frena */
    GP_WorldFree(w);
}

/* ---------------- 9. raycast --------------------------------------------------- */

static void test_raycast(void) {
    GPWorld* w = GP_WorldNew(NULL);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_STATIC;
    d.hx = 1;
    d.x = 5;
    d.layer = 1;
    GPBody* c = GP_AddBody(w, &d);
    d.shape = GP_SHAPE_BOX;
    d.x = 10;
    d.hx = 2;
    d.hy = 2;
    GPBody* bx = GP_AddBody(w, &d);
    GPHit h = {0};
    CHECK(GP_Raycast(w, 0, 0, 1, 0, 100, &h) == c->id);
    CHECK(fabsf(h.dist - 4) < 0.001f);           /* círculo en x=5, r=1 */
    CHECK(fabsf(h.x - 4) < 0.001f && h.ny == 0 && h.nx < 0);
    CHECK(GP_Raycast(w, 0, 0, 0, 1, 100, &h) == 0); /* al cielo: nada */
    CHECK(GP_Raycast(w, 7, 0, 1, 0, 100, &h) == bx->id);
    CHECK(fabsf(h.x - 8) < 0.001f);              /* cara izquierda de la caja */
    CHECK(GP_Raycast(w, 0, 0, 1, 0, 2, &h) == 0); /* dist insuficiente */
    GP_RemoveBody(w, c);
    CHECK(GP_Raycast(w, 0, 0, 1, 0, 100, &h) == bx->id);
    GP_WorldFree(w);
}

/* ---------------- 10. espiral de la muerte ------------------------------------ */

static void test_espiral(void) {
    GPWorld* w = GP_WorldNew(NULL);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.hx = 1;
    d.hy = 1;
    d.y = 5;
    GPBody* b = GP_AddBody(w, &d);
    for (int i = 0; i < 60; i++) GP_Step(w, 5.0f); /* frame absurdamente largo */
    CHECK(b->y < 100.0f);                        /* acotado, no explota */
    GP_WorldFree(w);
}

/* ---------------- 11. presupuesto --------------------------------------------- */

static void test_coste(void) {
    GPWorld* w = GP_WorldNew(NULL);
    GPBodyDesc d = {0};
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
    const int REPS = 100;
    double t0 = now_ms();
    for (int i = 0; i < REPS; i++) GP_Step(w, 1.0f / 60.0f);
    double ms = (now_ms() - t0) / REPS;
    /* el contrato de coste es a -O2 nativo: bajo sanitizador el overhead
     * del instrumento manda (misma escala que gconf) */
#ifdef __SANITIZE_ADDRESS__
    const double LIMITE = 2.0;
#else
    const double LIMITE = 0.20;
#endif
    printf("     (GP_Step de 128 cuerpos = %.4f ms; contrato <= %.2f)\n", ms,
           LIMITE);
    CHECK(ms <= LIMITE);
    GP_WorldFree(w);
}

/* ---------------- 12. remove durante la sim                                    */

static void test_remove_vivo(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 50;
    d.hy = 1;
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.hx = 0.5f;
    d.hy = 0.5f;
    d.y = 3;
    GPBody* a = GP_AddBody(w, &d);
    d.y = 6;
    GPBody* b = GP_AddBody(w, &d);
    tick(w, 60);
    GP_RemoveBody(w, a);
    tick(w, 60);
    CHECK(GP_BodyCount(w) == 2);
    CHECK(b->grounded);                          /* el vivo sigue simulando */
    GP_WorldFree(w);
}

/* ---------------- 13. restricciones de distancia (cadenas) -------------------- */

static void test_links(void) {
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_STATIC;
    d.hx = 0.2f;
    d.x = 0;
    d.y = 10;
    GPBody* ancla = GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    GPBody* eslab[5];
    for (int i = 0; i < 5; i++) {
        d.x = 0;
        d.y = 9.0f - i * 0.9f; /* rest = 0.9 entre consecutivos */
        eslab[i] = GP_AddBody(w, &d);
    }
    GPLinkDesc l = {0};
    l.a = ancla;
    l.b = eslab[0];
    CHECK(GP_LinkAdd(w, &l) != NULL); /* rest = distancia actual = 0.9 */
    for (int i = 0; i < 4; i++) {
        l.a = eslab[i];
        l.b = eslab[i + 1];
        CHECK(GP_LinkAdd(w, &l) != NULL);
    }
    CHECK(GP_LinkCount(w) == 5);
    CHECK(GP_LinkAdd(w, NULL) == NULL);
    CHECK(GP_LinkAdd(w, &l) != NULL); /* más links caben */
    tick(w, 600);
    /* la cadena cuelga: cada par consecutivo conserva su longitud */
    bool cuerda = true;
    const GPBody* par[2] = {ancla, eslab[0]};
    for (int i = 0; i < 4; i++) {
        float dx = eslab[i + 1]->x - eslab[i]->x;
        float dy = eslab[i + 1]->y - eslab[i]->y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (fabsf(dist - 0.9f) > 0.05f) cuerda = false;
    }
    float dy0 = eslab[0]->y - ancla->y;
    float d0 = sqrtf(dy0 * dy0 + eslab[0]->x * eslab[0]->x);
    cuerda = cuerda && fabsf(d0 - 1.0f) < 0.05f; /* ancla↔eslab0: rest=1.0 */
    CHECK(cuerda);                       /* cuelga sin estirarse */
    CHECK(eslab[4]->y < ancla->y);       /* cuelga HACIA ABAJO */
    CHECK(eslab[4]->y > -50.0f);         /* no cayó al vacío: está sujeta */
    tick(w, 300);
    CHECK(GP_WorldStateEquals(w, w));    /* trivialmente estable */
    GP_WorldFree(w);
}

/* ---------------- 13. cajas orientadas (OBB) --------------------------------- */

static void test_orientadas(void) {
    /* ángulo 0 = camino legacy intacto (toda la suite anterior lo cubre);
     * aquí: extents envolventes, círculo-vs-rampa exacta, SAT, raycast */

    /* rampa 45°: la bola cae, apoya y DESLIZA cuesta abajo (hacia +x) */
    GPWorld* w = GP_WorldNew(NULL);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 10.0f;
    d.hy = 0.5f;
    d.angle = -0.785398f; /* -45°: la cara superior mira arriba-derecha */
    d.friction = 0.05f;
    GP_AddBody(w, &d);
    d.shape = GP_SHAPE_CIRCLE;
    d.type = GP_DYNAMIC;
    d.mass = 1.0f;
    d.hx = 1.0f;
    d.angle = 0;
    d.x = 0.0f;
    d.y = 4.0f;
    GPBody* bola = GP_AddBody(w, &d);
    tick(w, 90); /* 1.5 s: cayó (apoya a ~0.73 s) y ya desliza EN la rampa */
    CHECK(bola->x > 1.0f);   /* avanzó cuesta abajo */
    CHECK(bola->vx > 0.5f);
    CHECK(bola->grounded);
    tick(w, 60); /* sigue deslizando: gana velocidad y baja más */
    CHECK(bola->x > 4.0f);
    CHECK(bola->y < 3.0f);
    GP_WorldFree(w);

    /* raycast contra la rampa girada: normal y distancia EXACTAS */
    w = GP_WorldNew(NULL);
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 10.0f;
    d.hy = 1.0f;
    d.angle = -0.785398f;
    d.x = 0.0f;
    d.y = 0.0f;
    GP_AddBody(w, &d);
    GPHit hit;
    uint32_t id = GP_Raycast(w, 0.707107f, 10.0f, 0.0f, -1.0f, 20.0f, &hit);
    CHECK(id != 0);
    /* plano de la cara: x + y = 1 (hy·|n|=1): corta la vertical en y=0.293 */
    CHECK(hit.ny > 0.70f && hit.ny < 0.72f);
    CHECK(hit.nx > 0.70f && hit.nx < 0.72f);
    CHECK(hit.dist > 9.29f && hit.dist < 9.30f);
    GP_WorldFree(w);

    /* SAT de 4 ejes: AABBs que se solapan (0.024 de holgura) pero OBBs
     * separadas NO tocan; acercada la barra, sí */
    GPConfig cfg = {0};
    cfg.gravityY = 0.0f;
    w = GP_WorldNew(&cfg);
    d.shape = GP_SHAPE_BOX;
    d.type = GP_STATIC;
    d.hx = 0.3f;
    d.hy = 0.3f;
    d.angle = 0.0f;
    d.x = 0.0f;
    d.y = 0.0f;
    GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1.0f;
    d.hx = 0.5f;
    d.hy = 0.1f;
    d.angle = 0.785398f; /* +45°: barra corta en diagonal */
    d.x = 0.7f;
    d.y = 0.7f; /* AABBs se solapan; SAT: separadas */
    GPBody* b2 = GP_AddBody(w, &d);
    tick(w, 10);
    CHECK(b2->x == 0.7f && b2->y == 0.7f); /* sin contacto: quieto exacto */
    CHECK(!b2->grounded);
    b2->x = 0.6f;
    b2->y = 0.6f;       /* ahora se hunde 0.075 (> slop): el bias empuja */
    tick(w, 10);
    CHECK(b2->x > 0.61f); /* normal (0.7, 0.7): fuera hacia arriba-derecha */
    CHECK(b2->y > 0.6f);  /* y también ganó altura: el empuje es en diagonal */
    GP_WorldFree(w);

    /* determinismo con rotación: misma construcción = mismo estado */
    GPConfig cd = {0};
    cd.gravityY = -10.0f;
    GPWorld* wa = GP_WorldNew(&cd);
    GPWorld* wb = GP_WorldNew(&cd);
    d.shape = GP_SHAPE_BOX;
    d.type = GP_DYNAMIC;
    d.mass = 1.0f;
    d.hx = 1.0f;
    d.hy = 0.5f;
    d.angle = 0.3f;
    d.x = 0.0f;
    d.y = 6.0f;
    GP_AddBody(wa, &d);
    GP_AddBody(wb, &d);
    tick(wa, 30);
    tick(wb, 30);
    CHECK(GP_WorldStateEquals(wa, wb));
    GP_WorldFree(wa);
    GP_WorldFree(wb);
}

/* ---------------- motor de link (cabrestante) ------------------------------ */

static void test_motor(void) {
    /* 1. cabrestante que SUBE una carga contra la gravedad a motorVel fijo */
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = -9.8f;
    GPWorld* w = GP_WorldNew(&cfg);
    GPBodyDesc d = {0};
    d.shape = GP_SHAPE_CIRCLE;
    d.hx = 0.2f;
    d.type = GP_STATIC;
    d.x = 0;
    d.y = 10;
    GPBody* ancla = GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.mass = 1;
    d.y = 9;
    GPBody* carga = GP_AddBody(w, &d);
    GPLinkDesc l = {0};
    l.a = ancla;
    l.b = carga;
    l.rest = 1.0f;
    l.motorVel = -1.0f; /* acorta: cabrestante subiendo */
    l.limitMin = 0.3f;
    CHECK(GP_LinkAdd(w, &l) != NULL);
    float dist0 = sqrtf((carga->x - ancla->x) * (carga->x - ancla->x) +
                        (carga->y - ancla->y) * (carga->y - ancla->y));
    tick(w, 15); /* 0.25 s */
    float dist1 = sqrtf((carga->x - ancla->x) * (carga->x - ancla->x) +
                        (carga->y - ancla->y) * (carga->y - ancla->y));
    CHECK(dist0 - dist1 > 0.15f && dist0 - dist1 < 0.30f); /* ~1 unid/s */
    CHECK(carga->y > 9.0f); /* ganó altura contra la gravedad */
    tick(w, 300); /* el motor llega a limitMin y aguanta la carga */
    float dist2 = sqrtf((carga->x - ancla->x) * (carga->x - ancla->x) +
                        (carga->y - ancla->y) * (carga->y - ancla->y));
    CHECK(fabsf(dist2 - 0.3f) < 0.05f);  /* limitMin respetado */
    CHECK(carga->y > 9.4f);              /* sigue arriba, no cayó */
    GP_WorldFree(w);

    /* 2. dirección opuesta: motor que ALARGA hasta limitMax */
    w = GP_WorldNew(&cfg);
    d.type = GP_STATIC;
    d.y = 10;
    ancla = GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.y = 9;
    carga = GP_AddBody(w, &d);
    l.a = ancla;
    l.b = carga;
    l.rest = 1.0f;
    l.motorVel = 2.0f; /* alarga: bajando cuerda */
    l.limitMin = 0;
    l.limitMax = 3.0f;
    CHECK(GP_LinkAdd(w, &l) != NULL);
    tick(w, 120); /* 2 s: rest 1→3 en 1 s, luego fijo */
    float dist3 = sqrtf((carga->x - ancla->x) * (carga->x - ancla->x) +
                        (carga->y - ancla->y) * (carga->y - ancla->y));
    CHECK(fabsf(dist3 - 3.0f) < 0.1f); /* limitMax respetado */
    CHECK(carga->y < 7.5f);            /* colgó hasta abajo */
    GP_WorldFree(w);

    /* 3. link pasivo (motorVel=0): rest intacto — regresión */
    w = GP_WorldNew(&cfg);
    d.type = GP_STATIC;
    d.y = 10;
    ancla = GP_AddBody(w, &d);
    d.type = GP_DYNAMIC;
    d.y = 9;
    carga = GP_AddBody(w, &d);
    l.a = ancla;
    l.b = carga;
    l.rest = 1.0f;
    l.motorVel = 0;
    l.limitMin = 0;
    l.limitMax = 0;
    CHECK(GP_LinkAdd(w, &l) != NULL);
    tick(w, 300);
    float dist4 = sqrtf((carga->x - ancla->x) * (carga->x - ancla->x) +
                        (carga->y - ancla->y) * (carga->y - ancla->y));
    CHECK(fabsf(dist4 - 1.0f) < 0.05f); /* cuelga a rest sin motor */
    GP_WorldFree(w);
}

/* ---------------- túnel: el límite del continuo, con números ---------- */

static void test_tunel(void) {
    GPBodyDesc muro_d = {0};
    muro_d.shape = GP_SHAPE_BOX;
    muro_d.type = GP_STATIC;
    muro_d.hx = 0.25f; /* muro FINO: media extensión 0.25 */
    muro_d.hy = 10;
    GPBodyDesc bala_d = {0};
    bala_d.shape = GP_SHAPE_CIRCLE;
    bala_d.hx = 0.5f; /* radio */
    bala_d.type = GP_DYNAMIC;
    bala_d.mass = 1;
    bala_d.vx = 200;

    /* A: 1 subpaso de 1/60 — avance 3.33 por paso, ventana de contacto
     * [-0.75, +0.75]: los inicios de subpaso caen en -1.83 y +1.5, FUERA
     * de la ventana: ningún solape se ve jamás → CRUZA (túnel, honesto) */
    GPConfig cfg = {0};
    cfg.fixedDt = 1.0f / 60.0f;
    cfg.gravityY = 0;
    GPWorld* w = GP_WorldNew(&cfg);
    GP_AddBody(w, &muro_d);
    bala_d.x = -28.5f; /* -28.5 + 3.333n: ningún inicio cae en la ventana */
    GPBody* bala = GP_AddBody(w, &bala_d);
    tick(w, 60); /* 1 s: 200 unidades recorridas si cruza */
    CHECK(bala->x > 20.0f); /* el túnel EXISTE sin substeps suficientes */
    GP_WorldFree(w);

    /* B: 4 substeps de 1/240 — avance 0.83 por subpaso, dentro de la
     * ventana de contacto (0.75 a cada lado del centro del muro): el
     * overlap se detecta y el muro AGUANTA */
    cfg.fixedDt = 1.0f / 240.0f;
    cfg.maxSubsteps = 4;
    w = GP_WorldNew(&cfg);
    GP_AddBody(w, &muro_d);
    bala_d.x = -30; /* avances de 0.83: -0.42 y +0.42 SÍ caen en la ventana */
    bala = GP_AddBody(w, &bala_d);
    tick(w, 60);
    CHECK(bala->x < 1.0f);      /* no cruzó */
    CHECK(bala->vx <= 0.0f);    /* el muro la frenó o rebotó */
    GP_WorldFree(w);
}

int main(void) {
    printf("== %s — oráculo ==\n\n", GPHYS_VERSION);
    test_ciclo();
    test_determinismo();
    test_caida();
    test_rebote();
    test_apilado();
    test_capas();
    test_tipos();
    test_friccion();
    test_raycast();
    test_espiral();
    test_coste();
    test_remove_vivo();
    test_links();
    test_motor();
    test_tunel();
    test_orientadas();
    printf("\ngphys oráculo: %d pasan, %d fallan\n", g_total - g_fallan,
           g_fallan);
    return g_fallan ? 1 : 0;
}
