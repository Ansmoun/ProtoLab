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
        /* empate (o casi) en la esquina: paso diagonal con chequeo de las
           dos celdas ortogonales — simétrico en ambas direcciones */
        int stepX = tMaxX <= tMaxY + 1e-6f && tMaxX <= tMaxLimit;
        int stepY = tMaxY <= tMaxX + 1e-6f && tMaxY <= tMaxLimit;
        if (!stepX && !stepY) break;
        if (stepX) { cx += stepx; tMaxX += tDeltaX; }
        if (stepY) { cy += stepy; tMaxY += tDeltaY; }
        if (FP_MapSolid(m, cx, cy)) return false;
        if (stepX && stepY
            && (FP_MapSolid(m, cx - stepx, cy)
                || FP_MapSolid(m, cx, cy - stepy)))
            return false;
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

/* personalidad por bot (O-F2): variación determinista, sin rng. */
void FP_BotCfgPersonality(FP_BotCfg* c, FP_Diff d, int variant) {
    FP_BotCfgDefault(c, d);
    switch (variant % 4) {
    case 0: /* agresivo: cierra distancia y strafea más rápido */
        c->idealRange *= 0.7f; c->strafeSec *= 0.8f;
        c->seeFovDeg += 10.0f; c->maxSpeed *= 1.05f; break;
    case 1: /* cauteloso: combate a más distancia, memoria larga,
               se mueve sin hacer ruido de pasos */
        c->idealRange *= 1.3f; c->memSec *= 1.3f; c->stealthy = true; break;
    case 2: /* explorador: ve y oye más lejos */
        c->seeRange *= 1.1f; c->hearRange *= 1.2f; break;
    case 3: /* tirador: apunta mejor, dispara algo más lento */
        c->aimErrorDeg *= 0.8f; c->reactSec *= 0.9f; c->fireSec *= 1.1f; break;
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

/* ---------------- objetivos y enemigos -------------------------------- */

/* objetivo: 0 = jugador, 1+i = bot i. -1 = nada. */
static FP_Vec2 fp_target_pos(const FP_Sim* s, int tgt) {
    return tgt == 0 ? s->playerPos : s->bots[tgt - 1].pos;
}

static bool fp_target_alive(const FP_Sim* s, int tgt) {
    if (tgt == 0) return s->playerAlive;
    if (tgt < 1 || tgt > s->nBots) return false;
    return s->bots[tgt - 1].alive;
}

static bool fp_are_enemies(const FP_Sim* s, int teamA, int teamB) {
    if (s->mode == FP_MODE_TDM) return teamA != teamB;
    return true; /* DM: todos contra todos */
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

/* ---------------- spawns --------------------------------------------- */

static void fp_collect_spawns(FP_Sim* s) {
    const FP_Map* m = &s->map;
    s->nSpawns = 0;
    for (int y = 2; y < m->h - 2 && s->nSpawns < FP_SPAWNS_MAX; y++)
        for (int x = 2; x < m->w - 2 && s->nSpawns < FP_SPAWNS_MAX; x++)
            if (!FP_MapSolid(m, x, y))
                s->spawns[s->nSpawns++] = y * m->w + x;
}

/* spawn más lejano a los enemigos vivos y, a igualdad, sin línea de
   visión enemiga (bonus fijo: aparecer a la vista es peor que 10 u más
   de distancia). Determinista: gana el menor índice en empate. */
#define FP_SPAWN_LOS_BONUS 10.0f
static FP_Vec2 fp_pick_spawn(FP_Sim* s, int team) {
    const FP_Map* m = &s->map;
    int best = -1;
    float bestScore = -1e30f;
    for (int i = 0; i < s->nSpawns; i++) {
        FP_Vec2 c = FP_MapCellCenter(m, s->spawns[i] % m->w, s->spawns[i] / m->w);
        float minD = 1e30f;
        bool seen = false;
        if (s->playerAlive && fp_are_enemies(s, team, 0)) {
            minD = fp_dist(c, s->playerPos);
            seen = FP_MapLos(m, c, s->playerPos);
        }
        for (int b = 0; b < s->nBots; b++) {
            if (!s->bots[b].alive) continue;
            if (!fp_are_enemies(s, team, s->bots[b].team)) continue;
            float d = fp_dist(c, s->bots[b].pos);
            if (d < minD) minD = d;
            if (!seen && FP_MapLos(m, c, s->bots[b].pos)) seen = true;
        }
        float score = minD + (seen ? 0.0f : FP_SPAWN_LOS_BONUS);
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    if (best < 0) return FP_MapCellCenter(m, 2, 2);
    return FP_MapCellCenter(m, s->spawns[best] % m->w, s->spawns[best] / m->w);
}

/* ---------------- puntuación y fin de partida ------------------------- */

static void fp_check_win(FP_Sim* s) {
    if (s->scoreLimit <= 0 || s->matchDone) return;
    if (s->mode == FP_MODE_TDM) {
        for (int t = 0; t < FP_TEAM_SCORE_MAX; t++) {
            if (s->teamScore[t] >= s->scoreLimit) {
                s->matchDone = 1;
                s->winner = t;
            }
        }
    } else {
        if (s->playerScore >= s->scoreLimit) {
            s->matchDone = 1;
            s->winner = 0;
        }
        for (int b = 0; b < s->nBots; b++) {
            if (s->bots[b].score >= s->scoreLimit) {
                s->matchDone = 1;
                s->winner = b + 1;
            }
        }
    }
}

/* ---------------- Demolición (rondas, bomba) -------------------------- */

static void fp_event(FP_Sim* s, int type, int actor, int victim) {
    if (s->nEvents >= FP_EVENTS_MAX) {
        memmove(s->events, s->events + 1,
                sizeof(FP_Event) * (FP_EVENTS_MAX - 1));
        s->nEvents = FP_EVENTS_MAX - 1;
    }
    FP_Event* e = &s->events[s->nEvents++];
    e->tick = (uint32_t)s->tick;
    e->type = type;
    e->actor = actor;
    e->victim = victim;
}

static void fp_round_win(FP_Sim* s, int team) {
    if (s->roundEnd) return;
    s->teamScore[team]++;
    s->roundEnd = true;
    s->roundEndLeft = 2.0f;
    fp_event(s, FP_EV_ROUND_END, team, -1);
    if (s->scoreLimit > 0 && s->teamScore[team] >= s->scoreLimit) {
        s->matchDone = 1;
        s->winner = team;
    }
}

/* equipo aniquilado: cierra la ronda (si la bomba no está plantada) */
static void fp_demo_check_wipe(FP_Sim* s) {
    if (s->mode != FP_MODE_DEMO || s->roundEnd) return;
    int atk = s->playerAlive ? 1 : 0, def = 0;
    for (int i = 0; i < s->nBots; i++) {
        if (!s->bots[i].alive) continue;
        if (s->bots[i].team == 0) atk++;
        else def++;
    }
    if (def == 0) { fp_round_win(s, 0); return; }
    if (atk == 0 && !s->bombPlanted) fp_round_win(s, 1);
}

static void fp_round_reset(FP_Sim* s) {
    s->roundEnd = false;
    s->bombPlanted = false;
    s->plantProg = 0.0f;
    s->defuseProg = 0.0f;
    s->bombTimer = 20.0f;
    if (!s->playerAlive || true) {
        s->playerAlive = true;
        s->playerHp = FP_PLAYER_HP;
        s->playerProt = FP_SPAWN_PROT;
        s->playerPos = fp_pick_spawn(s, 0);
    }
    for (int i = 0; i < s->nBots; i++) {
        FP_Bot* b = &s->bots[i];
        b->alive = true;
        b->hp = 100;
        b->protLeft = FP_SPAWN_PROT;
        b->pos = fp_pick_spawn(s, b->team);
        b->state = FP_PATRULLA;
        b->stateSec = 0.0f;
        b->pathLen = 0;
        b->target = -1;
        b->memLeft = 0.0f;
    }
}

static void fp_demo_tick(FP_Sim* s, float dt) {
    if (s->mode != FP_MODE_DEMO || s->roundEnd) return;
    bool atkIn = false, defIn = false;
    if (s->playerAlive
        && fp_dist(s->playerPos, s->bombPos) <= s->bombRadius) atkIn = true;
    for (int i = 0; i < s->nBots; i++) {
        if (!s->bots[i].alive) continue;
        if (fp_dist(s->bots[i].pos, s->bombPos) > s->bombRadius) continue;
        if (s->bots[i].team == 0) atkIn = true;
        else defIn = true;
    }
    if (!s->bombPlanted) {
        if (atkIn && !defIn) {
            s->plantProg += dt / 3.0f;
            if (s->plantProg >= 1.0f) {
                s->bombPlanted = true;
                s->bombTimer = 20.0f;
                s->plantProg = 0.0f;
                fp_event(s, FP_EV_PLANT, 0, -1);
            }
        } else if (s->plantProg > 0.0f) {
            s->plantProg -= dt / 3.0f;
        }
    } else {
        s->bombTimer -= dt;
        if (s->bombTimer <= 0.0f) { fp_round_win(s, 0); return; }
        if (defIn && !atkIn) {
            s->defuseProg += dt / 5.0f;
            if (s->defuseProg >= 1.0f) {
                fp_event(s, FP_EV_DEFUSE, 1, -1);
                fp_round_win(s, 1);
                return;
            }
        } else if (s->defuseProg > 0.0f) {
            s->defuseProg -= dt / 5.0f;
        }
    }
}

/* crédito de baja: killerTeam 0=jugador, 1..n = bot killer-1 */
static void fp_credit_kill(FP_Sim* s, int killer, int victim) {
    fp_event(s, FP_EV_KILL, killer, victim);
    if (s->mode == FP_MODE_DEMO) { fp_demo_check_wipe(s); return; }
    if (s->mode == FP_MODE_ARMS) {
        /* ganar: baja con el arma del último escalón */
        if (killer == 0) {
            if (s->playerTier >= s->ladderN - 1) {
                s->matchDone = 1;
                s->winner = 0;
                return;
            }
            s->playerTier++;
        } else {
            FP_Bot* b = &s->bots[killer - 1];
            if (b->tier >= s->ladderN - 1) {
                s->matchDone = 1;
                s->winner = killer;
                return;
            }
            b->tier++;
        }
        return;
    }
    if (killer == 0) {
        s->playerScore++;
        if (s->mode == FP_MODE_TDM) s->teamScore[0]++;
    } else {
        s->bots[killer - 1].score++;
        if (s->mode == FP_MODE_TDM)
            s->teamScore[s->bots[killer - 1].team % FP_TEAM_SCORE_MAX]++;
    }
    fp_check_win(s);
}

/* ---------------- bot: percepción + FSM ------------------------------ */

FP_BotState FP_SimBotState(const FP_Sim* s, int i) {
    return s->bots[i].state;
}

bool FP_SimBotAlive(const FP_Sim* s, int i) {
    return s->bots[i].alive;
}

static void fp_set_goal_path(FP_Sim* s, FP_Bot* b, FP_Vec2 goal) {
    b->goal = goal;
    b->pathLen = FP_NavPath(&s->nav, b->pos, goal, b->path);
    b->pathIdx = b->pathLen > 1 ? 1 : 0;
}

/* entrar a BUSCAR; flank=true añade un punto lateral al último
   avistamiento (aproximación por el lado, no frontal). */
static void fp_enter_buscar(FP_Sim* s, FP_Bot* b, FP_Vec2 last, bool flank) {
    b->state = FP_BUSCAR;
    b->stateSec = 0.0f;
    b->searchLeft = 2;
    FP_Vec2 goal = last;
    if (flank) {
        FP_Vec2 toLast = fp_norm((FP_Vec2){last.x - b->pos.x, last.y - b->pos.y});
        FP_Vec2 side = {-toLast.y, toLast.x};
        float sgn = FP_RngNext(&s->rng) % 2 == 0 ? 1.0f : -1.0f;
        FP_Vec2 cand = {last.x + side.x * sgn * 8.0f,
                        last.y + side.y * sgn * 8.0f};
        int cx, cy;
        FP_MapWorldToCell(&s->map, cand.x, cand.y, &cx, &cy);
        if (!FP_MapSolid(&s->map, cx, cy)) goal = FP_MapCellCenter(&s->map, cx, cy);
    }
    fp_set_goal_path(s, b, goal);
}

static void fp_patrol_pick(FP_Sim* s, FP_Bot* b) {
    const FP_Map* m = &s->map;
    for (int tries = 0; tries < 16; tries++) {
        int cx = (int)(FP_RngNext(&s->rng) % (uint32_t)m->w);
        int cy = (int)(FP_RngNext(&s->rng) % (uint32_t)m->h);
        if (FP_MapSolid(m, cx, cy)) continue;
        /* Demolición: todos gravitan alrededor del sitio de la bomba */
        if (s->mode == FP_MODE_DEMO
            && fp_dist(FP_MapCellCenter(m, cx, cy), s->bombPos) > 10.0f)
            continue;
        /* TDM: el aliado escolta al jugador (patrulla cerca de él) */
        if (s->mode == FP_MODE_TDM && b->team == 0 && s->playerAlive
            && fp_dist(FP_MapCellCenter(m, cx, cy), s->playerPos) > 14.0f)
            continue;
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
    if (s->tick % 30 == 0 && !b->cfg.stealthy) {
        /* pasos de bot: audibles como los del jugador */
        s->stepTick = s->tick;
        s->stepPos = b->pos;
        s->stepTeam = b->team;
    }
}

/* el objetivo visible más cercano (LOS + alcance + FOV); -1 si ninguno */
static int fp_see_target(FP_Sim* s, FP_Bot* b) {
    int best = -1;
    float bestD = 1e30f;
    for (int cand = 0; cand <= s->nBots; cand++) {
        if (cand == 0) {
            if (!s->playerAlive) continue;
            if (!fp_are_enemies(s, b->team, 0)) continue;
        } else {
            if (cand - 1 == (int)(b - s->bots)) continue;
            if (!s->bots[cand - 1].alive) continue;
            if (!fp_are_enemies(s, b->team, s->bots[cand - 1].team)) continue;
        }
        FP_Vec2 p = fp_target_pos(s, cand);
        float d = fp_dist(b->pos, p);
        if (d > b->cfg.seeRange || d >= bestD) continue;
        if (!FP_MapLos(&s->map, b->pos, p)) continue;
        float ang = fabsf(fp_angle_diff(b->yaw, fp_norm((FP_Vec2){p.x - b->pos.x, p.y - b->pos.y})));
        if (ang > b->cfg.seeFovDeg * 0.5f * (float)M_PI / 180.0f) continue;
        bestD = d;
        best = cand;
    }
    return best;
}

/* celda de cobertura: sin LOS al último objetivo, cerca del bot. */
static bool fp_find_cover(FP_Sim* s, FP_Bot* b, FP_Vec2 threat, FP_Vec2* out) {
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
            if (FP_MapLos(m, c, threat)) continue;
            bestD = d;
            best = cy * m->w + cx;
        }
    }
    if (best < 0) return false;
    *out = FP_MapCellCenter(m, best % m->w, best / m->w);
    return true;
}

/* aplica el daño de una bala del bot a su objetivo; devuelve true si mató */
static bool fp_bot_shoot(FP_Sim* s, FP_Bot* b, int tgt, float dist) {
    float dmg = s->mode == FP_MODE_ARMS ? s->ladder[b->tier].dmg : b->cfg.dmg;
    float falloff = fp_clampf(1.0f - dist / (2.0f * b->cfg.seeRange), 0.0f, 1.0f);
    float hitChance = b->cfg.hitProb * (0.5f + 0.5f * falloff);
    if (FP_RngNext(&s->rng) % 1000u >= (uint32_t)(hitChance * 1000.0f))
        return false;
    if (tgt == 0) {
        if (s->playerProt > 0.0f) return false; /* protección de spawn */
        s->playerHp -= dmg;
        if (s->playerHp <= 0.0f) {
            s->playerAlive = false;
            s->playerDeaths++;
            s->playerRespawnLeft = 2.5f;
            s->deathPos = s->playerPos;
            s->deathYaw = s->playerYaw;
            s->deathKiller = (int)(b - s->bots) + 1;
            s->deathTick = s->tick;
            return true;
        }
        return false;
    }
    FP_Bot* victim = &s->bots[tgt - 1];
    if (victim->protLeft > 0.0f) return false; /* protección de spawn */
    victim->hp -= (int)dmg;
    victim->hurtLeft = 2.0f; /* recién herido: puede buscar cover */
    if (victim->state == FP_PATRULLA || victim->state == FP_REPOS) {
        fp_enter_buscar(s, victim, b->pos, false);
    }
    victim->lastSeen = b->pos;
    if (victim->hp <= 0) {
        victim->alive = false;
        victim->respawnLeft = 3.0f;
        return true;
    }
    return false;
}

static void fp_bot_tick(FP_Sim* s, FP_Bot* b, float dt) {
    b->shooting = false;
    if (b->hurtLeft > 0.0f) b->hurtLeft -= dt;
    int tgt = fp_see_target(s, b);

    if (tgt >= 0) {
        b->lastSeen = fp_target_pos(s, tgt);
        b->memLeft = b->cfg.memSec;
        if (b->target != tgt || b->state != FP_COMBATE) {
            b->reactLeft = b->cfg.reactSec;
            b->fireLeft = 0.0f;
        }
        b->target = tgt;
        if (b->state != FP_COMBATE) {
            b->state = FP_COMBATE;
            b->stateSec = 0.0f;
        }
    } else if (b->memLeft > 0.0f) {
        b->memLeft -= dt;
        if (!fp_target_alive(s, b->target)) b->target = -1;
    } else {
        b->target = -1;
    }

    /* oído: cualquier disparo enemigo cercano gira la mirada y atrae */
    bool heard = s->noiseTick == s->tick
        && fp_dist(b->pos, s->noisePos) <= b->cfg.hearRange
        && fp_are_enemies(s, b->team, s->noiseTeam);
    FP_Vec2 heardPos = s->noisePos;
    /* pasos del jugador: se oyen a la mitad del radio de oído */
    if (!heard && s->stepTick == s->tick && s->stepTeam >= 0
        && fp_dist(b->pos, s->stepPos) <= b->cfg.hearRange * 0.5f
        && fp_are_enemies(s, b->team, s->stepTeam)) {
        heard = true;
        heardPos = s->stepPos;
    }
    if (heard) {
        if (b->state == FP_PATRULLA || b->state == FP_REPOS) {
            fp_enter_buscar(s, b, heardPos, false);
        }
        b->lastSeen = heardPos;
        if (b->memLeft <= 0.0f) b->memLeft = b->cfg.memSec * 0.5f;
        if (tgt < 0) {
            fp_turn_toward(b, atan2f(heardPos.y - b->pos.y,
                                     heardPos.x - b->pos.x), dt);
        }
    }

    switch (b->state) {
    case FP_PATRULLA:
        if (b->pathLen <= 0 || b->stateSec > 8.0f) {
            fp_patrol_pick(s, b);
            b->stateSec = 0.0f;
        }
        fp_bot_move_along_path(s, b, dt);
        break;

    case FP_BUSCAR:
        if (b->pathLen <= 0 || fp_dist(b->pos, b->goal) < s->map.cell * 0.5f) {
            if (b->searchLeft > 0) {
                /* registrar la zona: punto cercano al azar */
                b->searchLeft--;
                const FP_Map* m = &s->map;
                int bcx, bcy;
                FP_MapWorldToCell(m, b->pos.x, b->pos.y, &bcx, &bcy);
                for (int tries = 0; tries < 8; tries++) {
                    int cx = bcx + (int)(FP_RngNext(&s->rng) % 7u) - 3;
                    int cy = bcy + (int)(FP_RngNext(&s->rng) % 7u) - 3;
                    if (FP_MapSolid(m, cx, cy)) continue;
                    fp_set_goal_path(s, b, FP_MapCellCenter(m, cx, cy));
                    break;
                }
                if (b->pathLen <= 0) {
                    b->state = FP_PATRULLA;
                    b->stateSec = 0.0f;
                }
            } else {
                b->state = FP_PATRULLA;
                b->stateSec = 0.0f;
            }
            break;
        }
        fp_bot_move_along_path(s, b, dt);
        break;

    case FP_COMBATE: {
        if (b->target < 0) {
            b->state = FP_BUSCAR;
            b->stateSec = 0.0f;
            break;
        }
        FP_Vec2 tpos = fp_target_pos(s, b->target);
        float dist = fp_dist(b->pos, tpos);
        bool los = FP_MapLos(&s->map, b->pos, tpos);

        /* mirar al objetivo (o a su última posición) */
        FP_Vec2 lookAt = los ? tpos : b->lastSeen;
        fp_turn_toward(b, atan2f(lookAt.y - b->pos.y, lookAt.x - b->pos.x), dt);

        if (los && b->reactLeft > 0.0f) b->reactLeft -= dt;

        if (!los && b->memLeft <= 0.0f) {
            fp_enter_buscar(s, b, b->lastSeen, true);
            break;
        }
        if (!los) {
            if (b->pathLen <= 0) fp_set_goal_path(s, b, b->lastSeen);
            fp_bot_move_along_path(s, b, dt);
        } else if (dist > b->cfg.idealRange * 1.3f) {
            FP_Vec2 dir = fp_norm((FP_Vec2){tpos.x - b->pos.x, tpos.y - b->pos.y});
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
            FP_Vec2 fwd = fp_norm((FP_Vec2){tpos.x - b->pos.x, tpos.y - b->pos.y});
            FP_Vec2 side = {-fwd.y, fwd.x};
            float vx = side.x * b->strafeDir + fwd.x * (dist > b->cfg.idealRange ? 0.4f : 0.0f);
            float vy = side.y * b->strafeDir + fwd.y * (dist > b->cfg.idealRange ? 0.4f : 0.0f);
            FP_Vec2 before = b->pos;
            fp_move(s, &b->pos, vx * b->cfg.maxSpeed * 0.6f * dt,
                    vy * b->cfg.maxSpeed * 0.6f * dt, 0.4f);
            if (fp_dist(before, b->pos) < b->cfg.maxSpeed * 0.6f * dt * 0.25f) {
                fp_set_goal_path(s, b, tpos);
                fp_bot_move_along_path(s, b, dt);
            }
        }

        /* disparo con reacción y error humano */
        if (los && b->reactLeft <= 0.0f) {
            b->fireLeft -= dt;
            if (b->fireLeft <= 0.0f) {
                b->fireLeft = s->mode == FP_MODE_ARMS
                    ? s->ladder[b->tier].fireSec : b->cfg.fireSec;
                b->shooting = true;
                b->protLeft = 0.0f; /* disparar cancela la protección */
                s->noiseTick = s->tick;
                s->noisePos = b->pos;
                s->noiseTeam = b->team;
                if (s->nPend < FP_BOTS_MAX) {
                    s->pendBot[s->nPend] = (int)(b - s->bots);
                    s->pendTgt[s->nPend] = b->target;
                    s->pendDist[s->nPend] = dist;
                    s->nPend++;
                }
            }
        }

        /* herido: buscar cover (una vez por episodio de daño) */
        if (b->hurtLeft > 1.0f && b->hp < 60 && b->stateSec > 1.0f) {
            FP_Vec2 cover;
            if (fp_find_cover(s, b, los ? tpos : b->lastSeen, &cover)) {
                b->state = FP_REPOS;
                b->stateSec = 0.0f;
                b->hurtLeft = 0.0f;
                fp_set_goal_path(s, b, cover);
                break;
            }
            b->hurtLeft = 0.0f;
        }

        /* reposicionarse tras un rato sin ver nada en combate */
        if (b->stateSec > 10.0f && !los) {
            FP_Vec2 cover;
            if (fp_find_cover(s, b, b->lastSeen, &cover)) {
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
    s->mode = FP_MODE_DM;
    s->playerHp = FP_PLAYER_HP;
    s->playerRadius = 0.4f;
    s->playerAlive = true;
    s->playerProt = FP_SPAWN_PROT;
    s->gun.dmg = 25.0f;
    s->gun.fireSec = 0.15f;
    s->gun.range = 40.0f;
    s->gun.hitAngleDeg = 4.0f;
    s->noiseTeam = -1;
    s->stepTick = 0;
    s->stepPos = (FP_Vec2){0.0f, 0.0f};
    s->stepTeam = -1;
    s->bombRadius = 6.0f;
    s->bombTimer = 20.0f;
    fp_collect_spawns(s);
}

/* mapas por código (regla del admin: geometría de mapa por código). */
void FP_SimMap(FP_Sim* s, int layout) {
    FP_MapBox(&s->map, 24, 24, 2.0f);
    if (layout == 1) {
        /* "dust": muro central con pasillo por mid, cajas en esquinas */
        FP_MapWallBox(&s->map, 11, 2, 12, 9);
        FP_MapWallBox(&s->map, 11, 14, 12, 21);
        FP_MapWallBox(&s->map, 5, 5, 6, 6);
        FP_MapWallBox(&s->map, 17, 5, 18, 6);
        FP_MapWallBox(&s->map, 5, 17, 6, 18);
        FP_MapWallBox(&s->map, 17, 17, 18, 18);
    } else if (layout == 2) {
        /* "oficina": dos salas con puerta y pasillo central */
        FP_MapWallBox(&s->map, 10, 2, 10, 5);
        FP_MapWallBox(&s->map, 10, 8, 10, 13);
        FP_MapWallBox(&s->map, 10, 15, 10, 21);
        FP_MapWallBox(&s->map, 13, 2, 13, 5);
        FP_MapWallBox(&s->map, 13, 8, 13, 13);
        FP_MapWallBox(&s->map, 13, 15, 13, 21);
        FP_MapWallBox(&s->map, 16, 4, 20, 5);
        FP_MapWallBox(&s->map, 16, 10, 20, 11);
        FP_MapWallBox(&s->map, 3, 18, 7, 19);
    } else if (layout == 3) {
        /* "cruce": muros en cruz con plaza central abierta y 4 corredores,
           cajas de cobertura en las esquinas */
        FP_MapWallBox(&s->map, 11, 6, 12, 9);
        FP_MapWallBox(&s->map, 11, 14, 12, 17);
        FP_MapWallBox(&s->map, 6, 11, 9, 12);
        FP_MapWallBox(&s->map, 14, 11, 17, 12);
        FP_MapWallBox(&s->map, 7, 7, 8, 8);
        FP_MapWallBox(&s->map, 15, 7, 16, 8);
        FP_MapWallBox(&s->map, 7, 15, 8, 16);
        FP_MapWallBox(&s->map, 15, 15, 16, 16);
    } else if (layout == 4) {
        /* "tuneles": 3 carriles horizontales unidos por 2 conectores
           verticales; combate de carriles con flanqueo por los lados */
        FP_MapWallBox(&s->map, 1, 8, 5, 10);
        FP_MapWallBox(&s->map, 1, 13, 5, 15);
        FP_MapWallBox(&s->map, 8, 8, 15, 10);
        FP_MapWallBox(&s->map, 8, 13, 15, 15);
        FP_MapWallBox(&s->map, 18, 8, 22, 10);
        FP_MapWallBox(&s->map, 18, 13, 22, 15);
    }
    FP_NavInit(&s->nav, &s->map);
    fp_collect_spawns(s);
}

void FP_SimSetup(FP_Sim* s, uint32_t seed, FP_Mode mode, int scoreLimit) {
    FP_SimInit(s, seed);
    s->mode = mode;
    s->scoreLimit = scoreLimit;
    if (mode == FP_MODE_ARMS) {
        /* escalera: rifle → smg → escopeta → ligera → cañón final */
        s->ladderN = 5;
        FP_Gun l[5] = {
            {25.0f, 0.15f, 40.0f, 4.0f},
            {18.0f, 0.10f, 34.0f, 5.0f},
            {60.0f, 0.90f, 22.0f, 9.0f},
            {34.0f, 0.30f, 50.0f, 3.5f},
            {90.0f, 1.20f, 60.0f, 3.0f},
        };
        memcpy(s->ladder, l, sizeof l);
        s->playerTier = 0;
    } else if (mode == FP_MODE_DEMO) {
        s->bombPos = FP_MapCellCenter(&s->map, s->map.w / 2, s->map.h / 2);
        s->bombRadius = 3.0f * s->map.cell;
    }
}

int FP_SimAddBot(FP_Sim* s, FP_Vec2 pos, const FP_BotCfg* cfg, int hp, int team) {
    if (s->nBots >= FP_BOTS_MAX) return -1;
    FP_Bot* b = &s->bots[s->nBots];
    memset(b, 0, sizeof *b);
    b->cfg = *cfg;
    b->pos = pos;
    b->hp = hp;
    b->team = team;
    b->alive = true;
    b->protLeft = FP_SPAWN_PROT;
    b->strafeDir = 1.0f;
    b->state = FP_PATRULLA;
    b->patrolCell = -1;
    b->target = -1;
    return s->nBots++;
}

/* arma vigente del jugador (ARMS usa la escalera) */
static const FP_Gun* fp_player_gun(const FP_Sim* s) {
    return s->mode == FP_MODE_ARMS ? &s->ladder[s->playerTier] : &s->gun;
}

/* disparo del jugador: hitscan con cono, al enemigo vivo más cercano. */
static void fp_player_shoot(FP_Sim* s) {
    const FP_Gun* g = fp_player_gun(s);
    int best = -1;
    float bestD = 1e30f;
    for (int i = 0; i < s->nBots; i++) {
        FP_Bot* b = &s->bots[i];
        if (!b->alive || b->protLeft > 0.0f
            || !fp_are_enemies(s, 0, b->team)) continue;
        float d = fp_dist(s->playerPos, b->pos);
        if (d > g->range || d >= bestD) continue;
        if (!FP_MapLos(&s->map, s->playerPos, b->pos)) continue;
        float ang = fabsf(fp_angle_diff(s->playerYaw,
            fp_norm((FP_Vec2){b->pos.x - s->playerPos.x, b->pos.y - s->playerPos.y})));
        if (ang > g->hitAngleDeg * (float)M_PI / 180.0f) continue;
        bestD = d;
        best = i;
    }
    if (best < 0) return;
    FP_Bot* b = &s->bots[best];
    b->hp -= (int)g->dmg;
    b->hurtLeft = 2.0f; /* recién herido: puede buscar cover */
    if (b->state == FP_PATRULLA || b->state == FP_REPOS) {
        /* traza del impacto: registra de dónde vino el daño */
        fp_enter_buscar(s, b, s->playerPos, false);
    }
    b->lastSeen = s->playerPos;
    if (b->hp <= 0) {
        b->alive = false;
        b->respawnLeft = 3.0f;
        fp_credit_kill(s, 0, best + 1);
    }
}

void FP_SimTick(FP_Sim* s, float dt, const FP_Input* in) {
    s->tick++;
    if (s->matchDone) return;

    /* jugador */
    if (s->playerAlive) {
        if (s->playerProt > 0.0f) s->playerProt -= dt;
        float spd = in->walk ? 2.5f : 6.0f;
        float fx = cosf(s->playerYaw), fy = sinf(s->playerYaw);
        float vx = fx * in->moveFwd - fy * in->moveSide;
        float vy = fy * in->moveFwd + fx * in->moveSide;
        float vlen = sqrtf(vx * vx + vy * vy);
        if (vlen > 1.0f) { vx /= vlen; vy /= vlen; }
        fp_move(s, &s->playerPos, vx * spd * dt, vy * spd * dt, s->playerRadius);
        if (vlen > 0.1f && !in->walk && s->tick % 30 == 0) {
            /* pasos: correr se oye a la mitad del radio de oído; caminar
               (walk) es silencioso */
            s->stepTick = s->tick;
            s->stepPos = s->playerPos;
            s->stepTeam = 0;
        }
        s->playerYaw += in->turn;
        s->playerGunCd -= dt;
        if (in->fire && s->playerGunCd <= 0.0f) {
            s->playerGunCd = fp_player_gun(s)->fireSec;
            s->playerProt = 0.0f; /* disparar cancela la protección */
            s->noiseTick = s->tick;
            s->noisePos = s->playerPos;
            s->noiseTeam = 0;
            fp_player_shoot(s);
        }
        s->playerHp = fp_clampf(s->playerHp, 0.0f, FP_PLAYER_HP);
    } else {
        s->playerRespawnLeft -= dt;
        if (s->playerRespawnLeft <= 0.0f) {
            s->playerPos = fp_pick_spawn(s, 0);
            s->playerHp = FP_PLAYER_HP;
            s->playerAlive = true;
            s->playerProt = FP_SPAWN_PROT;
        }
    }

    /* Demolición: bomba y rondas */
    fp_demo_tick(s, dt);
    if (s->roundEnd) {
        s->roundEndLeft -= dt;
        if (s->roundEndLeft <= 0.0f && !s->matchDone) fp_round_reset(s);
        s->tSec += dt;
        return;
    }

    /* bots: respawn y pensamiento (orden fijo por índice: determinista) */
    for (int i = 0; i < s->nBots; i++) {
        FP_Bot* b = &s->bots[i];
        if (!b->alive) {
            b->respawnLeft -= dt;
            if (b->respawnLeft <= 0.0f) {
                b->pos = fp_pick_spawn(s, b->team);
                b->hp = 100;
                b->alive = true;
                b->protLeft = FP_SPAWN_PROT;
                b->state = FP_PATRULLA;
                b->stateSec = 0.0f;
                b->pathLen = 0;
                b->target = -1;
                b->memLeft = 0.0f;
            }
            continue;
        }
        if (b->protLeft > 0.0f) b->protLeft -= dt;
        fp_bot_tick(s, b, dt);
    }

    /* intercambio simultáneo: aplicar todos los disparos del tick ahora */
    for (int k = 0; k < s->nPend; k++) {
        FP_Bot* b = &s->bots[s->pendBot[k]];
        if (!b->alive || b->target != s->pendTgt[k]) continue;
        if (fp_bot_shoot(s, b, s->pendTgt[k], s->pendDist[k])) {
            /* víctima: target 0 = jugador; 1..n = bot target-1,
               que en el registro se numera 1..n = índice+1 */
            fp_credit_kill(s, s->pendBot[k] + 1,
                           s->pendTgt[k] == 0 ? 0 : s->pendTgt[k]);
        }
    }
    s->nPend = 0;

    if (s->matchDone && !s->matchEndLogged) {
        s->matchEndLogged = true;
        fp_event(s, FP_EV_MATCH_END, s->winner, -1);
    }

    s->tSec += dt;
}

int FP_SimEvents(const FP_Sim* s, FP_Event* out, int max) {
    int n = s->nEvents < max ? s->nEvents : max;
    for (int i = 0; i < n; i++) out[i] = s->events[i];
    return n;
}

void FP_SimDeathCam(const FP_Sim* s, FP_Vec2* pos, float* yaw, int* killer) {
    if (s->deathTick == 0) {
        pos->x = -1.0f;
        pos->y = -1.0f;
        *yaw = 0.0f;
        *killer = 0;
        return;
    }
    *pos = s->deathPos;
    *yaw = s->deathYaw;
    *killer = s->deathKiller;
}

void FP_SimSummaryGet(const FP_Sim* s, FP_Summary* out) {
    memset(out, 0, sizeof *out);
    out->mode = s->mode;
    out->done = s->matchDone;
    out->winner = s->winner;
    out->playerScore = s->playerScore;
    out->playerDeaths = s->playerDeaths;
    out->teamScore[0] = s->teamScore[0];
    out->teamScore[1] = s->teamScore[1];
    for (int i = 0; i < s->nBots; i++) {
        out->botScore[i] = s->bots[i].score;
        out->botAlive[i] = s->bots[i].alive ? 1 : 0;
    }
    out->tEnd = s->tSec;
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
    float pv[6] = {s->playerPos.x, s->playerPos.y, s->playerYaw, s->playerHp,
                   (float)s->playerScore, (float)s->playerDeaths};
    for (i = 0; i < 6; i++) {
        memcpy(&tbits, &pv[i], sizeof tbits);
        acc = (acc ^ tbits) * 16777619u;
    }
    for (int b = 0; b < s->nBots; b++) {
        const FP_Bot* bot = &s->bots[b];
        float vals[10] = {bot->pos.x, bot->pos.y, bot->yaw, (float)bot->state,
                          bot->lastSeen.x, bot->lastSeen.y, bot->memLeft,
                          (float)bot->shooting, (float)bot->hp,
                          (float)bot->score};
        for (i = 0; i < 10; i++) {
            memcpy(&tbits, &vals[i], sizeof tbits);
            acc = (acc ^ tbits) * 16777619u;
        }
    }
    return acc;
}
