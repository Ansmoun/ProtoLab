/* fuzz_gnav.c — fuzz determinista de gnav sobre gtest (F0).
 *
 * Modelo EXACTO: BFS sobre el MISMO grid aleatorio decide alcanzabilidad
 * (8-dir o 4-dir, con la misma regla de no cortar esquinas); cada camino
 * OK se valida invariante a invariante (rango, sin sólidos, pasos
 * legales, sin corte de esquinas, extremo = destino, stats contables) y
 * la misma consulta re-ejecutada debe ser memcmp idéntico (contrato de
 * determinismo bit a bit con gsave/gnet/replay).
 * Un NOROUTE exige: no-alcanzable, o presupuesto agotado con
 * stats.hit_budget coherente y expanded == budget.
 *
 * Golden byte a byte: digest FNV-1a 64 acumulado de (resultado, n,
 * waypoints, stats) por iteración → ../../test/gnav/golden/fuzz_lotes_v1.bin.
 */
#include "gnav.h"
#include "../../modules/gtest/src/gtest.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static GTTester* g_t;
#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

#define FZ_MAXW 20
#define FZ_MAXH 20
#define FZ_ITER 20000u

typedef struct {
    unsigned char solid[FZ_MAXW * FZ_MAXH];
    unsigned char ws[GNAV_WORK_BYTES(FZ_MAXW, FZ_MAXH)];
    int16_t path[2 * FZ_MAXW * FZ_MAXH];
    int16_t path2[2 * FZ_MAXW * FZ_MAXH];
    unsigned char vis[FZ_MAXW * FZ_MAXH];
    int queue[FZ_MAXW * FZ_MAXH];
    uint64_t digest;
} Fz;

/* LCG propio del fuzz: sembrado por (caso, a, b) de GT_Fuzz, así los
 * mismos casos salen para la misma (semilla, iteraciones). */
