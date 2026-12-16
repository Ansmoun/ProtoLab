/* fps_core.c — núcleo determinista del prototipo FPS (carril OMEGA)
 * Ver fps_core.h. C99, sin malloc, sin raylib, sin relojes: todo el
 * tiempo entra por FP_SimTick(dt). Misma semilla + mismos inputs =
 * misma traza (oráculo ×2). */
#include "fps_core.h"

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float fp_clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float fp_dist(FP_Vec2 a, FP_Vec2 b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

static FP_Vec2 fp_norm(FP_Vec2 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y);
    if (len <= 1e-6f) return (FP_Vec2){0.0f, 0.0f};
    return (FP_Vec2){v.x / len, v.y / len};
}

/* ---------------- mapa ---------------------------------------------- */

void FP_MapBox(FP_Map* m, int w, int h, float cell) {
    memset(m, 0, sizeof *m);
    if (w < 3) w = 3;
    if (h < 3) h = 3;
    if (w > FP_MAP_MAX) w = FP_MAP_MAX;
    if (h > FP_MAP_MAX) h = FP_MAP_MAX;
    m->w = w;
    m->h = h;
    m->cell = cell;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (x == 0 || y == 0 || x == w - 1 || y == h - 1)
                m->solid[y * w + x] = 1;
}

void FP_MapWallBox(FP_Map* m, int x0, int y0, int x1, int y1) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            if (x >= 0 && y >= 0 && x < m->w && y < m->h)
                m->solid[y * m->w + x] = 1;
}

bool FP_MapSolid(const FP_Map* m, int cx, int cy) {
    if (cx < 0 || cy < 0 || cx >= m->w || cy >= m->h) return true;
    return m->solid[cy * m->w + cx] != 0;
}

void FP_MapWorldToCell(const FP_Map* m, float wx, float wy, int* cx, int* cy) {
    *cx = (int)(wx / m->cell);
    *cy = (int)(wy / m->cell);
}

FP_Vec2 FP_MapCellCenter(const FP_Map* m, int cx, int cy) {
    return (FP_Vec2){(cx + 0.5f) * m->cell, (cy + 0.5f) * m->cell};
}

/* DDA sobre el grid (Amanatides & Woo): celdas cruzadas por el rayo. */
bool FP_MapLos(const FP_Map* m, FP_Vec2 a, FP_Vec2 b) {
    float c = m->cell;
    float ax = a.x / c, ay = a.y / c;
    float bx = b.x / c, by = b.y / c;
    int cx = (int)ax, cy = (int)ay;
    int gx = (int)bx, gy = (int)by;
    if (FP_MapSolid(m, cx, cy) || FP_MapSolid(m, gx, gy)) return false;
    float dx = bx - ax, dy = by - ay;
    int stepx = dx > 0 ? 1 : -1;
    int stepy = dy > 0 ? 1 : -1;
    float tMaxX = dx != 0.0f
        ? ((dx > 0 ? (float)(cx + 1) - ax : ax - (float)cx) / fabsf(dx))
        : 1e30f;
    float tMaxY = dy != 0.0f
        ? ((dy > 0 ? (float)(cy + 1) - ay : ay - (float)cy) / fabsf(dy))
        : 1e30f;
    float tDeltaX = dx != 0.0f ? 1.0f / fabsf(dx) : 1e30f;
    float tDeltaY = dy != 0.0f ? 1.0f / fabsf(dy) : 1e30f;
    float tMaxLimit = 1.0f; /* paramétrico hasta b */
    while (!(cx == gx && cy == gy)) {
        if (tMaxX < tMaxY) {
            if (tMaxX > tMaxLimit) break;
            cx += stepx;
            tMaxX += tDeltaX;
        } else {
            if (tMaxY > tMaxLimit) break;
            cy += stepy;
            tMaxY += tDeltaY;
        }
        if (FP_MapSolid(m, cx, cy)) return false;
    }
    return true;
}

/* ---------------- A* sobre grid (STUB de gnav, capacidad F3) --------- */

void FP_NavInit(FP_Nav* n, const FP_Map* m) {
    memset(n, 0, sizeof *n);
    n->map = m;
}

