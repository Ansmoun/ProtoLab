/*
 * fps_bots.c — IA de bots con navegación por rejilla y cerebro evolutivo.
 *
 * Ronda 5 (feedback admin: "la IA es extremadamente básica, los bots se
 * quedan pegados a las paredes"): cada bot navega por una rejilla de
 * celdas caminables derivada del mapa (BFS determinista) y FLANQUEA los
 * muros en vez de chocar contra ellos. La línea de vista mantiene el
 * combate directo (persecución + strafe); sin vista pero alertado, el
 * bot traza camino POR ALREDEDOR hasta la última celda conocida.
 *
 * El carácter de cada bot sale de un GENOMA horneado (FpsBotGen) que
 * tools/evoluciona_bots.c afina por evolución — misma mecánica que la
 * antena ST5 del pong (evoluciona_ia): hill-climbing determinista sobre
 * escenarios headless. Los bots viven como FpsTarget en el rango
 * (targets[n_estaticos..count)): hitscan, kills y daño de granada gratis.
 */
#include "fps_bots_stub.h"
#include "fps_collide3d_stub.h"
#include <math.h>
#include <string.h>

/* ref: Q3 ai_dmq3.c BotFindEnemy — radio de vista por alerta
 * (900 + alertness*4000 unidades ≈ 27-148 m). Aqui: 30 m en calma y
 * 80 m (todo el mapa) cuando esta alertado o el jugador esta en combate;
 * el corte duro de 22 m hacia a los bots ciegos a media arena */
#define FPS_BOT_VISTA_BASE  30.0f
#define FPS_BOT_VISTA_ALTA  80.0f
#define FPS_BOT_DANO        10.0f

/* ---- genoma horneado (evoluciona_bots.c lo recalcula) ---------------- */
/* Fitness 3 escenarios: flanqueo de muro, duelo con strafe, presion.
 * Resultado de la evolucion (fitness 168 -> 294, balance_ok = SI):
 * punteria +3x, cadencia x2, velocidad al tope — mismo dano por segundo
 * maximo que la base por la restriccion dura de balance. */
const FpsBotGen FPS_BOT_GEN_BASE = {
    .reaccion   = 0.30f,   /* s al primer avistamiento          */
    .spread     = 0.019f,  /* jitter de punteria a 10 m          */
    .cadencia   = 0.54f,   /* s entre rafagas                    */
    .rafaga     = 1.0f,    /* balas por rafaga                   */
    .agresion   = 0.55f,   /* 0 torpe .. 1 feroz (dist parada)   */
    .strafe_amp = 0.60f,   /* amplitud del strafe en duelo       */
    .velocidad  = 1.60f    /* multiplicador de velocidad         */
};

/* inicial con los mismos valores que la base (evoluciona_bots los afina) */
static FpsBotGen g_gen = {
    0.30f, 0.019f, 0.54f, 1.0f, 0.55f, 0.60f, 1.60f
};
static float g_vel_patrol(void) { return 2.2f * g_gen.velocidad; }
static float g_vel_chase(void)  { return 3.4f * g_gen.velocidad; }
static float g_dist_parada(void) { return 7.0f - 4.0f * g_gen.agresion; }

void fps_bots_genoma(const FpsBotGen *g) {
    if (!g) { g_gen = FPS_BOT_GEN_BASE; return; }
    g_gen = *g;
    if (g_gen.reaccion < 0.05f) g_gen.reaccion = 0.05f;
    if (g_gen.reaccion > 1.0f) g_gen.reaccion = 1.0f;
    if (g_gen.spread < 0.005f) g_gen.spread = 0.005f;
    if (g_gen.spread > 0.30f) g_gen.spread = 0.30f;
    if (g_gen.cadencia < 0.25f) g_gen.cadencia = 0.25f;
    if (g_gen.cadencia > 3.0f) g_gen.cadencia = 3.0f;
    if (g_gen.rafaga < 1.0f) g_gen.rafaga = 1.0f;
    if (g_gen.rafaga > 6.0f) g_gen.rafaga = 6.0f;
    if (g_gen.agresion < 0.0f) g_gen.agresion = 0.0f;
    if (g_gen.agresion > 1.0f) g_gen.agresion = 1.0f;
    if (g_gen.strafe_amp < 0.0f) g_gen.strafe_amp = 0.0f;
    if (g_gen.strafe_amp > 1.5f) g_gen.strafe_amp = 1.5f;
    if (g_gen.velocidad < 0.5f) g_gen.velocidad = 0.5f;
    if (g_gen.velocidad > 1.6f) g_gen.velocidad = 1.6f;
}

