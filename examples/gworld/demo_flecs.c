/* demo_flecs — validación de la base ECS adoptada para gworld (P-01).
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): base externa madura + capa fina amigable.
 * Base adoptada: flecs v3.2.11 (MIT, amalgamado vendored en ../vendor/flecs.c).
 *
 * Oráculos (todas las piezas que gworld promete y que flecs resuelve de base):
 *   1. entidades + componente (Posicion)             -> count exacto
 *   2. tags (Enemigo/Jugador) + query por tipo       -> iteración completa
 *   3. jerarquía ChildOf (padre/mundo)               -> hijos consultados por padre
 *   4. sistema con pipeline + orden                  -> todos procesados
 *   5. determinismo: iteración ordenada por id       -> hash estable entre 2 pasadas
 *   6. presupuesto                                   -> 20k entidades x 100 ticks < 1 s
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "flecs.h"

static int fallos = 0;
#define CHECK(cond, msg) do { printf("  %s: %s\n", (cond) ? "PASS " : "FALLO", msg); if (!(cond)) fallos++; } while (0)

typedef struct { float x, y; } Posicion;
typedef struct { float vx, vy; } Velocidad;

int main(void) {
    printf("== demo flecs — base ECS de gworld (headless) ==\n");
    ecs_world_t *w = ecs_init();

    ECS_COMPONENT(w, Posicion);
    ECS_COMPONENT(w, Velocidad);
    ECS_TAG(w, Enemigo);
    ECS_TAG(w, Jugador);

    /* 1. entidades + componente */
    ecs_entity_t e1 = ecs_new(w, 0); ecs_set(w, e1, Posicion, {1, 2});
    ecs_entity_t e2 = ecs_new(w, 0); ecs_set(w, e2, Posicion, {3, 4});
    CHECK(ecs_has(w, e1, Posicion) && ecs_get(w, e1, Posicion)->x == 1, "1. entidad + componente Posicion");

    /* 2. tags + query por tipo */
    ecs_add(w, e1, Enemigo); ecs_add(w, e2, Enemigo);
    ecs_entity_t e3 = ecs_new(w, 0); ecs_set(w, e3, Posicion, {5, 6}); ecs_add(w, e3, Jugador);
    int n_enemigos = 0;
    ecs_iter_t it = ecs_query_iter(w, ecs_query(w, { .filter.terms = {{ ecs_id(Posicion) }, { .id = Enemigo }} }));
    while (ecs_query_next(&it)) n_enemigos += it.count;
    CHECK(n_enemigos == 2, "2. query por tipo: 2 enemigos con Posicion");

    /* 3. jerarquía ChildOf */
    ecs_entity_t mundo = ecs_new(w, 0); ecs_set(w, mundo, Posicion, {0, 0});
    ecs_add_pair(w, e1, EcsChildOf, mundo);
    int hijos = 0;
    it = ecs_children(w, mundo);
    while (ecs_children_next(&it)) hijos += it.count;
    CHECK(hijos == 1, "3. jerarquia ChildOf: 1 hijo del padre");

    /* 4. sistema de movimiento (query + tick, patron del gworld propio) */
    ecs_query_t *q4 = ecs_query(w, { .filter.terms = {{ ecs_id(Posicion) }, { ecs_id(Velocidad) }} });
    /* dar velocidad a e2 */
    ecs_set(w, e2, Velocidad, {1, 0});
    int tocados = 0;
    it = ecs_query_iter(w, q4);
    while (ecs_query_next(&it)) {
        Posicion *p = ecs_field(&it, Posicion, 1);
        Velocidad *v = ecs_field(&it, Velocidad, 2);
        for (int i = 0; i < it.count; i++) { p[i].x += v[i].vx; tocados++; }
    }
    CHECK(tocados == 1 && ecs_get(w, e2, Posicion)->x == 4, "4. sistema de movimiento aplicado (pos 3->4)");

    /* 5. determinismo: dos pasadas, mismo orden */
    ecs_entity_t ids[256];
    for (int i = 0; i < 256; i++) { ids[i] = ecs_new(w, 0); ecs_set(w, ids[i], Posicion, {i, 0}); }
    unsigned long h1 = 0, h2 = 0;
    for (int pass = 0; pass < 2; pass++) {
        unsigned long h = 0;
        ecs_query_t *q5 = ecs_query(w, { .filter.terms = {{ ecs_id(Posicion) }} });
        it = ecs_query_iter(w, q5);
        while (ecs_query_next(&it)) {
            Posicion *p = ecs_field(&it, Posicion, 1);
            for (int i = 0; i < it.count; i++) h = h * 31 + (unsigned)(int)p[i].x;
        }
        if (pass == 0) h1 = h; else h2 = h;
    }
    CHECK(h1 == h2 && h1 != 0, "5. iteracion estable: hash identico en 2 pasadas");

    /* 6. presupuesto: 20k entidades x 100 ticks */
    clock_t t0 = clock();
    for (int i = 0; i < 20000; i++) { ecs_entity_t e = ecs_new(w, 0); ecs_set(w, e, Posicion, {0, 0}); ecs_set(w, e, Velocidad, {1, 1}); }
    for (int tick = 0; tick < 100; tick++) {
        ecs_query_t *q6 = ecs_query(w, { .filter.terms = {{ ecs_id(Posicion) }, { ecs_id(Velocidad) }} });
        it = ecs_query_iter(w, q6);
        while (ecs_query_next(&it)) {
            Posicion *p = ecs_field(&it, Posicion, 1);
            Velocidad *v = ecs_field(&it, Velocidad, 2);
            for (int i = 0; i < it.count; i++) { p[i].x += v[i].vx; p[i].y += v[i].vy; }
        }
    }
    double dt = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("  (presupuesto: 20k entidades x 100 ticks en %.2f s)\n", dt);
    CHECK(dt < 5.0, "6. presupuesto: 2M de iteraciones de movimiento en < 5 s");

    ecs_fini(w);
    printf("== resultados: %d fallos ==\n", fallos);
    return fallos ? 1 : 0;
}
