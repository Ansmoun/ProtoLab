/* demo_gnav.c — demo M3-3: IA que PERSIGUE evitando muros (headless).
 *
 * Un perseguidor replanifica cada 30 ticks hacia un objetivo que se mueve
 * en patrón determinista; entre replanificaciones camina hacia el
 * siguiente waypoint de SU plan (A* 8-dir con presupuesto). La traza de
 * posiciones se emite dos veces desde el mismo estado: byte a byte
 * idéntica (determinismo del par módulo+host). A/B con muros: el mapa
 * con muro central produce trazas distintas y más largas que el vacío
 * (números, no a ojo: la traza de celdas difiere byte a byte aunque el
 * número de pasos coincida). El reloj solo mide, nunca decide.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "gnav.h"

#define W 16
#define H 12

static unsigned char mapa[W * H];
static unsigned char ws[GNAV_WORK_BYTES(W, H)];
static char traza[8192];

static void traza_add(const char* fmt, ...) {
    char line[96];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(traza);
    if (n + strlen(line) + 2 < sizeof traza) {
        if (n > 0) traza[n++] = '\n';
        strcpy(traza + n, line);
    }
}

typedef struct {
    int x, y;          /* celda actual del perseguidor             */
    int objetivo_x, objetivo_y;
    int tick;
    int replans, budget_fails;
    int16_t plan[256];
    int plan_n, plan_i;
} Cazador;

static void objetivo(Cazador* c) {
    /* patrón determinista: recorre el interior en rectángulo */
    static const int RUTA[8][2] = {
        { 3, 2 }, { 10, 2 }, { 12, 5 }, { 10, 9 },
        { 3, 9 }, { 1, 6 }, { 3, 2 }, { 8, 5 }
    };
    int k = (c->tick / 120) % 8;
    c->objetivo_x = RUTA[k][0];
    c->objetivo_y = RUTA[k][1];
}

static void replan(Cazador* c, GNavGrid* g) {
    c->replans++;
    if (GNAV_Path(g, c->x, c->y, c->objetivo_x, c->objetivo_y,
                  1, c->plan, 256, &c->plan_n) != GNAV_OK) {
        c->plan_n = 0;
        c->budget_fails++;
    }
    c->plan_i = 0;
}

static void frame(Cazador* c, GNavGrid* g) {
    c->tick++;
    objetivo(c);
    if (c->tick % 30 == 1 || c->plan_i >= c->plan_n) replan(c, g);
    if (c->plan_i < c->plan_n) {
        c->x = c->plan[2 * c->plan_i];
        c->y = c->plan[2 * c->plan_i + 1];
        c->plan_i++;
    }
    if (c->tick % 30 == 0)
        traza_add("t=%d cazador=(%d,%d) objetivo=(%d,%d) plan=%d",
                  c->tick, c->x, c->y, c->objetivo_x, c->objetivo_y,
                  c->plan_n);
}

static void mapa_con_muros(void) {
    memset(mapa, 0, sizeof mapa);
    for (int x = 0; x < W; x++) { mapa[x] = 1; mapa[(H - 1) * W + x] = 1; }
    for (int y = 0; y < H; y++) { mapa[y * W] = 1; mapa[y * W + W - 1] = 1; }
    /* muro central con hueco: obliga a rodear o pasar por el hueco */
    for (int y = 2; y <= 8; y++) if (y != 5) mapa[y * W + 8] = 1;
}

static void corre(char* salida, size_t cap) {
    traza[0] = '\0';
    Cazador c = { 0 };
    c.x = 2; c.y = 6;
    GNavGrid g;
    mapa_con_muros();
    GNAV_Init(&g, W, H, mapa, ws);
    while (c.tick < 300) frame(&c, &g);
    (void)salida; (void)cap;
}

int main(void) {
    corre(NULL, 0);
    char copia[8192];
    memcpy(copia, traza, sizeof copia);
    corre(NULL, 0);                      /* ×2: mismo estado, misma traza */
    int identica = memcmp(copia, traza, sizeof copia) == 0;

    GNavGrid g;
    mapa_con_muros();
    GNAV_Init(&g, W, H, mapa, ws);
    int16_t p1[512], p2[512]; int n1 = 0, n2 = 0;
    GNAV_Path(&g, 2, 6, 12, 6, 1, p1, 512, &n1);  /* con muro central */
    memset(mapa, 0, sizeof mapa);
    for (int x = 0; x < W; x++) { mapa[x] = 1; mapa[(H - 1) * W + x] = 1; }
    for (int y = 0; y < H; y++) { mapa[y * W] = 1; mapa[y * W + W - 1] = 1; }
    GNavGrid g2;
    GNAV_Init(&g2, W, H, mapa, ws);
    GNAV_Path(&g2, 2, 6, 12, 6, 1, p2, 512, &n2); /* sin muro central */
    int mismos = (n1 == n2) &&
                 memcmp(p1, p2, sizeof(int16_t) * 2 * n1) == 0;
    int cruza_muro = 0;
    for (int i = 0; i < n1; i++) {
        int px = p1[2 * i], py = p1[2 * i + 1];
        if (px == 8 && py != 5) cruza_muro = 1;
    }

    printf("%s", traza);
    printf("determinismo ×2: %s\n", identica ? "IDENTICO" : "DIFIERE");
    printf("A/B muro: con muro=%d wp, sin muro=%d wp "
           "(mismos=%d, cruza_muro=%d)\n", n1, n2, mismos, cruza_muro);
    return (identica && !mismos && !cruza_muro) ? 0 : 1;
}