const FpsBotGen *fps_bots_genoma_ver(void) { return &g_gen; }

/* ---- navegación: rejilla caminable + BFS ----------------------------- */
#define NAV_CELDA 1.25f
#define NAV_N     32                     /* 32 * 1.25 = 40 m de mapa */
#define NAV_CELDAS (NAV_N * NAV_N)

static bool g_nav[NAV_CELDAS];
static bool g_nav_listo = false;
static int  g_nav_fp_count = -1;
static float g_nav_fp_a = 0.0f, g_nav_fp_b = 0.0f;

/* ronda 6: esquinas DENTRO de la plaza plana (r<12); antes patrolaban
 * la falda de las colinas y parecian estar fuera del mapa */
static const float k_waypoints[4][2] = {
    { -10.0f, -10.0f }, { 10.0f, -10.0f }, { 10.0f, 10.0f }, { -10.0f, 10.0f }
};

static uint32_t rng_next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}
static float rng_uniform(uint32_t *s) {
    return (float)(rng_next(s) >> 8) * (1.0f / 16777216.0f);
}

static bool celda_libre_xy(const FpsMap *map, float x, float z) {
    for (int i = 0; i < map->count; i++) {
        const FpsBox *b = &map->boxes[i];
        if (b->hy < 0.2f) continue;                    /* el suelo no estorba */
        if (fabsf(x - b->x) < b->hx + 0.35f &&
            b->y + b->hy > 0.2f && b->y - b->hy < 1.8f &&
            fabsf(z - b->z) < b->hz + 0.35f)
            return false;
    }
    return true;
}

void fps_bots_navegar(const FpsMap *map) {
    if (!map || map->count <= 0) { g_nav_listo = false; return; }
    g_nav_fp_count = map->count;
    g_nav_fp_a = map->boxes[0].x;
    g_nav_fp_b = map->boxes[map->count - 1].x;
    for (int j = 0; j < NAV_N; j++) {
        for (int i = 0; i < NAV_N; i++) {
            float x = -20.0f + ((float)i + 0.5f) * NAV_CELDA;
            float z = -20.0f + ((float)j + 0.5f) * NAV_CELDA;
            g_nav[j * NAV_N + i] = celda_libre_xy(map, x, z);
        }
    }
    g_nav_listo = true;
}

static void nav_asegurar(const FpsMap *map) {
    if (!map || map->count <= 0) return;
    if (g_nav_listo && g_nav_fp_count == map->count &&
        g_nav_fp_a == map->boxes[0].x &&
        g_nav_fp_b == map->boxes[map->count - 1].x) return;
    fps_bots_navegar(map);
}

static int nav_celda_de(float x, float z, bool *ok) {
    int i = (int)((x + 20.0f) / NAV_CELDA);
    int j = (int)((z + 20.0f) / NAV_CELDA);
    if (i < 0) i = 0;
    if (i >= NAV_N) i = NAV_N - 1;
    if (j < 0) j = 0;
    if (j >= NAV_N) j = NAV_N - 1;
    *ok = true;
    return j * NAV_N + i;
}

static void nav_centro_de(int celda, float *x, float *z) {
    int i = celda % NAV_N, j = celda / NAV_N;
    *x = -20.0f + ((float)i + 0.5f) * NAV_CELDA;
    *z = -20.0f + ((float)j + 0.5f) * NAV_CELDA;
}

