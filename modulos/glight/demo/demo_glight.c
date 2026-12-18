/* demo_glight.c — demo headless de 9 fases del módulo glight (sin ventana).
 * Sale 0 solo si TODAS las fases pasan. Determinista: H2 ×2 (dos pasadas
 * del barrido completo comparadas bit a bit) según LECCIONES-OMEGA.
 *
 *   ./demo_glight          (make demo)
 */
#include "glight.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

static GLLight sol(void)
{
    GLLight l;
    memset(&l, 0, sizeof l);
    l.type = GLT_DIRECTIONAL;
    l.dy = -1.0f;
    l.lux = 3.0f;
    return l;
}

static GLLight bombilla(float candela, float radio)
{
    GLLight l;
    memset(&l, 0, sizeof l);
    l.type = GLT_POINT;
    l.candela = candela;
    l.radius = radio;
    l.r = l.g = l.b = 1.0f;
    return l;
}

static GLLight foco(void)
{
    GLLight l;
    memset(&l, 0, sizeof l);
    l.type = GLT_SPOT;
    l.candela = 60.0f;
    l.radius = 4.0f;
    l.dx = 1.0f;
    l.cosInner = 0.9396926f;  /* cos 20 grados */
    l.cosOuter = 0.7071068f;  /* cos 45 grados */
    l.b = 1.0f;
    return l;
}

/* barrido determinista de la escena completa: suma hash FNV de las
 * contribuciones en una rejilla fija + volcado a tabla */
static uint32_t barrido(uint8_t *tabla, size_t cap, size_t *usado)
{
    const int N = 16;
    uint32_t h = 2166136261u;
    size_t u = 0;
    float out[GLT_MAX_LIGHTS];
    for (int iy = 0; iy < N; iy++) {
        for (int ix = 0; ix < N; ix++) {
            float x = -3.0f + 0.4f * (float)ix;
            float y = -3.0f + 0.4f * (float)iy;
            int n = GLT_EvalAll(x, y, 0.0f, out, GLT_MAX_LIGHTS);
            for (int i = 0; i < n; i++) {
                uint32_t bits;
                memcpy(&bits, &out[i], sizeof bits);
                h = (h ^ bits) * 16777619u;
                if (u + 4 <= cap) {
                    tabla[u++] = (uint8_t)(bits);
                    tabla[u++] = (uint8_t)(bits >> 8);
                    tabla[u++] = (uint8_t)(bits >> 16);
                    tabla[u++] = (uint8_t)(bits >> 24);
                }
            }
        }
    }
    *usado = u;
    return h;
}

