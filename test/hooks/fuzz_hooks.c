/* fuzz_ganchos.c — fuzz determinista (gtest) de ganchos: 50k operaciones
 * LCG sobre un mundo real (hospedadores, anclas en árbol, acoplamientos
 * RIGID/SMOOTH, attach/detach) con las invariantes del diseño
 * (docs/DISENO.md) verificadas en cada iteración + golden byte a byte
 * del estado final + presupuesto de Resolve con límite duro.
 * Sale 0 solo si TODO pasó. */
#include "../../modules/ganchos/src/ganchos.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define N_RAICES 4
#define N_HIJAS 28
#define N_ANCLAS (N_RAICES + N_HIJAS)
#define MAX_ATTACH 64

typedef struct {
    int id;
    int anchor;
    GATransform local;
    GASmooth smooth;
    float rate;
    GAScale mode;
    bool activo;
    bool resuelto;    /* ya pasó al menos una Resolve (hasWorld del core) */
    GATransform prev; /* mundiale tras la última Resolve (para congelado) */
    char nombre[GA_MAX_NAME + 1];
} Rec;

typedef struct {
    int ancla[N_ANCLAS];
    int raiz[N_RAICES];
    Rec rec[MAX_ATTACH];
    int n_rec;
    uint32_t nombre_seq;
    uint64_t resolves_prev;
} Ctx;

/* dt BINARIOS (regla de la casa: sin deriva FP en goldens) */
static const float DTS[2] = { 1.0f / 64.0f, 1.0f / 128.0f };

/* componentes binarias: sin deriva FP */
static const float POSV[6] = { -2.0f, -0.5f, 0.0f, 0.5f, 1.0f, 2.0f };
static const float ANGV[4] = { -1.0f, -0.25f, 0.25f, 1.0f };
static const float SCV[3] = { 0.5f, 1.0f, 2.0f };
static const float RATEV[4] = { 4.0f, 8.0f, 12.0f, 24.0f };

static GAVec3 f_vec3(uint32_t bits, const float* vals, int n)
{
    GAVec3 v;
    v.x = vals[bits % (uint32_t)n];
    v.y = vals[(bits >> 4) % (uint32_t)n];
    v.z = vals[(bits >> 8) % (uint32_t)n];
    return v;
}

static GAVec3 v3_mul(GAVec3 a, GAVec3 b)
{
    GAVec3 r = { a.x * b.x, a.y * b.y, a.z * b.z };
    return r;
}

static GAVec3 v3_add(GAVec3 a, GAVec3 b)
{
    GAVec3 r = { a.x + b.x, a.y + b.y, a.z + b.z };
    return r;
}

/* réplica EXACTA del compose del núcleo (mismas ops, mismo orden):
 * la invariante de composición se verifica bit a bit */
static void f_compose(const GATransform* parent, const GATransform* local,
                      GAScale mode, GATransform* out)
{
    GAVec3 posEscalar = v3_mul(local->pos, parent->scale);
    out->pos = v3_add(parent->pos, GA_QuatRotate(parent->rot, posEscalar));
    out->rot = GA_QuatMul(parent->rot, local->rot);
    out->scale = (mode == GA_SCALE_COMPENSATE)
                     ? local->scale
                     : v3_mul(parent->scale, local->scale);
}

static bool quat_unit(const GAQuat* q)
{
    float n = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;
    return n > 1.0f - 1e-5f && n < 1.0f + 1e-5f;
}

static bool t_finite(const GATransform* t)
{
    return isfinite(t->pos.x) && isfinite(t->pos.y) && isfinite(t->pos.z) &&
           isfinite(t->rot.x) && isfinite(t->rot.y) && isfinite(t->rot.z) &&
           isfinite(t->rot.w) && isfinite(t->scale.x) && isfinite(t->scale.y) &&
           isfinite(t->scale.z);
}

static bool t_eq(const GATransform* a, const GATransform* b)
{
    return memcmp(a, b, sizeof(GATransform)) == 0;
}