/* BFS 4-dir determinista; devuelve largo del camino (0 si no hay) */
static int nav_bfs(int from, int to, int *camino, int max) {
    if (from == to) return 0;
    if (!g_nav[from] || !g_nav[to]) {
        /* destino bloqueado: celda caminable mas cercana al destino */
        if (!g_nav[to]) {
            int bi = -1, bd = 1 << 30;
            int ti = to % NAV_N, tj = to / NAV_N;
            for (int c = 0; c < NAV_CELDAS; c++) {
                if (!g_nav[c]) continue;
                int ci = c % NAV_N, cj = c / NAV_N;
                int d = (ci - ti) * (ci - ti) + (cj - tj) * (cj - tj);
                if (d < bd) { bd = d; bi = c; }
            }
            if (bi < 0) return 0;
            to = bi;
            if (from == to) return 0;
        }
        if (!g_nav[from]) return 0;
    }
    static int prev[NAV_CELDAS];
    static int cola[NAV_CELDAS];
    for (int i = 0; i < NAV_CELDAS; i++) prev[i] = -1;
    int head = 0, tail = 0;
    cola[tail++] = from;
    prev[from] = from;
    while (head < tail && prev[to] < 0) {
        int c = cola[head++];
        int ci = c % NAV_N, cj = c / NAV_N;
        static const int di[4] = { 0, 1, 0, -1 };
        static const int dj[4] = { 1, 0, -1, 0 };
        for (int k = 0; k < 4; k++) {
            int ni = ci + di[k], nj = cj + dj[k];
            if (ni < 0 || ni >= NAV_N || nj < 0 || nj >= NAV_N) continue;
            int n = nj * NAV_N + ni;
            if (!g_nav[n] || prev[n] >= 0) continue;
            prev[n] = c;
            cola[tail++] = n;
            if (n == to) break;
        }
    }
    if (prev[to] < 0) return 0;
    int largo = 0;
    for (int c = to; c != from; c = prev[c]) largo++;
    if (largo > max) return 0;
    int idx = largo;
    for (int c = to; c != from; c = prev[c]) camino[--idx] = c;
    return largo;
}

/* línea libre para bots (solo XY, contra cajas altas) */
static bool ruta_libre(const FpsMap *map, float ax, float az,
                       float bx, float bz) {
    float dx = bx - ax, dz = bz - az;
    float dist = sqrtf(dx * dx + dz * dz);
    int pasos = (int)(dist / 0.6f) + 1;
    for (int k = 1; k < pasos; k++) {
        float t = (float)k / (float)pasos;
        if (!celda_libre_xy(map, ax + dx * t, az + dz * t)) return false;
    }
    return true;
}

int fps_bots_nav_celda(float x, float z, bool *ok) {
    return nav_celda_de(x, z, ok);
}

int fps_bots_nav_camino(int desde, int hasta, int *camino, int max) {
    if (!g_nav_listo) return 0;
    return nav_bfs(desde, hasta, camino, max);
}

/* ---- estado por bot --------------------------------------------------- */
typedef struct BotAI {
    float cooldown;
    int   wp;              /* waypoint actual de patrulla */
    float alerta;          /* persigue sin LOS durante N s tras un dano */
    bool  veia;            /* reaccion al PRIMER avistamiento */
    float reacc_t;         /* tiempo de reaccion pendiente */
    float strafe_t;        /* fase del strafe en combate */
    int   camino[NAV_CELDAS];
    int   camino_n;
    int   camino_i;
    float repato_t;        /* proximo recalculo de camino */
    int   rafaga_pend;     /* balas restantes de la rafaga */
    float rafaga_t;        /* y su cadencia interna */
    int   destino;         /* celda destino del camino vigente */
    /* ronda 6 (feedback admin): SIN wallhack. El bot caza la ULTIMA
     * posicion conocida del jugador (vista o ruido), nunca su celda viva */
    float last_x, last_z;  /* ultima posicion conocida del jugador */
    bool  tiene_last;      /* hay last-known vigente */
} BotAI;

static BotAI g_ai[FPS_MAX_BOTS];
static int   g_n_bots = 0;
static int   g_ultimo_disparo = -1;   /* B-F27 */
static float g_mult = 1.0f;           /* dificultad por ronda */
static float g_reloj = 0.0f;          /* strafe determinista */

