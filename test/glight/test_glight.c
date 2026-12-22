/* test_glight.c — oráculo de glight sobre gtest (framework de la casa).
 * Checks exactos de validación, atenuación en puntos calibrados,
 * ventanado exacto, cono spot, contrato swap-with-last, límites sin
 * malloc y errores como valores + golden byte a byte + presupuesto
 * GT_Budget. Determinista, sin reloj en la lógica. */
#include "../../modules/glight/src/glight.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define EPS 1e-4f

static GLLight sol(void)
{
    GLLight l;
    memset(&l, 0, sizeof l);
    l.type = GLT_DIRECTIONAL;
    l.dx = 0.0f; l.dy = -1.0f; l.dz = 0.0f;
    l.lux = 3.0f;
    l.r = 1.0f; l.g = 0.95f; l.b = 0.9f;
    return l;
}

static GLLight bombilla(float radius, float candela)
{
    GLLight l;
    memset(&l, 0, sizeof l);
    l.type = GLT_POINT;
    l.x = 0.0f; l.y = 0.0f; l.z = 0.0f;
    l.candela = candela;
    l.radius = radius;
    return l;
}

/* GLT_Add toma puntero: helper para literales construidos por helpers */
static int agrega(GLLight l) { return GLT_Add(&l); }
static int fija(int id, GLLight l) { return GLT_Set(id, &l); }

static GLLight foco(void)
{
    GLLight l = bombilla(4.0f, 50.0f);
    l.type = GLT_SPOT;
    l.dx = 1.0f; l.dy = 0.0f; l.dz = 0.0f;
    l.cosInner = 0.9f;
    l.cosOuter = 0.5f;
    return l;
}