/* invariantes globales tras cada Resolve: composición de anclas hijas
 * (bit a bit), attach rígido exacto, unit quats, monotonía de resolves */
static int invariante_resolves(Ctx* c)
{
    /* anclas hijas: world == compose(world(padre), local, INHERIT) */
    for (int i = N_RAICES; i < N_ANCLAS; i++) {
        int id = c->ancla[i];
        const GATransform* w = GA_GetWorld(id);
        const GATransform* pw = GA_GetWorld(GA_Parent(id));
        GATransform want;
        f_compose(pw, GA_GetLocal(id), GA_SCALE_INHERIT, &want);
        if (!t_eq(w, &want)) return 30;
    }
    /* acoplamientos */
    for (int i = 0; i < c->n_rec; i++) {
        Rec* r = &c->rec[i];
        if (!r->activo) continue;
        const GATransform* w = GA_GetAttachWorld(r->id);
        if (!w || !t_finite(w) || !quat_unit(&w->rot)) return 31;
        if (r->smooth == GA_RIGID) {
            GATransform want;
            f_compose(GA_GetWorld(r->anchor), &r->local, r->mode, &want);
            if (!t_eq(w, &want)) return 32;
        } else if (r->resuelto && !t_finite(&r->prev)) {
            return 33;
        }
    }
    /* todas las anclas: finito + quat unitario */
    for (int i = 0; i < N_ANCLAS; i++) {
        const GATransform* w = GA_GetWorld(c->ancla[i]);
        if (!w || !t_finite(w) || !quat_unit(&w->rot)) return 34;
    }
    return 0;
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso; /* reservado para futuras familias de ops */
    Ctx* c = (Ctx*)ud;
    uint32_t op = a % 8;
    int ai = (int)((b >> 3) % N_ANCLAS);

    switch (op) {
    case 0: { /* alimentar hospedador (raíz) con transformada binaria */
        int r = (int)((b >> 6) % N_RAICES);
        GATransform t;
        t.pos = f_vec3(b, POSV, 6);
        t.rot = GA_QuatFromAxisAngle(f_vec3(b >> 2, POSV, 6), ANGV[(b >> 7) % 4]);
        t.scale = f_vec3(b >> 9, SCV, 3);
        if (GA_SetHostTransform(c->raiz[r], &t) != GA_OK) return 20;
        break;
    }
    case 1: { /* transformada local en caliente */
        GATransform t;
        t.pos = f_vec3(b, POSV, 6);
        t.rot = GA_QuatFromAxisAngle(f_vec3(b >> 2, POSV, 6), ANGV[(b >> 7) % 4]);
        t.scale = f_vec3(b >> 9, SCV, 3);
        if (GA_SetLocal(c->ancla[ai], &t) != GA_OK) return 21;
        const GATransform* chk = GA_GetLocal(c->ancla[ai]);
        if (chk->pos.x != t.pos.x || chk->rot.w != t.rot.w) return 22;
        break;
    }
    case 2: { /* attach nuevo (RIGID o SMOOTH) */
        if (c->n_rec >= MAX_ATTACH) break;
        Rec* r = &c->rec[c->n_rec];
        memset(r, 0, sizeof *r);
        snprintf(r->nombre, sizeof r->nombre, "fz%u", c->nombre_seq++);
        r->anchor = c->ancla[ai];
        r->local.pos = f_vec3(b, POSV, 6);
        r->local.rot = GA_QuatFromAxisAngle(f_vec3(b >> 2, POSV, 6),
                                            ANGV[(b >> 7) % 4]);
        r->local.scale = f_vec3(b >> 9, SCV, 3);
        r->smooth = (b & 1u) ? GA_SMOOTH : GA_RIGID;
        r->rate = (b & 2u) ? RATEV[(b >> 5) % 4] : 0.0f;
        r->mode = (b & 4u) ? GA_SCALE_COMPENSATE : GA_SCALE_INHERIT;
        r->activo = true;
        GAAttachDef d;
        memset(&d, 0, sizeof d);
        d.nombre = r->nombre;
        d.anchor = r->anchor;
        d.pos = r->local.pos;
        d.rot = r->local.rot;
        d.scale = r->local.scale;
        d.smooth = r->smooth;
        d.rate = r->rate;
        d.scaleMode = r->mode;
        int id = GA_Attach(&d);
        if (id < 0) return 23;
        r->id = id;
        c->n_rec++;
        break;
    }
    case 3: { /* detach: lápida, ids estables */
        int vivos = 0, vivas[MAX_ATTACH];
        for (int i = 0; i < c->n_rec; i++)
            if (c->rec[i].activo) vivas[vivos++] = i;
        if (vivos == 0) break;
        int k = vivas[(b >> 5) % (uint32_t)vivos];
        if (GA_Detach(c->rec[k].id) != GA_OK) return 24;
        if (GA_GetAttachWorld(c->rec[k].id) == NULL) return 25;
        c->rec[k].activo = false;
        /* los ids RESTANTES siguen vivos y sus mundiales intactas */
        for (int i = 0; i < c->n_rec; i++) {
            Rec* r = &c->rec[i];
            if (!r->activo) continue;
            const GATransform* w = GA_GetAttachWorld(r->id);
            if (!w) return 26;
            if (r->resuelto && !t_eq(w, &r->prev)) return 27;
        }
        break;
    }
    case 4: { /* Resolve con dt binario */
        GA_Resolve(DTS[b & 1u]);
        int rc = invariante_resolves(c);
        if (rc) return rc;
        for (int i = 0; i < c->n_rec; i++) {
            Rec* r = &c->rec[i];
            if (!r->activo) continue;
            r->prev = *GA_GetAttachWorld(r->id);
            r->resuelto = true;
        }
        break;
    }
    case 5: { /* Resolve con dt=0: SMOOTH resuelto CONGELADO */
        GA_Resolve(0.0f);
        int rc = invariante_resolves(c);
        if (rc) return rc;
        for (int i = 0; i < c->n_rec; i++) {
            Rec* r = &c->rec[i];
            if (!r->activo) continue;
            const GATransform* w = GA_GetAttachWorld(r->id);
            if (r->smooth == GA_SMOOTH && r->resuelto && !t_eq(w, &r->prev))
                return 35; /* dt=0 movió un smooth: idempotencia rota */
            r->prev = *w;
            r->resuelto = true;
        }
        break;
    }
    case 6: { /* salida 2D del mismo núcleo: finita */
        float x, y, rot, s;
        GA_Get2D(c->ancla[ai], &x, &y, &rot, &s);
        if (!isfinite(x) || !isfinite(y) || !isfinite(rot) || !isfinite(s))
            return 36;
        break;
    }
    default: { /* consultas de schema honestas */
        if (GA_Id(GA_Name(c->ancla[ai])) != c->ancla[ai]) return 37;
        if (GA_Id("no_existe_xyz") != -1) return 38;
        break;
    }
    }

    /* invariante global: stats->resolves monótono estricto por Resolve */
    uint64_t res = GA_GetStats()->resolves;
    if (res < c->resolves_prev) return 39;
    c->resolves_prev = res;
    return 0;
}

