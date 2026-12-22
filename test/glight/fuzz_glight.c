/* fuzz_glight.c — fuzz determinista (gtest) de glight: 12k operaciones
 * LCG sobre el almacén real (add/remove/set de luces de los tres tipos
 * con todos los campos, Eval y EvalAll en puntos variados) con MODELO
 * DE ESTADO espejo e invariantes POR ITERACIÓN: Eval es función pura
 * ×2, contribución acotada por la fórmula del contrato, ventanado
 * (fuera del radio = 0), desync modelo-motor imposible (incluida la
 * reasignación swap-with-last de los ids-índice). Golden byte a byte
 * del estado final. Sale 0 solo si TODO pasó. */
#include "../../modules/glight/src/glight.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define EPS 1e-4f
#define MAXL GLT_MAX_LIGHTS

typedef struct {
    GLLight l[MAXL];        /* modelo espejo (normalizado como el motor) */
    int n;
    uint32_t adds, removes, sets, evals;
} Ctx;

/* normalización idéntica a la del motor (mismas operaciones float:
 * el modelo debe casar BIT A BIT con la validación del núcleo) */
static void normaliza(GLLight* l)
{
    if (l->type != GLT_DIRECTIONAL && l->type != GLT_SPOT) return;
    float len = sqrtf(l->dx * l->dx + l->dy * l->dy + l->dz * l->dz);
    if (len < 1e-6f) return;
    l->dx /= len; l->dy /= len; l->dz /= len;
}

