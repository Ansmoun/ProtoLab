/* gworld — sonda G1 del MANIFIESTO-PARIDAD: entidades+componentes+query.
 *
 * Criterio: escena 10k entidades, iteración estable ×2 runs idénticos.
 * Determinista de extremo a extremo: sin reloj, sin azar; la traza de
 * hashes por pasada se compara byte a byte entre dos mundos independientes.
 */
#include <stdio.h>
#include <string.h>

#include "gworld.h"

#define N 10000

typedef struct {
    float x, y;
    int hp;
} Pos;

typedef struct {
    int health;
} Health;

static uint64_t fnv(uint64_t h, const void* d, size_t n) {
    const unsigned char* b = d;
    for (size_t i = 0; i < n; i++) {
        h ^= b[i];
        h *= 1099511628211ull;
    }
    return h;
}

/* una "frame" del juego: tick de fases con orden fijo del mundo */
static uint64_t frame(int step) {
    uint64_t h = fnv(0xcbf29ce484222325ull, &step, sizeof(step));
    /* query por tipo en orden de índice (determinista) */
    for (GWEntity e = GW_QueryFirst(0); e; e = GW_QueryNext(0, e)) {
        Pos* p = GW_Get(e, 0);
        p->x += 0.5f;
        p->y -= 0.25f;
        p->hp = (p->hp + 1) % 100;
        h = fnv(h, &p->x, sizeof(p->x));
        h = fnv(h, &p->hp, sizeof(p->hp));
    }
    for (GWEntity e = GW_QueryFirst(1); e; e = GW_QueryNext(1, e)) {
        Health* s = GW_Get(e, 1);
        s->health -= (step % 3 == 0) ? 1 : 0;
        h = fnv(h, &s->health, sizeof(s->health));
    }
    return h;
}

static void guion(uint64_t* traza, int nSteps) {
    GWConfig cfg = {.maxEntities = N + 64, .maxTypes = 2};
    if (GW_Init(&cfg) != GW_OK) {
        printf("G1: ERROR init\n");
        return;
    }
    GWCompType t0 = {.slotSize = sizeof(Pos), .maxSlots = N + 64, .name = "pos"};
    GWCompType t1 = {.slotSize = sizeof(Health), .maxSlots = N / 2, .name = "salud"};
    GW_RegisterType(&t0);
    GW_RegisterType(&t1);
    int withHealth = 0;
    for (int i = 0; i < N; i++) {
        GWEntity ents_i = GW_Spawn();
        Pos p = {.x = (float)(i % 100), .y = (float)(i / 100), .hp = i % 100};
        GW_Attach(ents_i, 0, &p);
        if (i % 2 == 0) {
            Health s = {.health = 10 + (i % 7)};
            GW_Attach(ents_i, 1, &s);
            withHealth++;
        }
    }
    /* iteración estable DENTRO de un run: dos pasadas consecutivas de query
     * (sin mutar) dan el mismo recorrido */
    uint64_t a = 0, b = 0;
    for (GWEntity e = GW_QueryFirst(0); e; e = GW_QueryNext(0, e))
        a = fnv(a, &e, sizeof(e));
    for (GWEntity e = GW_QueryFirst(0); e; e = GW_QueryNext(0, e))
        b = fnv(b, &e, sizeof(e));
    if (a != b) printf("G1: FAIL recorrido no estable\n");
    for (int step = 0; step < nSteps; step++)
        traza[step] = frame(step);
    const GWStats* st = GW_Stats();
    printf("G1: %u vivas (%d con salud), 2 tipos, %d pasos, hash final %016llx\n",
           st->live, withHealth, nSteps, (unsigned long long)traza[nSteps - 1]);
    GW_Shutdown();
}

int main(void) {
    printf("== gworld %s — sonda G1 del MANIFIESTO (10k entidades) ==\n\n",
           GWORLD_VERSION);
    enum { STEPS = 60 };
    static uint64_t t1[STEPS], t2[STEPS];
    guion(t1, STEPS);
    guion(t2, STEPS);
    printf("dos mundos independientes, misma traza byte a byte: %s\n",
           memcmp(t1, t2, sizeof(t1)) == 0 ? "SÍ" : "NO (!!)");
    return 0;
}