int main(void)
{
    GTTester* t = GT_New("glight oraculo");

    /* 1. direccional: lux constante, sin atenuación por distancia */
    {
        GT_CheckEqI64(t, GLT_Init(), 0, "init");
        int s = agrega(sol());
        GT_CheckEqI64(t, s, 0, "primera luz = índice 0");
        GT_CheckEqF64(t, (double)GLT_Eval(0, 0, 0, 0), 3.0, 1e-6, "lux en origen");
        GT_CheckEqF64(t, (double)GLT_Eval(0, 100, -50, 7), 3.0, 1e-6,
                      "lux a 100 m: sin atenuación");
        GT_Check(t, GLT_Get(0)->dy < -0.999f, "dirección normalizada al validar");
        GT_CheckEqI64(t, (int)GLT_Stats()->live, 1, "stats live=1");
    }

    /* 2. point: atenuación física exacta en puntos calibrados */
    {
        int id = agrega(bombilla(2.0f, 100.0f));
        GT_CheckEqI64(t, id, 1, "bombilla = índice 1");
        float r = 2.0f, cd = 100.0f;
        /* d = r/2: w = 1-0.25 = 0.75; E = cd*0.75/(r²/4 + eps) */
        float esp_d2 = cd * 0.75f / ((r / 2) * (r / 2) + EPS);
        GT_CheckEqF64(t, (double)GLT_Eval(1, (float)(r / 2), 0, 0),
                      (double)esp_d2, 1e-4, "E en d=r/2 (fórmula del contrato)");
        GT_CheckEqF64(t, (double)GLT_Eval(1, (float)r, 0, 0), 0.0, 1e-7,
                      "VENTANADO exacto: E(r) = 0");
        GT_CheckEqF64(t, (double)GLT_Eval(1, (float)(r + 0.001), 0, 0), 0.0, 1e-7,
                      "fuera del radio = 0 exacto");
        float e1 = GLT_Eval(1, 0.5f, 0, 0), e2 = GLT_Eval(1, 1.0f, 0, 0);
        GT_Check(t, e1 > e2, "monótona decreciente con la distancia");
        GT_Check(t, e1 > cd, "inversa-cuadrado supera la intensidad a d<1 (física)");
    }

    /* 3. spot: cono inner/outer con falloff */
    {
        int id = agrega(foco());
        GT_CheckEqI64(t, id, 2, "foco = índice 2");
        float eje = GLT_Eval(2, 2.0f, 0, 0);          /* sobre el eje: cos=1 */
        float fuera = GLT_Eval(2, 1.0f, 3.0f, 0);      /* cos ~ 0.316 < outer */
        float borde = GLT_Eval(2, 2.0f, 2.0f, 0);      /* cos = 1/√2 ~ 0.707 */
        GT_Check(t, eje > 0.0f, "spot sobre el eje ilumina");
        GT_CheckEqF64(t, (double)fuera, 0.0, 1e-7, "spot fuera del cono = 0");
        GT_Check(t, borde > 0.0f && borde < eje,
                 "falloff: entre inner y outer ilumina menos que el eje");
        GLLight escalon = foco();
        escalon.cosInner = 0.7f;
        escalon.cosOuter = 0.7f;                       /* escalón exacto */
        GT_CheckEqI64(t, GLT_Set(2, &escalon), GLT_OK, "set cono escalón");
        GT_Check(t, GLT_Eval(2, 2.0f, 2.0f, 0) > 0.0f, "cos == inner: dentro");
        GT_CheckEqF64(t, (double)GLT_Eval(2, 2.0f, 2.1f, 0), 0.0, 1e-7,
                      "cos < inner (escalón): 0");
    }

    /* 4. validación honesta: errores como valores, nada corrompe */
    {
        int n0 = GLT_Count();
        GLLight mala = sol();
        mala.type = 99;
        GT_CheckEqI64(t, agrega(mala), -1, "tipo malo = -1");
        mala = sol(); mala.lux = -1.0f;
        GT_CheckEqI64(t, agrega(mala), -1, "lux negativo = -1");
        mala = sol(); mala.dx = 0; mala.dy = 0; mala.dz = 0;
        GT_CheckEqI64(t, agrega(mala), -1, "dirección nula = -1");
        GLLight p = bombilla(0.0f, 1.0f);
        GT_CheckEqI64(t, agrega(p), -1, "radio 0 = -1");
        GLLight s = foco(); s.cosInner = 0.3f; s.cosOuter = 0.6f;
        GT_CheckEqI64(t, agrega(s), -1, "outer > inner = -1");
        GT_CheckEqI64(t, GLT_Add(NULL), -1, "luz nula = -1");
        GT_CheckEqI64(t, fija(99, sol()), GLT_ERR_ARG, "set id malo");
        GT_Check(t, GLT_Get(99) == NULL, "get id malo = NULL");
        GT_CheckEqF64(t, (double)GLT_Eval(99, 0, 0, 0), 0.0, 1e-7,
                      "eval id malo = 0 (documentado)");
        GT_CheckEqI64(t, GLT_Count(), n0, "ningún rechazo corrompió el almacén");
        GT_Check(t, GLT_GetError()[0] != '\0', "GetError con diagnóstico");
    }

    /* 5. techo: 8 luces, la 9ª = -1; EvalAll respeta cap */
    {
        GLT_Shutdown();
        GLT_Init();
        for (int i = 0; i < 8; i++) {
            GLLight l = bombilla(1.0f + (float)i, 10.0f);
            l.x = (float)i;
            GT_Check(t, GLT_Add(&l) == i, "luz i en su índice");
        }
        GT_CheckEqI64(t, agrega(bombilla(1, 1)), -1, "9ª luz = -1 (FULL)");
        float out[GLT_MAX_LIGHTS];
        GT_CheckEqI64(t, GLT_EvalAll(4, 0, 0, out, 8), 8, "EvalAll escribe 8");
        for (int i = 0; i < 8; i++)
            GT_Check(t, out[i] >= 0.0f, "contribución >= 0");
        GT_CheckEqI64(t, GLT_EvalAll(0, 0, 0, out, 3), 3, "cap chico: escribe 3");
        GT_CheckEqI64(t, GLT_EvalAll(0, 0, 0, out, 0), 0, "cap 0: escribe 0");
    }

    /* 6. contrato swap-with-last: los ids son índices */
    {
        GLT_Shutdown();
        GLT_Init();
        GLLight a = sol(), b = bombilla(2, 100), c = foco();
        GT_CheckEqI64(t, GLT_Add(&a), 0, "a = 0");
        GT_CheckEqI64(t, GLT_Add(&b), 1, "b = 1");
        GT_CheckEqI64(t, GLT_Add(&c), 2, "c = 2");
        GLT_Remove(0);                       /* c migra al hueco 0 */
        GT_CheckEqI64(t, GLT_Count(), 2, "count 2 tras remove");
        GT_CheckEqI64(t, (int)GLT_Get(0)->type, (int)GLT_SPOT,
                      "swap-with-last: el foco vive ahora en 0");
        GT_Check(t, GLT_Get(2) == NULL, "id 2 invalidado por el swap");
        GLT_Remove(5);                       /* fuera de rango: no-op */
        GT_CheckEqI64(t, GLT_Count(), 2, "remove de id malo = no-op");
        GT_CheckEqU64(t, GLT_Stats()->removedTotal, 1, "removedTotal = 1");
    }

    /* 7. golden byte a byte: escena fija → contribuciones en disco */
    {
        GLT_Shutdown();
        GLT_Init();
        agrega(sol());
        agrega(bombilla(3.0f, 25.0f));
        agrega(foco());
        struct { float x, y, z; } puntos[16];
        for (int i = 0; i < 16; i++) {
            puntos[i].x = -3.0f + 0.5f * (float)i;
            puntos[i].y = 1.0f + 0.25f * (float)(i % 5);
            puntos[i].z = 0.5f * (float)(i % 3);
        }
        float out[GLT_MAX_LIGHTS];
        static float tabla[16][GLT_MAX_LIGHTS];
        memset(tabla, 0, sizeof tabla);   /* EvalAll escribe n: el resto cero */
        for (int i = 0; i < 16; i++) {
            memset(out, 0, sizeof out);
            GLT_EvalAll(puntos[i].x, puntos[i].y, puntos[i].z, out, 8);
            memcpy(tabla[i], out, sizeof out);
        }
        /* determinismo en vivo: segunda pasada idéntica */
        static float tabla2[16][GLT_MAX_LIGHTS];
        memset(tabla2, 0, sizeof tabla2);
        for (int i = 0; i < 16; i++)
            GLT_EvalAll(puntos[i].x, puntos[i].y, puntos[i].z, tabla2[i], 8);
        GT_CheckBytes(t, tabla, tabla2, sizeof tabla,
                      "dos pasadas de la escena byte a byte");
        GT_Golden(t, "../../test/glight/golden/escena_luces_v1.bin", tabla, sizeof tabla);
    }

    /* 8. presupuesto: EvalAll de 8 luces con límite duro */
    {
        GLT_Shutdown();
        GLT_Init();
        for (int i = 0; i < 8; i++) {
            GLLight l = bombilla(5.0f, 100.0f);
            l.x = (float)i * 0.5f; l.y = 1.0f;
            GLT_Add(&l);
        }
        float out[GLT_MAX_LIGHTS];
        double t0 = GT_NowMs();
        int acc = 0;
        for (int i = 0; i < 10000; i++)
            acc += GLT_EvalAll(0.001f * (float)i, 0.5f, 0.25f, out, 8);
        double per = (GT_NowMs() - t0) / 10000.0;
        GT_CheckEqI64(t, acc == 80000 ? 1 : 0, 1, "EvalAll escribió 8 por paso");
        GT_Budget(t, "EvalAll 8 luces", per, 0.005);
        printf("presupuesto: EvalAll 8 luces = %.6f ms (<= 0.005)\n", per);
        GLT_Shutdown();
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