/* fórmula del CONTRATO, escrita independientemente del núcleo */
static float evalModelo(const GLLight* l, float x, float y, float z)
{
    if (l->type == GLT_DIRECTIONAL) return l->lux;
    float dx = x - l->x, dy = y - l->y, dz = z - l->z;
    float d2 = dx * dx + dy * dy + dz * dz;
    float d = sqrtf(d2);
    if (d >= l->radius) return 0.0f;
    float w = 1.0f - d2 / (l->radius * l->radius);
    if (w < 0.0f) w = 0.0f;
    float e = l->candela * w / (d2 + EPS);
    if (l->type == GLT_SPOT && d > 0.0f) {
        float cosp = (dx * l->dx + dy * l->dy + dz * l->dz) / d;
        if (cosp <= l->cosOuter) return 0.0f;
        float den = l->cosInner - l->cosOuter;
        float tt = den > 0.0f ? (cosp - l->cosOuter) / den : 1.0f;
        if (tt > 1.0f) tt = 1.0f;
        e *= tt;
    }
    return e;
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Ctx* c = (Ctx*)ud;
    (void)caso;
    uint32_t op = a % 10;
    GLLight l;
    memset(&l, 0, sizeof l);

    switch (op) {
    case 0: case 1: case 2: { /* add: tipo por op, campos del LCG */
        l.type = (int)op;     /* 0=dir, 1=point, 2=spot */
        if (op == GLT_DIRECTIONAL) {
            float ang = (float)((b & 0xFF) % 360) * 0.01745329f;
            l.dx = cosf(ang); l.dz = sinf(ang);
            if (fabsf(l.dx) < 1e-3f && fabsf(l.dz) < 1e-3f) l.dy = 1.0f;
            l.lux = (float)(b % 1000) / 10.0f;
        } else {
            l.x = (float)((b & 0xF) - 8) / 2.0f;
            l.y = (float)(((b >> 4) & 0xF) - 8) / 2.0f;
            l.z = (float)(((b >> 8) & 0xF) - 8) / 2.0f;
            l.candela = (float)((b >> 12) % 5000) / 10.0f;
            l.radius = 0.5f + (float)((b >> 16) % 40) / 10.0f;
            if (op == GLT_SPOT) {
                float ang = (float)((b % 360)) * 0.01745329f;
                l.dx = cosf(ang); l.dz = sinf(ang);
                if (fabsf(l.dx) < 1e-3f && fabsf(l.dz) < 1e-3f) l.dy = 1.0f;
                l.cosOuter = -0.9f + (float)((b >> 20) % 10) / 10.0f;
                l.cosInner = l.cosOuter + (float)((b >> 24) % 8) / 10.0f;
                if (l.cosInner > 1.0f) l.cosInner = 1.0f;
            }
        }
        l.r = 1.0f; l.g = 1.0f; l.b = 1.0f;
        normaliza(&l);
        if (c->n < MAXL) {
            int id = GLT_Add(&l);
            if (id < 0) return 1;             /* con hueco jamás rechaza */
            c->l[c->n++] = l;
            c->adds++;
        } else if (GLT_Add(&l) != -1) {
            return 2;                          /* lleno debía rechazar */
        }
        break;
    }
    case 3: case 4: { /* remove (swap-with-last): reasigna el modelo */
        if (c->n > 0) {
            int k = (int)((b >> 6) % (uint32_t)c->n);
            GLT_Remove(k);
            /* swap-with-last: el hueco last migra a k (los ids son
             * índices; el modelo reasigna igual que texturas/gworld) */
            int last = c->n - 1;
            c->l[k] = c->l[last];
            c->n--;
            c->removes++;
        }
        break;
    }
    case 5: { /* set en vivo sobre una luz existente */
        if (c->n > 0) {
            int k = (int)((b >> 8) % (uint32_t)c->n);
            l = c->l[k];
            l.candela = (float)((b >> 12) % 5000) / 10.0f;
            l.lux = (float)((b >> 12) % 1000) / 10.0f;
            l.radius = 0.5f + (float)((b >> 16) % 40) / 10.0f;
            if (GLT_Set(k, &l) != GLT_OK) return 3;
            c->l[k] = l;
            c->sets++;
        }
        break;
    }
    default: { /* eval en punto variado + pureza */
        float px = -4.0f + 8.0f * ((b & 0xFF) / 255.0f);
        float py = -4.0f + 8.0f * (((b >> 8) & 0xFF) / 255.0f);
        float pz = -4.0f + 8.0f * (((b >> 16) & 0xFF) / 255.0f);
        for (int i = 0; i < c->n; i++) {
            float e1 = GLT_Eval(i, px, py, pz);
            float e2 = GLT_Eval(i, px, py, pz);
            c->evals += 2;
            if (e1 != e2) return 4;                 /* Eval NO es pura */
            float em = evalModelo(&c->l[i], px, py, pz);
            if (fabsf(e1 - em) > 1e-3f * (1.0f + fabsf(em))) return 5;
            if (e1 < 0.0f) return 6;
        }
        break;
    }
    }

    /* invariantes: count, orden de índices, EvalAll == Eval por índice */
    if (GLT_Count() != c->n) return 7;
    float out[MAXL];
    int wr = GLT_EvalAll(1.5f, -0.5f, 2.0f, out, MAXL);
    if (wr != (c->n < MAXL ? c->n : MAXL)) return 8;
    for (int i = 0; i < c->n; i++) {
        const GLLight* g = GLT_Get(i);
        if (!g) return 9;
        if (memcmp(g, &c->l[i], sizeof(GLLight)) != 0) return 10;
        float ei = GLT_Eval(i, 1.5f, -0.5f, 2.0f);
        if (i < wr && fabsf(ei - out[i]) > 1e-6f) return 11;
    }
    const GLTStats* st = GLT_Stats();
    if (!st || st->live != (uint32_t)c->n) return 12;
    if (st->addedTotal != c->adds || st->removedTotal != c->removes) return 13;
    return 0;
}

int main(void)
{
    GTTester* t = GT_New("glight fuzz");
    Ctx c;
    memset(&c, 0, sizeof(c));

    GLT_Init();
    GT_Fuzz(t, "glight", 0x61C7u, 12000u, fuzz_op, &c);

    /* golden byte a byte del estado final: contribuciones en una malla */
    {
        static float tabla[8][MAXL];
        for (int i = 0; i < 8; i++)
            GLT_EvalAll((float)i - 3.5f, 0.25f * (float)i, 1.0f, tabla[i], MAXL);
        GT_Golden(t, "../../test/glight/golden/fuzz_luces_v1.bin", tabla, sizeof tabla);
        GLTStats st;
        memset(&st, 0, sizeof st);          /* cero padding: golden estable */
        st = *GLT_Stats();
        GT_Golden(t, "../../test/glight/golden/fuzz_estado_v1.bin", &st, sizeof st);
    }

    GLT_Shutdown();
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
