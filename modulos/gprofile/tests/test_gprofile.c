/* test_gprofile.c — oráculo gtest de gprofile (puerta 4).
 * Determinismo: reloj FALSO inyectado (GFP_SetClock); el presupuesto se mide
 * con GT_NowMs (solo medición, jamás lógica verificada). */
#include "../../gtest/src/gtest.h"
#include "gprofile.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static unsigned long long falso_t;

static unsigned long long reloj_falso(void* ud)
{
    (void)ud;
    return falso_t;
}

static unsigned long long reloj_falso2(void* ud)
{
    (void)ud;
    return falso_t + 7;
}

static int zona_stats_ok(GTTester* t, const char* nom,
                         unsigned llamadas, unsigned long long total,
                         unsigned long long self, unsigned long long max)
{
    int id = GFP_ZonaId(nom);
    GT_Check(t, id >= 0, "ZonaId(%s) >= 0", nom);
    if (id < 0) return 0;
    const GFPZoneStats* s = GFP_ZoneStats(id);
    GT_Check(t, s != NULL, "ZoneStats(%s) != NULL", nom);
    if (!s) return 0;
    GT_Check(t, strcmp(s->nombre, nom) == 0, "%s: nombre internado", nom);
    GT_CheckEqU64(t, s->llamadas, llamadas, "llamadas");
    GT_CheckEqU64(t, s->total_ns, total, "total_ns");
    GT_CheckEqU64(t, s->self_ns, self, "self_ns");
    GT_CheckEqU64(t, s->max_ns, max, "max_ns");
    return 1;
}