int main(void)
{
    int rc = 0;
    GTTester* t = GT_New("ganchos fuzz");

    /* F1: fuzz 50k con invariantes exactas */
    Ctx c;
    memset(&c, 0, sizeof(c));
    if (GA_Init(NULL) != GA_OK) return 1;
    for (int i = 0; i < N_RAICES; i++) {
        GADef d;
        char nom[GA_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "raiz%d", i);
        d.nombre = nom;
        d.parent = -1;
        d.scale.x = d.scale.y = d.scale.z = 1.0f;
        c.raiz[i] = c.ancla[i] = GA_Define(&d);
        if (c.ancla[i] < 0) return 1;
    }
    for (int i = 0; i < N_HIJAS; i++) {
        GADef d;
        char nom[GA_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "hija%d", i);
        d.nombre = nom;
        d.parent = c.ancla[(i * 7 + 3) % N_ANCLAS]; /* árbol mezclado */
        d.pos = f_vec3((uint32_t)(i * 131 + 7), POSV, 6);
        d.rot = GA_QuatFromAxisAngle(f_vec3((uint32_t)(i * 17 + 1), POSV, 6),
                                     ANGV[i % 4]);
        d.scale.x = d.scale.y = d.scale.z = SCV[i % 3];
        c.ancla[N_RAICES + i] = GA_Define(&d);
        if (c.ancla[N_RAICES + i] < 0) return 1;
    }
    GT_Fuzz(t, "ganchos", 0x6A4C50u, 50000u, fuzz_op, &c);

    /* F2: golden byte a byte del estado final */
    {
        uint8_t buf[8192];
        size_t off = 0;
        const GAStats* st = GA_GetStats();
        memcpy(buf + off, st, sizeof *st);
        off += sizeof *st;
        for (int i = 0; i < N_ANCLAS; i++) {
            memcpy(buf + off, GA_GetWorld(c.ancla[i]), sizeof(GATransform));
            off += sizeof(GATransform);
        }
        int activos = 0;
        for (int i = 0; i < c.n_rec; i++) {
            if (!c.rec[i].activo) continue;
            uint32_t id32 = (uint32_t)c.rec[i].id;
            memcpy(buf + off, &id32, sizeof id32);
            off += sizeof id32;
            memcpy(buf + off, GA_GetAttachWorld(c.rec[i].id),
                   sizeof(GATransform));
            off += sizeof(GATransform);
            activos++;
        }
        memcpy(buf + off, &activos, sizeof activos);
        off += sizeof activos;
        GT_Golden(t, "../../test/ganchos/golden/fuzz_estado_v1.bin", buf, off);
    }

    /* F3: presupuesto de Resolve con límite duro (contrato <= 0.05 ms) */
    {
        if (GA_Init(NULL) != GA_OK) return 1;
        GADef d;
        char nom[GA_MAX_NAME + 1];
        memset(&d, 0, sizeof d);
        snprintf(nom, sizeof nom, "cadenaraiz");
        d.nombre = nom;
        d.parent = -1;
        d.scale.x = d.scale.y = d.scale.z = 1.0f;
        int raiz = GA_Define(&d);
        int prev = raiz;
        for (int i = 1; i < 128; i++) {
            memset(&d, 0, sizeof d);
            snprintf(nom, sizeof nom, "c%d", i);
            d.nombre = nom;
            d.parent = prev;
            d.pos.y = 0.5f;
            d.scale.x = d.scale.y = d.scale.z = 1.0f;
            prev = GA_Define(&d);
            if (prev < 0) return 1;
        }
        GAAttachDef ad;
        memset(&ad, 0, sizeof ad);
        ad.smooth = GA_SMOOTH;
        ad.scaleMode = GA_SCALE_INHERIT;
        for (int i = 0; i < 128; i++) {
            char nom[GA_MAX_NAME + 1];
            snprintf(nom, sizeof nom, "a%d", i);
            ad.nombre = nom;
            ad.anchor = prev;
            ad.pos.x = 0.25f;
            if (GA_Attach(&ad) < 0) return 1;
        }
        GATransform host;
        memset(&host, 0, sizeof host);
        host.rot.w = 1.0f;
        host.scale.x = host.scale.y = host.scale.z = 1.0f;
        double t0 = GT_NowMs();
        for (int i = 0; i < 10000; i++) {
            GA_SetHostTransform(raiz, &host);
            GA_Resolve(1.0f / 64.0f);
        }
        double por_resolve = (GT_NowMs() - t0) / 10000.0;
        GT_Budget(t, "resolve 128 anclas en cadena + 128 SMOOTH", por_resolve,
                  0.05);
        printf("presupuesto: %.4f ms por resolve (contrato <= 0.05)\n",
               por_resolve);
        GA_Shutdown();
    }

    GA_Shutdown();
    GT_Summary(t);
    rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
