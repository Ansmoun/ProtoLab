/* gnav_core.c — A* determinista sobre grid (ver docs/MOTOR.md). */
#include "gnav.h"

#include <string.h>

void GNAV_Init(GNavGrid* g, int w, int h, const unsigned char* solid,
               void* workspace)
{
    if (!g || w <= 0 || h <= 0) return;
    unsigned char* ws = (unsigned char*)workspace;
    g->w = w;
    g->h = h;
    g->solid = solid;
    size_t cells = (size_t)w * (size_t)h;
    g->g = (int32_t*)ws;
    g->f = g->g + cells;
    g->closed = (uint8_t*)(g->f + cells);
    g->heap = (uint16_t*)(g->closed + cells);
    g->came_from = g->heap + cells;
    g->budget_host = 0;
    memset(&g->stats, 0, sizeof g->stats);
}

void GNAV_SetBudget(GNavGrid* g, uint32_t max_expanded)
{
    if (!g) return;
    g->budget_host = max_expanded;
}

static int heur(int x, int y, int x1, int y1, int allow_diag)
{
    int dx = x > x1 ? x - x1 : x1 - x;
    int dy = y > y1 ? y - y1 : y1 - y;
    if (!allow_diag) return GNAV_COST_STRAIGHT * (dx + dy);
    /* octil: max*14 + (min*2)*10 ... costes enteros sin floats:
     * dx>=dy: 14*dx - 4*dy; si no, 14*dy - 4*dx */
    return dx >= dy ? GNAV_COST_DIAG * dx - 4 * dy
                    : GNAV_COST_DIAG * dy - 4 * dx;
}

/* heap binario MIN con desempate FIJO: (f, h, índice) */
static int mejor(const GNavGrid* g, int a, int b, int hx1, int hy1,
                 int allow_diag)
{
    if (g->f[a] != g->f[b]) return g->f[a] < g->f[b] ? a : b;
    int ha = heur(a % g->w, a / g->w, hx1, hy1, allow_diag);
    int hb = heur(b % g->w, b / g->w, hx1, hy1, allow_diag);
    if (ha != hb) return ha < hb ? a : b;
    return a < b ? a : b;
}

static void heap_push(GNavGrid* g, int idx, int hx1, int hy1, int allow_diag)
{
    int i = g->heap_n++;
    g->heap[i] = (uint16_t)idx;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (mejor(g, g->heap[p], g->heap[i], hx1, hy1, allow_diag)
            == g->heap[p]) break;
        uint16_t t = g->heap[p]; g->heap[p] = g->heap[i]; g->heap[i] = t;
        i = p;
    }
}

static int heap_pop(GNavGrid* g, int hx1, int hy1, int allow_diag)
{
    int top = g->heap[0];
    g->heap[0] = g->heap[--g->heap_n];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < g->heap_n &&
            mejor(g, g->heap[l], g->heap[m], hx1, hy1, allow_diag)
            == g->heap[l]) m = l;
        if (r < g->heap_n &&
            mejor(g, g->heap[r], g->heap[m], hx1, hy1, allow_diag)
            == g->heap[r]) m = r;
        if (m == i) break;
        uint16_t t = g->heap[m]; g->heap[m] = g->heap[i]; g->heap[i] = t;
        i = m;
    }
    return top;
}

static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
static const int DY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

GNavResult GNAV_Path(GNavGrid* g, int x0, int y0, int x1, int y1,
                     int allow_diag, int16_t* out, int max_out, int* out_n)
{
    if (out_n) *out_n = 0;
    if (!g || !g->solid || !out || !out_n || max_out < 1 ||
        x0 < 0 || y0 < 0 || x1 < 0 || y1 < 0 ||
        x0 >= g->w || y0 >= g->h || x1 >= g->w || y1 >= g->h)
        return GNAV_ERR_ARG;
    if (g->solid[y0 * g->w + x0] || g->solid[y1 * g->w + x1])
        return GNAV_ERR_ARG;

    int w = g->w, cells = g->w * g->h;
    memset(g->closed, 0, (size_t)cells);
    for (int i = 0; i < cells; i++) g->g[i] = INT32_MAX;
    g->heap_n = 0;
    g->stats.budget = g->budget_host ? g->budget_host : (uint32_t)cells;
    g->stats.expanded = 0;
    g->stats.hit_budget = false;

    int start = y0 * w + x0, goal = y1 * w + x1;
    g->g[start] = 0;
    g->f[start] = heur(x0, y0, x1, y1, allow_diag);
    g->came_from[start] = (uint16_t)start;
    heap_push(g, start, x1, y1, allow_diag);

    int dirs = allow_diag ? 8 : 4;
    bool llego = false;
    while (g->heap_n > 0) {
        if (g->stats.expanded >= g->stats.budget) {
            g->stats.hit_budget = true;
            return GNAV_ERR_NOROUTE;   /* fail visible, sin congelarse */
        }
        int cur = heap_pop(g, x1, y1, allow_diag);
        if (g->closed[cur]) continue;
        g->closed[cur] = 1;
        g->stats.expanded++;
        if (cur == goal) { llego = true; break; }

        int cx = cur % w, cy = cur / w;
        for (int d = 0; d < dirs; d++) {
            int nx = cx + DX[d], ny = cy + DY[d];
            if (nx < 0 || ny < 0 || nx >= w || ny >= g->h) continue;
            if (g->solid[ny * w + nx]) continue;
            if (d >= 4) {   /* sin cortar esquinas: diagonal exige los
                               dos ortogonales libres */
                if (g->solid[cy * w + nx] || g->solid[ny * w + cx]) continue;
            }
            int ni = ny * w + nx;
            if (g->closed[ni]) continue;
            int step = (d >= 4) ? GNAV_COST_DIAG : GNAV_COST_STRAIGHT;
            int ng = g->g[cur] + step;
            if (ng < g->g[ni]) {
                g->g[ni] = ng;
                g->f[ni] = ng + heur(nx, ny, x1, y1, allow_diag);
                g->came_from[ni] = (uint16_t)cur;
                heap_push(g, ni, x1, y1, allow_diag);
            }
        }
    }

    if (!llego) return GNAV_ERR_NOROUTE;

    /* reconstruir: contar waypoints (sin origen, con destino), cap, y
     * rellenar hacia atrás — determinista y sin malloc */
    int total = 0;
    int cur = goal;
    while (cur != start) {
        total++;
        cur = g->came_from[cur];
    }
    if (2 * total > max_out) return GNAV_ERR_CAP;
    int i = total;
    cur = goal;
    while (cur != start) {
        i--;
        out[2 * i] = (int16_t)(cur % w);
        out[2 * i + 1] = (int16_t)(cur / w);
        cur = g->came_from[cur];
    }
    *out_n = total;
    g->stats.waypoints = (uint32_t)total;
    return GNAV_OK;
}