static float fp_h(const FP_Map* m, int node, int gx, int gy) {
    int x = node % m->w, y = node / m->w;
    float dx = (float)(x - gx), dy = (float)(y - gy);
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

static void fp_heap_push(FP_Nav* n, const FP_Map* m, int node, int gx, int gy) {
    int i = ++n->heapN;
    n->heap[i] = node;
    while (i > 1) {
        int p = i / 2;
        float fp_ = n->g[n->heap[p]] + fp_h(m, n->heap[p], gx, gy);
        float fi = n->g[n->heap[i]] + fp_h(m, n->heap[i], gx, gy);
        if (fp_ <= fi) break;
        int32_t t = n->heap[p];
        n->heap[p] = n->heap[i];
        n->heap[i] = t;
        i = p;
    }
}

static int fp_heap_pop(FP_Nav* n, const FP_Map* m, int gx, int gy) {
    int top = n->heap[1];
    n->heap[1] = n->heap[n->heapN--];
    int i = 1;
    for (;;) {
        int l = i * 2, r = l + 1, best = i;
        if (l <= n->heapN) {
            float fb = n->g[n->heap[best]] + fp_h(m, n->heap[best], gx, gy);
            float fl = n->g[n->heap[l]] + fp_h(m, n->heap[l], gx, gy);
            if (fl < fb) best = l;
        }
        if (r <= n->heapN) {
            float fb = n->g[n->heap[best]] + fp_h(m, n->heap[best], gx, gy);
            float fr = n->g[n->heap[r]] + fp_h(m, n->heap[r], gx, gy);
            if (fr < fb) best = r;
        }
        if (best == i) break;
        int32_t t = n->heap[best];
        n->heap[best] = n->heap[i];
        n->heap[i] = t;
        i = best;
    }
    return top;
}

static const int fp_nx[4] = {1, -1, 0, 0};
static const int fp_ny[4] = {0, 0, 1, -1};

int FP_NavPath(FP_Nav* n, FP_Vec2 from, FP_Vec2 to, FP_Vec2 path[FP_PATH_MAX]) {
    const FP_Map* m = n->map;
    int sx, sy, gx, gy;
    FP_MapWorldToCell(m, from.x, from.y, &sx, &sy);
    FP_MapWorldToCell(m, to.x, to.y, &gx, &gy);
    if (FP_MapSolid(m, sx, sy) || FP_MapSolid(m, gx, gy)) return 0;
    if (sx == gx && sy == gy) {
        path[0] = FP_MapCellCenter(m, sx, sy);
        return 1;
    }
    n->gen++;
    n->heapN = 0;
    int start = sy * m->w + sx, goal = gy * m->w + gx;
    n->stamp[start] = n->gen;
    n->g[start] = 0.0f;
    n->parent[start] = -1;
    fp_heap_push(n, m, start, gx, gy);
    int found = -1;
    while (n->heapN > 0) {
        int u = fp_heap_pop(n, m, gx, gy);
        if (u == goal) { found = u; break; }
        int ux = u % m->w, uy = u / m->w;
        for (int k = 0; k < 4; k++) {
            int vx = ux + fp_nx[k], vy = uy + fp_ny[k];
            if (FP_MapSolid(m, vx, vy)) continue;
            int v = vy * m->w + vx;
            float ng = n->g[u] + 1.0f;
            if (n->stamp[v] == n->gen && n->g[v] <= ng) continue;
            n->stamp[v] = n->gen;
            n->g[v] = ng;
            n->parent[v] = u;
            fp_heap_push(n, m, v, gx, gy);
        }
    }
    if (found < 0) return 0;
    int rev[FP_PATH_MAX], nrev = 0;
    for (int v = found; v >= 0; v = n->parent[v]) {
        rev[nrev++] = v;
        if (nrev >= FP_PATH_MAX) break;
    }
    int out = 0;
    for (int i = nrev - 1; i >= 0 && out < FP_PATH_MAX; i--) {
        path[out++] = FP_MapCellCenter(m, rev[i] % m->w, rev[i] / m->w);
    }
    return out;
}

/* ---------------- rng ------------------------------------------------ */

void FP_RngSeed(FP_Rng* r, uint32_t seed) {
    r->s = seed ? seed : 0x9E3779B9u;
}

uint32_t FP_RngNext(FP_Rng* r) {
    uint32_t x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->s = x;
    return x;
}

float FP_RngRange(FP_Rng* r, float lo, float hi) {
    uint32_t u = FP_RngNext(r) >> 8; /* 24 bits */
    return lo + (hi - lo) * ((float)u / 16777215.0f);
}

/* ---------------- cfg por dificultad --------------------------------- */

void FP_BotCfgDefault(FP_BotCfg* c, FP_Diff d) {
    memset(c, 0, sizeof *c);
    c->maxSpeed = 5.0f;
    c->seeRange = 22.0f;
    c->seeFovDeg = 110.0f;
    c->hearRange = 16.0f;
    c->memSec = 4.0f;
    c->idealRange = 9.0f;
    c->strafeSec = 0.8f;
    c->fireSec = 0.25f;
    c->dmg = 10.0f;
    switch (d) {
    case FP_DIFF_EASY:
        c->aimErrorDeg = 9.0f; c->reactSec = 0.55f; c->hitProb = 0.35f;
        c->maxSpeed = 4.2f; break;
    case FP_DIFF_NORMAL:
        c->aimErrorDeg = 5.0f; c->reactSec = 0.32f; c->hitProb = 0.5f;
        c->maxSpeed = 5.0f; break;
    case FP_DIFF_HARD:
        c->aimErrorDeg = 2.5f; c->reactSec = 0.18f; c->hitProb = 0.68f;
        c->maxSpeed = 5.6f; break;
    }
}

/* ---------------- movimiento con colisión contra el grid ------------- */

static bool fp_circle_hits_solid(const FP_Map* m, FP_Vec2 p, float r) {
    int x0, y0, x1, y1;
    FP_MapWorldToCell(m, p.x - r, p.y - r, &x0, &y0);
    FP_MapWorldToCell(m, p.x + r, p.y + r, &x1, &y1);
    for (int cy = y0; cy <= y1; cy++) {
        for (int cx = x0; cx <= x1; cx++) {
            if (!FP_MapSolid(m, cx, cy)) continue;
            float nx = fp_clampf(p.x, cx * m->cell, (cx + 1) * m->cell);
            float ny = fp_clampf(p.y, cy * m->cell, (cy + 1) * m->cell);
            float dx = p.x - nx, dy = p.y - ny;
            if (dx * dx + dy * dy < r * r) return true;
        }
    }
    return false;
}

static void fp_move(FP_Sim* s, FP_Vec2* p, float dx, float dy, float r) {
    FP_Vec2 try_ = {p->x + dx, p->y};
    if (!fp_circle_hits_solid(&s->map, try_, r)) p->x = try_.x;
    try_ = (FP_Vec2){p->x, p->y + dy};
    if (!fp_circle_hits_solid(&s->map, try_, r)) p->y = try_.y;
}

/* ---------------- bot: percepción + FSM ------------------------------ */

FP_BotState FP_SimBotState(const FP_Sim* s, int i) {
    return s->bots[i].state;
}

static void fp_set_goal_path(FP_Sim* s, FP_Bot* b, FP_Vec2 goal) {
    b->goal = goal;
    b->pathLen = FP_NavPath(&s->nav, b->pos, goal, b->path);
    b->pathIdx = b->pathLen > 1 ? 1 : 0;
}

static void fp_patrol_pick(FP_Sim* s, FP_Bot* b) {
    const FP_Map* m = &s->map;
    for (int tries = 0; tries < 16; tries++) {
        int cx = (int)(FP_RngNext(&s->rng) % (uint32_t)m->w);
        int cy = (int)(FP_RngNext(&s->rng) % (uint32_t)m->h);
        if (FP_MapSolid(m, cx, cy)) continue;
        fp_set_goal_path(s, b, FP_MapCellCenter(m, cx, cy));
        if (b->pathLen > 0) return;
    }
}

static void fp_bot_move_along_path(FP_Sim* s, FP_Bot* b, float dt) {
    if (b->pathLen <= 0) return;
    FP_Vec2 wp = b->path[b->pathIdx];
    while (fp_dist(b->pos, wp) < s->map.cell * 0.35f) {
        if (b->pathIdx >= b->pathLen - 1) {
            b->pathLen = 0;
            return;
        }
        b->pathIdx++;
        wp = b->path[b->pathIdx];
    }
    FP_Vec2 dir = fp_norm((FP_Vec2){wp.x - b->pos.x, wp.y - b->pos.y});
    fp_move(s, &b->pos, dir.x * b->cfg.maxSpeed * dt,
            dir.y * b->cfg.maxSpeed * dt, 0.4f);
}

/* giro limitado hacia un rumbo (steering de época). */
static void fp_turn_toward(FP_Bot* b, float targetYaw, float dt) {
    float maxTurn = 6.0f * dt;
    float d = targetYaw - b->yaw;
    while (d > (float)M_PI) d -= 2.0f * (float)M_PI;
    while (d < -(float)M_PI) d += 2.0f * (float)M_PI;
    if (d > maxTurn) d = maxTurn;
    if (d < -maxTurn) d = -maxTurn;
    b->yaw += d;
}

static float fp_angle_diff(float yaw, FP_Vec2 dir) {
    float target = atan2f(dir.y, dir.x);
    float d = target - yaw;
    while (d > (float)M_PI) d -= 2.0f * (float)M_PI;
    while (d < -(float)M_PI) d += 2.0f * (float)M_PI;
    return d;
}

/* celda de cobertura: sin LOS al jugador, cerca del bot. */
static bool fp_find_cover(FP_Sim* s, FP_Bot* b, FP_Vec2 player, FP_Vec2* out) {
    const FP_Map* m = &s->map;
    int bcx, bcy;
    FP_MapWorldToCell(m, b->pos.x, b->pos.y, &bcx, &bcy);
    int best = -1;
    float bestD = 1e30f;
    for (int cy = bcy - 6; cy <= bcy + 6; cy++) {
        for (int cx = bcx - 6; cx <= bcx + 6; cx++) {
            if (FP_MapSolid(m, cx, cy)) continue;
            FP_Vec2 c = FP_MapCellCenter(m, cx, cy);
            float d = fp_dist(b->pos, c);
            if (d > 12.0f || d >= bestD) continue;
            if (FP_MapLos(m, c, player)) continue;
            bestD = d;
            best = cy * m->w + cx;
        }
    }
    if (best < 0) return false;
    *out = FP_MapCellCenter(m, best % m->w, best / m->w);
    return true;
}

static void fp_bot_tick(FP_Sim* s, FP_Bot* b, float dt) {
    b->shooting = false;
    FP_Vec2 player = s->playerPos;
    float dist = fp_dist(b->pos, player);
    bool los = FP_MapLos(&s->map, b->pos, player);
    float angToPlayer = fabsf(fp_angle_diff(b->yaw,
        fp_norm((FP_Vec2){player.x - b->pos.x, player.y - b->pos.y})));
    bool inFov = angToPlayer <= b->cfg.seeFovDeg * 0.5f * (float)M_PI / 180.0f;
    bool seen = los && dist <= b->cfg.seeRange && inFov;
    bool heard = s->noiseTick == s->tick && dist <= b->cfg.hearRange;

    /* oír un disparo gira la mirada hacia el ruido (aunque no se vea) */
    if (heard && !seen) {
        fp_turn_toward(b, atan2f(player.y - b->pos.y, player.x - b->pos.x), dt);
    }

    if (seen) {
        b->lastSeen = player;
        b->memLeft = b->cfg.memSec;
        if (b->state != FP_COMBATE) {
            b->reactLeft = b->cfg.reactSec;
            b->fireLeft = 0.0f;
        }
    } else if (b->memLeft > 0.0f) {
        b->memLeft -= dt;
    }

    switch (b->state) {
    case FP_PATRULLA:
        if (seen) { b->state = FP_COMBATE; b->stateSec = 0.0f; break; }
        if (heard) {
            b->state = FP_BUSCAR;
            b->stateSec = 0.0f;
            b->lastSeen = player;
            fp_set_goal_path(s, b, b->lastSeen);
            break;
        }
        if (b->pathLen <= 0 || b->stateSec > 8.0f) {
            fp_patrol_pick(s, b);
            b->stateSec = 0.0f;
        }
        fp_bot_move_along_path(s, b, dt);
        break;

    case FP_BUSCAR:
        if (seen) { b->state = FP_COMBATE; b->stateSec = 0.0f; break; }
        if (b->pathLen <= 0 || fp_dist(b->pos, b->goal) < s->map.cell * 0.5f) {
            b->state = FP_PATRULLA;
            b->stateSec = 0.0f;
            break;
        }
        fp_bot_move_along_path(s, b, dt);
        break;

    case FP_COMBATE: {
        /* mirar al jugador (o a su última posición) */
        FP_Vec2 lookAt = seen ? player : b->lastSeen;
        fp_turn_toward(b, atan2f(lookAt.y - b->pos.y, lookAt.x - b->pos.x), dt);

        if (seen && b->reactLeft > 0.0f) b->reactLeft -= dt;

        /* movimiento: acercarse si lejos, strafe en banda de combate */
        if (!seen && b->memLeft <= 0.0f) {
            b->state = FP_BUSCAR;
            b->stateSec = 0.0f;
            fp_set_goal_path(s, b, b->lastSeen);
            break;
        }
        if (!seen) {
            if (b->pathLen <= 0) fp_set_goal_path(s, b, b->lastSeen);
            fp_bot_move_along_path(s, b, dt);
        } else if (dist > b->cfg.idealRange * 1.3f) {
            FP_Vec2 dir = fp_norm((FP_Vec2){player.x - b->pos.x, player.y - b->pos.y});
            fp_move(s, &b->pos, dir.x * b->cfg.maxSpeed * dt,
                    dir.y * b->cfg.maxSpeed * dt, 0.4f);
            b->pathLen = 0;
        } else {
            /* strafe perpendicular, con replan a A* si hay pared lateral */
            b->strafeLeft -= dt;
            if (b->strafeLeft <= 0.0f) {
                b->strafeDir = FP_RngNext(&s->rng) % 2 == 0 ? 1.0f : -1.0f;
                b->strafeLeft = b->cfg.strafeSec
                    * FP_RngRange(&s->rng, 0.7f, 1.4f);
            }
            FP_Vec2 fwd = fp_norm((FP_Vec2){player.x - b->pos.x, player.y - b->pos.y});
            FP_Vec2 side = {-fwd.y, fwd.x};
            float vx = side.x * b->strafeDir + fwd.x * (dist > b->cfg.idealRange ? 0.4f : 0.0f);
            float vy = side.y * b->strafeDir + fwd.y * (dist > b->cfg.idealRange ? 0.4f : 0.0f);
            FP_Vec2 before = b->pos;
            fp_move(s, &b->pos, vx * b->cfg.maxSpeed * 0.6f * dt,
                    vy * b->cfg.maxSpeed * 0.6f * dt, 0.4f);
            if (fp_dist(before, b->pos) < b->cfg.maxSpeed * 0.6f * dt * 0.25f) {
                /* atascado: replanificar por A* hacia el jugador */
                fp_set_goal_path(s, b, player);
                fp_bot_move_along_path(s, b, dt);
            }
        }

        /* disparo con reacción y error humano */
        if (seen && b->reactLeft <= 0.0f) {
            b->fireLeft -= dt;
            if (b->fireLeft <= 0.0f) {
                b->fireLeft = b->cfg.fireSec;
                b->shooting = true;
                float err = FP_RngRange(&s->rng, -1.0f, 1.0f)
                    * b->cfg.aimErrorDeg * (float)M_PI / 180.0f;
                float falloff = fp_clampf(1.0f - dist / (2.0f * b->cfg.seeRange), 0.0f, 1.0f);
                float hitChance = b->cfg.hitProb * (0.5f + 0.5f * falloff);
                if (fabsf(err) < b->cfg.aimErrorDeg * (float)M_PI / 180.0f * 0.35f
                    && FP_RngNext(&s->rng) % 1000u < (uint32_t)(hitChance * 1000.0f)) {
                    s->playerHp -= b->cfg.dmg;
                }
            }
        }

        /* reposicionarse tras un rato sin ver nada en combate */
        if (b->stateSec > 10.0f && !seen) {
            FP_Vec2 cover;
            if (fp_find_cover(s, b, player, &cover)) {
                b->state = FP_REPOS;
                b->stateSec = 0.0f;
                fp_set_goal_path(s, b, cover);
            } else {
                b->stateSec = 0.0f;
            }
        }
        break;
    }

    case FP_REPOS:
        if (seen) { b->state = FP_COMBATE; b->stateSec = 0.0f; break; }
        if (b->pathLen <= 0 || fp_dist(b->pos, b->goal) < s->map.cell * 0.5f) {
            b->state = FP_BUSCAR;
            b->stateSec = 0.0f;
            break;
        }
        fp_bot_move_along_path(s, b, dt);
        break;
    }

    b->stateSec += dt;
}

/* ---------------- sim ------------------------------------------------ */

void FP_SimInit(FP_Sim* s, uint32_t seed) {
    memset(s, 0, sizeof *s);
    FP_MapBox(&s->map, 24, 24, 2.0f);
    FP_NavInit(&s->nav, &s->map);
    FP_RngSeed(&s->rng, seed);
    s->playerHp = FP_PLAYER_HP;
    s->playerRadius = 0.4f;
}

int FP_SimAddBot(FP_Sim* s, FP_Vec2 pos, const FP_BotCfg* cfg, int hp) {
    if (s->nBots >= FP_BOTS_MAX) return -1;
    FP_Bot* b = &s->bots[s->nBots];
    memset(b, 0, sizeof *b);
    b->cfg = *cfg;
    b->pos = pos;
    b->hp = hp;
    b->strafeDir = 1.0f;
    b->state = FP_PATRULLA;
    b->patrolCell = -1;
    return s->nBots++;
}

void FP_SimTick(FP_Sim* s, float dt, const FP_Input* in) {
    s->tick++;
    /* jugador */
    float spd = 6.0f;
    float fx = cosf(s->playerYaw), fy = sinf(s->playerYaw);
    float vx = fx * in->moveFwd - fy * in->moveSide;
    float vy = fy * in->moveFwd + fx * in->moveSide;
    float vlen = sqrtf(vx * vx + vy * vy);
    if (vlen > 1.0f) { vx /= vlen; vy /= vlen; }
    fp_move(s, &s->playerPos, vx * spd * dt, vy * spd * dt, s->playerRadius);
    s->playerYaw += in->turn;
    if (in->fire) s->noiseTick = s->tick;
    s->playerHp = fp_clampf(s->playerHp, 0.0f, FP_PLAYER_HP);

    /* bots (orden fijo por índice: determinista) */
    for (int i = 0; i < s->nBots; i++) fp_bot_tick(s, &s->bots[i], dt);

    s->tSec += dt;
}

uint32_t FP_SimHash(const FP_Sim* s) {
    uint32_t acc = 2166136261u;
    size_t i;
    /* observable: tick, tSec, jugador, bots */
    uint32_t t = (uint32_t)s->tick;
    acc = (acc ^ t) * 16777619u;
    float tf = (float)s->tSec;
    uint32_t tbits;
    memcpy(&tbits, &tf, sizeof tbits);
    acc = (acc ^ tbits) * 16777619u;
    float pv[4] = {s->playerPos.x, s->playerPos.y, s->playerYaw, s->playerHp};
    for (i = 0; i < 4; i++) {
        memcpy(&tbits, &pv[i], sizeof tbits);
        acc = (acc ^ tbits) * 16777619u;
    }
    for (int b = 0; b < s->nBots; b++) {
        const FP_Bot* bot = &s->bots[b];
        float vals[8] = {bot->pos.x, bot->pos.y, bot->yaw, (float)bot->state,
                         bot->lastSeen.x, bot->lastSeen.y, bot->memLeft,
                         (float)bot->shooting};
        for (i = 0; i < 8; i++) {
            memcpy(&tbits, &vals[i], sizeof tbits);
            acc = (acc ^ tbits) * 16777619u;
        }
    }
    return acc;
}