/* ronda 6: nacimiento de UN bot en (sx,sz), ajustado a celda caminable */
static void bot_nacer_en(FpsRango *r, float sx, float sz) {
    FpsTarget *t = &r->targets[r->count];
    if (g_nav_listo) {
        bool ok = false;
        int c0 = nav_celda_de(sx, sz, &ok);
        (void)ok;
        if (!g_nav[c0]) {
            int ci = c0 % NAV_N, cj = c0 / NAV_N, mejor = -1, bd = 1 << 30;
            for (int c = 0; c < NAV_CELDAS; c++) {
                if (!g_nav[c]) continue;
                int d = (c % NAV_N - ci) * (c % NAV_N - ci)
                      + (c / NAV_N - cj) * (c / NAV_N - cj);
                if (d < bd) { bd = d; mejor = c; }
            }
            if (mejor >= 0) nav_centro_de(mejor, &sx, &sz);
        } else {
            nav_centro_de(c0, &sx, &sz);
        }
    }
    *t = (FpsTarget){ sx, 0.9f, sz, 0.35f, 0.9f, 0.35f, 60, true };
    memset(&g_ai[g_n_bots], 0, sizeof g_ai[g_n_bots]);
    /* ronda 5: patrullar empezando por la esquina más cercana */
    {
        int mejor = 0;
        float bd = 1e9f;
        for (int k = 0; k < 4; k++) {
            float ddx = sx - k_waypoints[k][0];
            float ddz = sz - k_waypoints[k][1];
            float dd = ddx * ddx + ddz * ddz;
            if (dd < bd) { bd = dd; mejor = k; }
        }
        g_ai[g_n_bots].wp = mejor;
    }
    g_ai[g_n_bots].cooldown = 0.35f + 0.15f * (float)g_n_bots;
    r->count++;
    g_n_bots++;
}

int fps_bots_spawn(FpsRango *r, int n) {
    for (int i = 0; i < n && r->count < FPS_MAX_TARGETS && g_n_bots < FPS_MAX_BOTS; i++) {
        float *wp = (float *)k_waypoints[(g_n_bots * 2 + 1) % 4];
        bot_nacer_en(r, wp[0], wp[1]);
    }
    return g_n_bots;
}

/* ronda 6 (feedback admin): spawn lejos del jugador. Elige las esquinas
 * ordenadas por distancia a (px,pz), la mas LEJANA primero, para que el
 * bot no nazca encima (ni a la vista) del jugador que acaba de aparecer */
int fps_bots_spawn_en(FpsRango *r, int n, float px, float pz) {
    int orden[4] = { 0, 1, 2, 3 };
    for (int a = 0; a < 4; a++) {
        for (int b = a + 1; b < 4; b++) {
            float dax = k_waypoints[orden[a]][0] - px;
            float daz = k_waypoints[orden[a]][1] - pz;
            float dbx = k_waypoints[orden[b]][0] - px;
            float dbz = k_waypoints[orden[b]][1] - pz;
            if (dbx * dbx + dbz * dbz > dax * dax + daz * daz) {
                int tmp = orden[a];
                orden[a] = orden[b];
                orden[b] = tmp;
            }
        }
    }
    for (int i = 0; i < n && r->count < FPS_MAX_TARGETS && g_n_bots < FPS_MAX_BOTS; i++) {
        bot_nacer_en(r, k_waypoints[orden[i % 4]][0], k_waypoints[orden[i % 4]][1]);
        /* arraque tranquilo: mas tiempo antes del primer disparo */
        g_ai[g_n_bots - 1].cooldown = 1.2f + 0.3f * (float)i;
    }
    return g_n_bots;
}

int fps_bots_count(void) { return g_n_bots; }

void fps_bots_alerta(const FpsRango *r, int blanco_id) {
    if (blanco_id < r->n_estaticos || blanco_id >= r->count) return;
    int b = blanco_id - r->n_estaticos;
    if (b < 0 || b >= g_n_bots) return;
    if (r->targets[blanco_id].vivo) g_ai[b].alerta = 5.0f;
}

int fps_bots_ultimo_disparo(void) {
    int id = g_ultimo_disparo;
    g_ultimo_disparo = -1;
    return id;
}