static uint32_t fz_lcg(uint32_t* s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

static int step_legal(const Fz* m, int w, int x0, int y0,
                      int x1, int y1, int allow_diag) {
    int dx = x1 - x0, dy = y1 - y0;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax > 1 || ay > 1) return 0;
    if (ax == 0 && ay == 0) return 0;
    if (ax && ay) {
        if (!allow_diag) return 0;
        if (m->solid[y0 * w + x1] || m->solid[y1 * w + x0]) return 0;
    }
    return 1;
}

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    Fz* m = (Fz*)ud;
    uint32_t s = caso * 2654435761u ^ a ^ (b * 0x9E3779B9u);
    int failure = 0;

    int w = 6 + (int)(fz_lcg(&s) % (FZ_MAXW - 5));
    int h = 6 + (int)(fz_lcg(&s) % (FZ_MAXH - 5));
    unsigned dens = 15 + fz_lcg(&s) % 30;   /* % de sólidos 15..44 */

    memset(m->solid, 0, (size_t)w * h);
    for (int x = 0; x < w; x++) { m->solid[x] = 1; m->solid[(h - 1) * w + x] = 1; }
    for (int y = 0; y < h; y++) { m->solid[y * w] = 1; m->solid[y * w + w - 1] = 1; }
    for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++)
            if (fz_lcg(&s) % 100 < dens) m->solid[y * w + x] = 1;

    int allow_diag = (int)(fz_lcg(&s) & 1);
    int sx = 1 + (int)(fz_lcg(&s) % (unsigned)(w - 2));
    int sy = 1 + (int)(fz_lcg(&s) % (unsigned)(h - 2));
    int tx = 1 + (int)(fz_lcg(&s) % (unsigned)(w - 2));
    int ty = 1 + (int)(fz_lcg(&s) % (unsigned)(h - 2));

    /* modelo EXACTO: BFS con la misma vecindad y regla de esquinas */
    memset(m->vis, 0, (size_t)w * h);
    int qn = 0, qh = 0, alcanza = 0;
    if (!m->solid[sy * w + sx]) {
        m->vis[sy * w + sx] = 1;
        m->queue[qn++] = sy * w + sx;
    }
    while (qh < qn && !alcanza) {
        int c = m->queue[qh++];
        int cx = c % w, cy = c / w;
        if (cx == tx && cy == ty) { alcanza = 1; break; }
        for (int dy = -1; dy <= 1 && !alcanza; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dy) continue;
                if (dx && dy && !allow_diag) continue;
                int nx = cx + dx, ny = cy + dy;
                if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                if (m->solid[ny * w + nx] || m->vis[ny * w + nx]) continue;
                if (dx && dy && (m->solid[cy * w + nx] ||
                                 m->solid[ny * w + cx])) continue;
                m->vis[ny * w + nx] = 1;
                m->queue[qn++] = ny * w + nx;
            }
    }

    GNavGrid g;
    GNAV_Init(&g, w, h, m->solid, m->ws);
    uint32_t mode = fz_lcg(&s) % 4u;   /* 0/3=default, a veces techo chico */
    if (mode == 1) GNAV_SetBudget(&g, 1 + fz_lcg(&s) % 32u);
    else if (mode == 2) GNAV_SetBudget(&g, 1 + fz_lcg(&s) % 3u);

    int n = 0;
    GNavResult r = GNAV_Path(&g, sx, sy, tx, ty, allow_diag,
                             m->path, FZ_MAXW * FZ_MAXH, &n);

    if (m->solid[sy * w + sx] || m->solid[ty * w + tx]) {
        if (r != GNAV_ERR_ARG) failure = 1;
    } else if (r == GNAV_OK) {
        if (!alcanza) failure = 2;
        else if (n < 0 || (n == 0 && !(sx == tx && sy == ty))) failure = 3;
        else if (n == 0) { /* origen == destino: camino vacío válido */ }
        else {
            int px = sx, py = sy, mal = 0;
            for (int i = 0; i < n; i++) {
                int wx = m->path[2 * i], wy = m->path[2 * i + 1];
                if (wx <= 0 || wy <= 0 || wx >= w - 1 || wy >= h - 1 ||
                    m->solid[wy * w + wx] ||
                    !step_legal(m, w, px, py, wx, wy, allow_diag)) {
                    mal = 1; break;
                }
                px = wx; py = wy;
            }
            if (mal) failure = 4;
            else if (px != tx || py != ty) failure = 5;
            else if (g.stats.waypoints != (uint32_t)n) failure = 6;
            else if (g.stats.expanded < (uint32_t)n) failure = 7;
            else {
                /* determinismo: la misma consulta → memcmp idéntico */
                int n2 = 0;
                if (GNAV_Path(&g, sx, sy, tx, ty, allow_diag,
                              m->path2, FZ_MAXW * FZ_MAXH, &n2) != GNAV_OK ||
                    n2 != n ||
                    memcmp(m->path, m->path2, sizeof(int16_t) * 2 * n) != 0)
                    failure = 8;
            }
        }
    } else if (r == GNAV_ERR_NOROUTE) {
        if (alcanza && !g.stats.hit_budget) failure = 9;
        if (!failure && g.stats.hit_budget &&
            g.stats.expanded != g.stats.budget) failure = 10;
    } else if (r != GNAV_ERR_CAP) {
        failure = 11;
    }

    /* digest FNV del resultado de la iteración (estable haya fallo o no) */
    m->digest ^= (uint64_t)(uint32_t)r;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)(uint32_t)n;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)g.stats.expanded;
    m->digest *= 0x100000001b3ull;
    m->digest ^= (uint64_t)g.stats.hit_budget;
    m->digest *= 0x100000001b3ull;
    for (int i = 0; i < n * 2; i++) {
        m->digest ^= (uint8_t)m->path[i];
        m->digest *= 0x100000001b3ull;
    }
    if (failure) return failure;
    return 0;
}

int main(void) {
    g_t = GT_New("gnav fuzz");
    static Fz m;
    memset(&m, 0, sizeof m);
    m.digest = 0xcbf29ce484222325ull;
    GT_Fuzz(g_t, "gnav", 0x6E47C1u, FZ_ITER, fz_op, &m);
    GT_Golden(g_t, "../../test/gnav/golden/fuzz_lotes_v1.bin", &m.digest,
              sizeof m.digest);
    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