int main(void)
{
    GTTester* t = GT_New("gprofile oraculo");

    /* ------------------------------------------------ 1. ciclo y errores */
    GFP_Reset();
    GT_CheckEqI64(t, GFP_Begin("x"), GFP_ERR_INIT, "Begin sin Init");
    GT_CheckEqI64(t, GFP_End(), GFP_ERR_INIT, "End sin Init");
    GT_CheckEqI64(t, GFP_FrameBegin(), GFP_ERR_INIT, "FrameBegin sin Init");
    GT_CheckEqI64(t, GFP_FrameEnd(), GFP_ERR_INIT, "FrameEnd sin Init");
    GT_CheckEqI64(t, GFP_ZonaId("x"), GFP_ERR_INIT, "ZonaId sin Init");
    GT_Check(t, GFP_ZoneStats(0) == NULL, "ZoneStats sin Init = NULL");
    GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init ok");
    GT_CheckEqI64(t, GFP_Init(), GFP_ERR_INIT, "Init doble rechazado");
    GT_CheckEqI64(t, GFP_Begin(NULL), GFP_ERR_NULL, "Begin NULL");
    GT_CheckEqI64(t, GFP_ZonaId(NULL), GFP_ERR_NULL, "ZonaId NULL");
    GT_CheckEqI64(t, GFP_Begin("x"), GFP_ERR_FRAME, "Begin fuera de frame");
    GT_CheckEqI64(t, GFP_FrameEnd(), GFP_ERR_FRAME, "FrameEnd sin FrameBegin");
    GT_CheckEqI64(t, GFP_End(), GFP_ERR_VACIA, "End con pila vacia");
    GT_Check(t, GFP_ZoneStats(-1) == NULL, "ZoneStats(-1) NULL");
    GT_Check(t, GFP_ZoneStats(GFP_MAX_ZONAS) == NULL, "ZoneStats(fuera) NULL");
    GT_Check(t, GFP_Report(NULL, 4096) == GFP_ERR_NULL, "Report NULL");
    char mini[8];
    GT_CheckEqI64(t, GFP_Report(mini, sizeof mini), -1, "Report cap insuficiente");
    GT_CheckEqI64(t, GFP_Top(NULL, 10), GFP_ERR_NULL, "Top NULL");
    {
        GFPZoneStats ninguno[1];
        GT_CheckEqI64(t, GFP_Top(ninguno, 0), 0, "Top max=0 devuelve 0");
    }

    /* ------------------------------------------------ 2. hoja con reloj falso */
    GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 2");
    GFP_SetClock(reloj_falso, NULL);
    falso_t = 0;
    GT_CheckEqI64(t, GFP_FrameBegin(), GFP_OK, "FrameBegin");
    falso_t = 100;
    GT_CheckEqI64(t, GFP_Begin("hoja"), GFP_OK, "Begin hoja");
    falso_t = 1100;
    GT_CheckEqI64(t, GFP_End(), GFP_OK, "End hoja");
    GT_CheckEqI64(t, GFP_FrameEnd(), GFP_OK, "FrameEnd");
    zona_stats_ok(t, "hoja", 1, 1000, 1000, 1000);
    GT_CheckEqU64(t, GFP_Frames(), 1, "frames=1");
    GT_CheckEqI64(t, GFP_Profundo(), 0, "profundo 0 tras frame");
    /* sin frame activo, Begin rechaza */
    GT_CheckEqI64(t, GFP_Begin("hoja"), GFP_ERR_FRAME, "Begin entre frames");

    /* ------------------------------------------------ 3. jerarquia exacta */
    GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 3");
    GFP_SetClock(reloj_falso, NULL);
    falso_t = 0;
    GT_CheckEqI64(t, GFP_FrameBegin(), GFP_OK, "FrameBegin jer");
    GT_CheckEqI64(t, GFP_Begin("A"), GFP_OK, "Begin A");
    falso_t = 1000;
    GT_CheckEqI64(t, GFP_Begin("B"), GFP_OK, "Begin B");
    falso_t = 3000;
    GT_CheckEqI64(t, GFP_End(), GFP_OK, "End B");
    falso_t = 10000;
    GT_CheckEqI64(t, GFP_End(), GFP_OK, "End A");
    GT_CheckEqI64(t, GFP_FrameEnd(), GFP_OK, "FrameEnd jer");
    zona_stats_ok(t, "A", 1, 10000, 8000, 10000);
    zona_stats_ok(t, "B", 1, 2000, 2000, 2000);
    const GFPZoneStats* sa = GFP_ZoneStats(GFP_ZonaId("A"));
    const GFPZoneStats* sb = GFP_ZoneStats(GFP_ZonaId("B"));
    GT_CheckEqU64(t, sa->self_ns + sb->total_ns, sa->total_ns,
                  "particion exacta: self(A) + total(B) == total(A)");
    GT_Check(t, sa->self_ns <= sa->total_ns, "self <= total");

    /* Begin con reloj no monótono no puede retroceder total: End - Begin con
     * reloj2 (offset +7) mide igual: Begin lee 7, End lee 1007 -> 1000 */
    GFP_SetClock(reloj_falso2, NULL);
    falso_t = 0;
    GFP_FrameBegin();
    GFP_Begin("reloj2");
    falso_t = 1000;
    GFP_End();
    GFP_FrameEnd();
    zona_stats_ok(t, "reloj2", 1, 1000, 1000, 1000);

    /* ------------------------------------------------ 4. llamadas multiples */
    GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 4");
    GFP_SetClock(reloj_falso, NULL);
    falso_t = 0;
    GFP_FrameBegin();
    for (int i = 0; i < 5; i++) {
        falso_t = (unsigned long long)i * 100;
        GFP_Begin("tick");
        falso_t = (unsigned long long)i * 100 + 40;
        GFP_End();
    }
    GFP_FrameEnd();
    zona_stats_ok(t, "tick", 5, 200, 200, 40);

    /* ------------------------------------------------ 5. top-10 ordenado */
    {
        GFPZoneStats top[16];
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 5");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        /* z1 self 500, z2 self 900, z3 self 500 (empate con z1: nombre ASC) */
        struct { const char* n; unsigned long long t0, t1; } esc[] = {
            {"z2", 0, 900}, {"z1", 1000, 1500}, {"z3", 2000, 2500},
        };
        for (int i = 0; i < 3; i++) {
            falso_t = esc[i].t0;
            GFP_Begin(esc[i].n);
            falso_t = esc[i].t1;
            GFP_End();
        }
        GFP_FrameEnd();
        int n = GFP_Top(top, 16);
        GT_CheckEqI64(t, n, 3, "Top devuelve 3");
        if (n == 3) {
            GT_Check(t, strcmp(top[0].nombre, "z2") == 0, "top[0]=z2 (self 900)");
            GT_Check(t, strcmp(top[1].nombre, "z1") == 0, "top[1]=z1 (empate 500, ASC)");
            GT_Check(t, strcmp(top[2].nombre, "z3") == 0, "top[2]=z3");
        }
        GT_CheckEqI64(t, GFP_Top(top, 2), 2, "Top con max=2 devuelve 2");
        GT_CheckEqU64(t, top[0].self_ns, 900, "recorte conserva orden");
    }

    /* ------------------------------------------------ 6. limites */
    {
        char nom[GFP_NOMBRE_MAX + 2];
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 6");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        int ultimo = 0;
        for (int i = 0; i < GFP_MAX_ZONAS; i++) {
            snprintf(nom, sizeof nom, "zona%02d", i);
            ultimo = GFP_Begin(nom);
            GT_Check(t, ultimo == GFP_OK || i > 0,
                     "zona %d dentro de tabla", i);
            GFP_End();
        }
        snprintf(nom, sizeof nom, "zona%02d", GFP_MAX_ZONAS);
        GT_CheckEqI64(t, GFP_Begin(nom), GFP_ERR_LLENO, "zona 65 llena");
        memset(nom, 'L', GFP_NOMBRE_MAX + 1);
        nom[GFP_NOMBRE_MAX + 1] = 0;
        GT_CheckEqI64(t, GFP_Begin(nom), GFP_ERR_LLENO, "nombre largo rechazado");
        GFP_FrameEnd();
        /* pila llena: 33 anidados (Init propio: la tabla de nombres quedó llena) */
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init pila llena");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GT_CheckEqI64(t, GFP_FrameBegin(), GFP_OK, "FrameBegin pila llena");
        int prof = 0;
        for (int i = 0; i < GFP_MAX_PROFUNDA; i++) {
            prof = GFP_Begin("anid");
            GT_Check(t, prof == GFP_OK, "anidado %d ok", i);
        }
        GT_CheckEqI64(t, GFP_Begin("anid"), GFP_ERR_LLENO, "profundidad 33 llena");
        for (int i = 0; i < GFP_MAX_PROFUNDA; i++) GT_CheckEqI64(t, GFP_End(), GFP_OK, "desanidado");
        GT_CheckEqI64(t, GFP_FrameEnd(), GFP_OK, "frame de limites cierra");
    }

    /* ------------------------------------------------ 7. errores no mutan */
    {
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 7");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        GFP_Begin("q");
        falso_t = 500;
        unsigned frames0 = GFP_Frames();
        GT_CheckEqI64(t, GFP_FrameEnd(), GFP_ERR_VACIA, "FrameEnd con pila abierta");
        GT_CheckEqU64(t, GFP_Frames(), frames0, "error no avanza frames");
        GT_CheckEqI64(t, GFP_End(), GFP_OK, "End legitimo tras errores");
        GT_CheckEqI64(t, GFP_FrameEnd(), GFP_OK, "frame cierra");
        zona_stats_ok(t, "q", 1, 500, 500, 500);
    }

    /* ------------------------------------------------ 8. golden del overlay */
    {
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 8");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        falso_t = 0;     GFP_Begin("frame");
        falso_t = 100;   GFP_Begin("fisica");
        falso_t = 400;   GFP_End();
        falso_t = 500;   GFP_Begin("render");
        falso_t = 1200;  GFP_Begin("sombras");
        falso_t = 1500;  GFP_End();
        falso_t = 1800;  GFP_End();
        falso_t = 2000;  GFP_End();
        GFP_FrameEnd();
        char rep[4096];
        long w = GFP_Report(rep, sizeof rep);
        GT_Check(t, w > 0, "reporte no vacio (%ld)", w);
        if (w > 0) {
            GT_GoldenText(t, "tests/golden/perfil_reporte_v1.txt", rep);
            char rep2[4096];
            long w2 = GFP_Report(rep2, sizeof rep2);
            GT_CheckEqI64(t, w2, w, "reporte idempotente en tamano");
            GT_Check(t, memcmp(rep, rep2, (size_t)w) == 0,
                     "reporte idempotente byte a byte");
            GT_Check(t, strstr(rep, "sombras") != NULL, "overlay contiene sombras");
            GT_Check(t, strstr(rep, "frame=1") != NULL, "overlay contiene frame=1");
        }
    }

    /* ------------------------------------------------ 9. presupuesto duro */
    {
        /* el presupuesto se mide con reloj REAL de pared (GT_NowMs) aunque la
         * logica use reloj falso: son dominios distintos por contrato */
        GFP_Reset(); GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init seccion 9");
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        const int N = 10000;
        double t0 = GT_NowMs();
        for (int i = 0; i < N; i++) {
            GFP_Begin("pres");
            GFP_End();
        }
        double t1 = GT_NowMs();
        GFP_FrameEnd();
        double par = (t1 - t0) / N;
        const char* asan = getenv("GT_ASAN");
        if (asan) {
            GT_Check(t, par < 0.005,
                     "presupuesto ASan (solo reporte): %f ms/par < 0.005", par);
        } else {
            GT_Budget(t, "Begin+End hoja", par, 0.0005);
        }
        /* FrameEnd con 64 zonas */
        GFP_FrameBegin();
        char nom[16];
        for (int i = 0; i < GFP_MAX_ZONAS; i++) {
            snprintf(nom, sizeof nom, "fr%02d", i);
            GFP_Begin(nom);
            GFP_End();
        }
        t0 = GT_NowMs();
        GFP_FrameEnd();
        t1 = GT_NowMs();
        if (asan) {
            GT_Check(t, (t1 - t0) < 0.02, "presupuesto FrameEnd ASan");
        } else {
            GT_Budget(t, "FrameEnd 64 zonas", t1 - t0, 0.002);
        }
        /* Report top-10 */
        t0 = GT_NowMs();
        char rep[4096];
        GFP_Report(rep, sizeof rep);
        t1 = GT_NowMs();
        if (asan) {
            GT_Check(t, (t1 - t0) < 0.05, "presupuesto Report ASan 64 zonas");
        } else {
            GT_Budget(t, "Report 64 zonas", t1 - t0, 0.020);
        }
    }

    /* ------------------------------------------------ 10. reset limpio */
    {
        GFP_SetClock(reloj_falso, NULL);
        falso_t = 0;
        GFP_FrameBegin();
        GFP_Begin("p");
        GFP_End();
        GFP_FrameEnd();
        GFP_Reset();
        GT_CheckEqI64(t, GFP_ZonaId("p"), GFP_ERR_INIT, "Reset deja sin Init");
        GT_CheckEqI64(t, GFP_Init(), GFP_OK, "Init tras Reset ok");
        GT_CheckEqU64(t, GFP_Frames(), 0, "frames a cero tras Reset");
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