bool fps_bots_alertado(const FpsRango *r, int blanco_id) {
    if (blanco_id < r->n_estaticos || blanco_id >= r->count) return false;
    int b = blanco_id - r->n_estaticos;
    if (b < 0 || b >= g_n_bots) return false;
    return g_ai[b].alerta > 0.0f;
}

void fps_bots_reset(void) { g_n_bots = 0; g_ultimo_disparo = -1; }

void fps_bots_dificultad(float mult) {
    if (mult < 0.5f) mult = 0.5f;
    if (mult > 1.6f) mult = 1.6f;
    g_mult = mult;
}

void fps_bots_ruido(const FpsRango *r, float x, float z, float radio) {
    for (int i = 0; i < g_n_bots; i++) {
        const FpsTarget *t = &r->targets[r->n_estaticos + i];
        if (!t->vivo) continue;
        float dx = t->x - x, dz = t->z - z;
        if (dx * dx + dz * dz <= radio * radio) {
            g_ai[i].alerta = 4.0f;
            /* ronda 6: el ruido DEJA POSICION (no solo alarma) */
            g_ai[i].last_x = x;
            g_ai[i].last_z = z;
            g_ai[i].tiene_last = true;
        }
    }
}

void fps_bots_rearmar(const FpsRango *r) {
    (void)r;
    for (int i = 0; i < g_n_bots; i++) {
        g_ai[i].cooldown = 0.35f + 0.15f * (float)i;
        g_ai[i].alerta = 0.0f;
        g_ai[i].veia = false;
        g_ai[i].reacc_t = 0.0f;
        g_ai[i].strafe_t = 0.0f;
        g_ai[i].camino_n = 0;
        g_ai[i].rafaga_pend = 0;
        g_ai[i].tiene_last = false;
    }
}

static bool linea_vista(const FpsMap *map, const float a[3], const float b[3]) {
    float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
    float dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (dist < 1e-4f) return true;
    d[0] /= dist; d[1] /= dist; d[2] /= dist;
    FpsRayHit rh = fps_stub_raycast(map, a, d, dist);
    return !rh.golpe;
}

/* un disparo del bot: jitter determinista + slab test contra el jugador */
static float bot_dispara(FpsRango *r, const FpsMap *map, const FpsPlayer *p,
                         FpsStats *st, const FpsTarget *t, int idx) {
    float ojo_b[3] = { t->x, t->y + 0.7f, t->z };
    float ojo_j[3] = { p->x, p->y + p->eye, p->z };
    float dist = sqrtf((p->x - t->x) * (p->x - t->x)
                     + (p->z - t->z) * (p->z - t->z));
    float jx = (rng_uniform(&r->rng_bots) - 0.5f) * 2.0f * g_gen.spread * dist;
    float jz = (rng_uniform(&r->rng_bots) - 0.5f) * 2.0f * g_gen.spread * dist;
    float dir[3] = {
        ojo_j[0] + jx - ojo_b[0],
        ojo_j[1] - ojo_b[1],
        ojo_j[2] + jz - ojo_b[2]
    };
    float dl = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (dl < 1e-4f) return 0.0f;
    dir[0] /= dl; dir[1] /= dl; dir[2] /= dl;
    FpsBox pj = { p->x, p->y + p->height * 0.5f, p->z,
                  0.35f, p->height * 0.5f, 0.35f };
    float th, tn[3];
    bool pega = fps_stub_ray_aabb(ojo_b, dir, &pj, dist + 1.0f, &th, tn);
    FpsRayHit pared = fps_stub_raycast(map, ojo_b, dir, dist + 1.0f);
    if (!pega || (pared.golpe && th >= pared.t)) return 0.0f;
    /* ronda 6: proteccion de spawn del jugador */
    if (st->invuln_t > 0.0f) {
        g_ultimo_disparo = idx;
        return 0.0f;
    }
    int absorbe = (int)(FPS_BOT_DANO * 0.5f);
    if (absorbe > st->armadura) absorbe = st->armadura;
    st->armadura -= absorbe;
    float aplicado = FPS_BOT_DANO - (float)absorbe;
    st->vida -= (int)aplicado;
    if (st->vida <= 0) { st->vida = 0; st->viva = false; }
    g_ultimo_disparo = idx;
    return aplicado;
}