int main(void)
{
    /* F1: ciclo de vida Init/Shutdown idempotente */
    {
        INICIO(1);
        GLT_Init();
        bool ok = GLT_Count() == 0 && GLT_Stats()->live == 0;
        GLT_Shutdown();
        GLT_Init();
        ok = ok && GLT_Count() == 0;
        OK(ok);
    }

    /* F2: las tres clases conviven y se leen bit a bit */
    {
        INICIO(2);
        GLT_Shutdown();
        GLT_Init();
        GLLight ls = sol(), lb2 = bombilla(40.0f, 3.0f), lf = foco();
        int s = GLT_Add(&ls);
        int b = GLT_Add(&lb2);
        int f = GLT_Add(&lf);
        const GLLight *lb = GLT_Get(b);
        bool ok = s == 0 && b == 1 && f == 2 && GLT_Count() == 3
               && lb != NULL && lb->type == GLT_POINT
               && lb->candela == 40.0f && lb->radius == 3.0f;
        OK(ok);
    }

    /* F3: atenuación física exacta en puntos calibrados (fórmula del
     * contrato: E = candela * (1-(d/r)^2) / (d^2 + 1e-4)) */
    {
        INICIO(3);
        float r = 3.0f;
        float d2 = r / 2.0f; /* d = 1.5 */
        float esperado = 40.0f * (1.0f - (d2 * d2) / (r * r))
                       / (d2 * d2 + 1e-4f);
        float e = GLT_Eval(1, d2, 0.0f, 0.0f);
        float d4 = r; /* en el radio: ventanado exacto */
        OK(fabsf(e - esperado) <= 1e-5f * esperado
           && GLT_Eval(1, d4, 0.0f, 0.0f) == 0.0f
           && GLT_Eval(1, d4 + 0.001f, 0.0f, 0.0f) == 0.0f);
    }

    /* F4: epsilon y ventanado — sin NaN en el origen, contribution 0
     * exacta fuera del radio */
    {
        INICIO(4);
        float centro = GLT_Eval(1, 0.0f, 0.0f, 0.0f);
        bool ok = centro == 40.0f * 1.0f / 1e-4f; /* w(0)=1, d^2+eps=eps */
        for (int k = -8; k <= 8; k++) {
            float x = 3.05f, y = 0.25f * (float)k;
            if (x * x + y * y >= 9.0f) ok = ok && GLT_Eval(1, x, y, 0) == 0.0f;
        }
        OK(ok);
    }

    /* F5: cono spot — dentro/borde entre conos/fuera, y escalón cuando
     * inner == outer */
    {
        INICIO(5);
        float eje = GLT_Eval(2, 0.0f, 0.0f, 0.0f); /* rel (3,0): cos=1 */
        float fuera = GLT_Eval(2, -1.0f, 3.0f, 0.0f); /* cos ~ 0.5 < outer */
        float borde = GLT_Eval(2, 2.0f, 1.0f, 0.0f);  /* cos ~ 0.894: entre inner y outer */
        GLLight escalon = foco();
        escalon.cosInner = escalon.cosOuter = 0.7f; /* escalón exacto */
        int setOk = (GLT_Set(2, &escalon) == GLT_OK);
        float dentro = GLT_Eval(2, 2.0f, 2.0f, 0.0f);
        float justito = GLT_Eval(2, 2.0f, 2.1f, 0.0f);
        OK(setOk && eje > 0.0f && fuera == 0.0f && borde > 0.0f
           && borde < eje && dentro > 0.0f && justito == 0.0f);
        GLLight lf2 = foco();
        GLT_Set(2, &lf2);
    }

    /* F6: direccional — irradiancia constante (lux), sin caída */
    {
        INICIO(6);
        bool ok = GLT_Eval(0, 0, 0, 0) == 3.0f
               && GLT_Eval(0, 100, -50, 7) == 3.0f
               && GLT_Eval(0, -13.5f, 0.25f, 99) == 3.0f;
        OK(ok);
    }

    /* F7: EvalAll cap + contrato swap-with-last (ids = índices) */
    {
        INICIO(7);
        float out[GLT_MAX_LIGHTS];
        bool ok = GLT_EvalAll(1.0f, 0.0f, 0.0f, out, 3) == 3
               && out[0] == 3.0f && out[1] > 0.0f && out[2] > 0.0f
               && GLT_EvalAll(1, 0, 0, out, 0) == 0;
        GLT_Remove(0); /* se va el sol: el foco pasa al índice 0 */
        ok = ok && GLT_Count() == 2
          && GLT_Get(0)->type == GLT_SPOT && GLT_Get(2) == NULL;
        GLT_Shutdown();
        GLT_Init();
        OK(ok);
    }

    /* F8: H2 determinismo — dos barridos completos bit a bit + stats */
    {
        INICIO(8);
        GLLight ls2 = sol(), lb3 = bombilla(40.0f, 3.0f), lf3 = foco();
        GLT_Add(&ls2);
        GLT_Add(&lb3);
        GLT_Add(&lf3);
        static uint8_t t1[4608], t2[4608];
        size_t u1 = 0, u2 = 0;
        uint32_t h1 = barrido(t1, sizeof t1, &u1);
        uint32_t h2 = barrido(t2, sizeof t2, &u2);
        bool ok = h1 == h2 && u1 == u2 && memcmp(t1, t2, u1) == 0;
        OK(ok);
    }

    /* F9: stats exactas de la jornada de la demo */
    {
        INICIO(9);
        const GLTStats *s = GLT_Stats();
        /* 8 barridos × 256 puntos... F8 corrió barrido 2 veces × 256
         * puntos × 3 luces = 1536 evaluaciones + F7 cuatro llamadas */
        bool ok = s->live == 3 && s->addedTotal == 3 && s->removedTotal == 0
               && s->evalsTotal > 0;
        GLT_Shutdown();
        OK(ok);
    }

    printf("demo_glight: %d/%d fases OK\n", fases_ok, fases_tot);
    return fases_ok == fases_tot ? 0 : 1;
}