/* sigue el camino del bot; devuelve mvx/mvz y avanza nodos (con atajo
 * directo cuando la ruta entre celdas esta libre) */
static void bot_seguir_camino(BotAI *ai, const FpsMap *map, FpsTarget *t,
                              float vel, float dt,
                              float *mvx, float *mvz) {
    if (ai->camino_n <= 0 || ai->camino_i >= ai->camino_n) return;
    /* atajo: mientras la ruta directa al siguiente nodo este libre,
     * saltamos nodos (evita el zigzag de la rejilla) */
    while (ai->camino_i + 1 < ai->camino_n) {
        float nx, nz;
        nav_centro_de(ai->camino[ai->camino_i + 1], &nx, &nz);
        if (ruta_libre(map, t->x, t->z, nx, nz)) ai->camino_i++;
        else break;
    }
    float tx, tz;
    nav_centro_de(ai->camino[ai->camino_i], &tx, &tz);
    float dx = tx - t->x, dz = tz - t->z;
    float d = sqrtf(dx * dx + dz * dz);
    if (d < 0.9f) {
        ai->camino_i++;
        return;
    }
    *mvx = dx / d * vel * dt;
    *mvz = dz / d * vel * dt;
}

float fps_bots_update(FpsRango *r, const FpsMap *map, const FpsPlayer *p,
                      FpsStats *st, float dt) {
    float dano_total = 0.0f;
    float ojo_j[3] = { p->x, p->y + p->eye, p->z };
    g_reloj += dt;
    nav_asegurar(map);

    for (int i = 0; i < g_n_bots; i++) {
        FpsTarget *t = &r->targets[r->n_estaticos + i];
        BotAI *ai = &g_ai[i];
        if (!t->vivo) continue;

        float ojo_b[3] = { t->x, t->y + 0.7f, t->z };
        float dx = p->x - t->x, dz = p->z - t->z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (ai->alerta > 0.0f) ai->alerta -= dt;
        /* ref Q3: la vista se ABRE con la alerta (daño oido/disparos) */
        float vista = (ai->alerta > 0.0f) ? FPS_BOT_VISTA_ALTA
                                          : FPS_BOT_VISTA_BASE;
        bool los = dist < vista && linea_vista(map, ojo_b, ojo_j);
        bool alertado = ai->alerta > 0.0f;

        /* reaccion humana al PRIMER avistamiento */
        if (los && !ai->veia) {
            ai->veia = true;
            ai->reacc_t = g_gen.reaccion;
            if (ai->cooldown < g_gen.reaccion) ai->cooldown = g_gen.reaccion;
        }
        if (!los && ai->alerta <= 0.0f) ai->veia = false;

        float mvx = 0.0f, mvz = 0.0f;
        if (los) {
            /* ronda 6: mientras me ve, esa ES mi ultima posicion conocida */
            ai->last_x = p->x;
            ai->last_z = p->z;
            ai->tiene_last = true;
            /* combate directo: persecucion o strafe en el rango ideal */
            ai->camino_n = 0;
            float parada = g_dist_parada();
            if (dist > parada) {
                mvx = dx / dist * g_vel_chase() * g_mult * dt;
                mvz = dz / dist * g_vel_chase() * g_mult * dt;
            } else {
                float inv = dist > 0.1f ? 1.0f / dist : 0.0f;
                float perpx = -dz * inv, perpz = dx * inv;
                float s = (i % 2 == 0 ? 1.0f : -1.0f)
                          * sinf(g_reloj * 2.2f + 1.7f * (float)i);
                mvx = perpx * s * g_vel_chase() * g_gen.strafe_amp * g_mult * dt;
                mvz = perpz * s * g_vel_chase() * g_gen.strafe_amp * g_mult * dt;
            }
            if (ai->reacc_t > 0.0f) ai->reacc_t -= dt;
            ai->cooldown -= dt;
            /* rafagas: N balas seguidas, luego silencio de cadencia */
            if (ai->rafaga_pend > 0) {
                ai->rafaga_t -= dt;
                if (ai->rafaga_t <= 0.0f) {
                    ai->rafaga_t = 0.13f;
                    ai->rafaga_pend--;
                    dano_total += bot_dispara(r, map, p, st, t,
                                              i + r->n_estaticos);
                }
            } else if (ai->cooldown <= 0.0f && ai->reacc_t <= 0.0f) {
                ai->cooldown = g_gen.cadencia / g_mult;
                ai->rafaga_pend = (int)g_gen.rafaga;
                ai->rafaga_t = 0.0f;
            }
        } else if (alertado) {
            /* ronda 6 (feedback admin): caza SIN wallhack. Corre a la
             * ULTIMA posicion conocida (vista propia o ruido oido); al
             * llegar y no ver nada, la alerta caduca y vuelve a patrullar */
            float vel_caza = g_vel_chase() * 1.35f * g_mult;
            if (ai->camino_n > 0 && ai->camino_i < ai->camino_n
                && ai->alerta < 1.0f) ai->alerta = 1.0f;
            ai->reacc_t = 0.0f;
            ai->repato_t -= dt;
            bool ok = false;
            float lx = ai->tiene_last ? ai->last_x : p->x;
            float lz = ai->tiene_last ? ai->last_z : p->z;
            int destino = nav_celda_de(lx, lz, &ok);
            if (ai->camino_n > 0 && ai->destino == destino
                && ai->camino_i < ai->camino_n) {
                /* camino vigente hacia el last-known */
            } else if (ai->repato_t <= 0.0f && g_nav_listo) {
                int origen = nav_celda_de(t->x, t->z, &ok);
                ai->camino_n = nav_bfs(origen, destino, ai->camino, NAV_CELDAS);
                ai->camino_i = 0;
                ai->destino = destino;
                ai->repato_t = 0.5f;
            }
            bot_seguir_camino(ai, map, t, vel_caza, dt,
                              &mvx, &mvz);
            /* llego al last-known y no hay vista: punto limpio, caduca */
            float ddx = t->x - lx, ddz = t->z - lz;
            if (!los && ddx * ddx + ddz * ddz < 1.0f) {
                ai->alerta = 0.0f;
                ai->tiene_last = false;
                ai->camino_n = 0;
            }
        } else {
            /* patrulla: waypoints por camino (ya no se cuelan en muros) */
            bool ok = false;
            float wx = k_waypoints[ai->wp][0], wz = k_waypoints[ai->wp][1];
            float dwx = wx - t->x, dwz = wz - t->z;
            float dw = sqrtf(dwx * dwx + dwz * dwz);
            if (dw < 1.5f) {
                ai->wp = (ai->wp + 1) % 4;
                ai->camino_n = 0;
            } else if (g_nav_listo) {
                ai->repato_t -= dt;
                int destino = nav_celda_de(wx, wz, &ok);
                if (ai->camino_n > 0 && ai->destino == destino
                    && ai->camino_i < ai->camino_n) {
                    /* vigente */
                } else if (ai->repato_t <= 0.0f) {
                    int origen = nav_celda_de(t->x, t->z, &ok);
                    ai->camino_n = nav_bfs(origen, destino, ai->camino,
                                           NAV_CELDAS);
                    ai->camino_i = 0;
                    ai->destino = destino;
                    ai->repato_t = 0.5f;
                }
                bot_seguir_camino(ai, map, t, g_vel_patrol(), dt,
                                  &mvx, &mvz);
            } else {
                /* sin nav (tests con mapas ad hoc): recto como antes */
                mvx = dwx / dw * g_vel_patrol() * dt;
                mvz = dwz / dw * g_vel_patrol() * dt;
            }
        }

        /* mover con colision eje por eje (revertir si el AABB choca) */
        if (mvx != 0.0f && celda_libre_xy(map, t->x + mvx, t->z)) t->x += mvx;
        if (mvz != 0.0f && celda_libre_xy(map, t->x, t->z + mvz)) t->z += mvz;
        /* ronda 5: los bots JAMAS salen de la arena */
        if (t->x < -19.6f) t->x = -19.6f;
        if (t->x >  19.6f) t->x =  19.6f;
        if (t->z < -19.6f) t->z = -19.6f;
        if (t->z >  19.6f) t->z =  19.6f;
    }
    return dano_total;
}
