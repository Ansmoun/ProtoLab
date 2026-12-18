/* demo_gprofile.c — demo headless de gprofile (F2 #7): fases EXIT 0.
 * Reloj falso programable: begin/end anidados, self-time visible,
 * presupuesto en exceso, top-10 y reporte textual determinista.
 */
#include "../src/gprofile.h"
#include <stdio.h>
#include <string.h>

static double g_tics[256];
static uint32_t g_ntics, g_itics;

static void reloj_reset(const double* v, uint32_t n)
{
    memcpy(g_tics, v, sizeof(double) * (size_t)n);
    g_ntics = n; g_itics = 0;
}

static double reloj_falso(void* ud)
{
    (void)ud;
    if (g_ntics == 0) return 0.0;
    if (g_itics >= g_ntics) return g_tics[g_ntics - 1];
    return g_tics[g_itics++];
}

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

int main(void)
{
    FASE(GPA_ResultStr(GPA_ERR_RELOJ)[0] == 'R', "result str");

    /* frame: Juego { Fisica(3ms), Dibujo { Sombras(2ms), Geom(4ms) } }
     * tics: J.b=0 F.b=2 F.e=5 D.b=5 S.b=5 S.e=7 G.b=7 G.e=11 D.e=12 J.e=14
     * J total 14 hijos 3+7 self 4; F self 3; D total 7 hijos 2+4 self 1;
     * S self 2; G self 4 */
    GPA_Init();
    GPA_SetReloj(reloj_falso, 0);
    double tics[] = { 0, 2, 5, 5, 5, 7, 7, 11, 12, 14 };
    reloj_reset(tics, 10);

    GPA_FrameBegin();
    FASE(GPA_ZonaBegin("Juego", 15.0) == GPA_OK, "begin Juego (presupuesto 15)");
    FASE(GPA_ZonaBegin("Fisica", 0) == GPA_OK, "begin Fisica");
    FASE(GPA_ZonaEnd() == GPA_OK, "end Fisica");
    FASE(GPA_ZonaBegin("Dibujo", 0) == GPA_OK, "begin Dibujo");
    FASE(GPA_ZonaBegin("Sombras", 0) == GPA_OK, "begin Sombras");
    FASE(GPA_ZonaEnd() == GPA_OK, "end Sombras");
    FASE(GPA_ZonaBegin("Geom", 0) == GPA_OK, "begin Geom");
    FASE(GPA_ZonaEnd() == GPA_OK, "end Geom");
    FASE(GPA_ZonaEnd() == GPA_OK, "end Dibujo");
    FASE(GPA_ZonaEnd() == GPA_OK, "end Juego");
    GPA_FrameEnd();

    FASE(GPA_ZonaCount() == 5, "5 zonas internadas");
    GPA_ZonaStat s;
    FASE(GPA_ZonaAt(0, &s) == GPA_OK && strcmp(s.nombre, "Juego") == 0,
         "zona 0 = Juego");
    FASE(s.hits == 1 && s.totalMs == 14.0, "Juego hits=1 total=14");
    FASE(s.selfMs == 4.0, "Juego self = 14-10 = 4");
    FASE(!s.exceso, "Juego dentro de presupuesto (15)");
    FASE(GPA_ZonaAt(2, &s) == GPA_OK && strcmp(s.nombre, "Dibujo") == 0 &&
         s.totalMs == 7.0 && s.selfMs == 1.0, "Dibujo total 7 self 1");
    FASE(GPA_ZonaAt(4, &s) == GPA_OK && strcmp(s.nombre, "Geom") == 0 &&
         s.selfMs == 4.0, "Geom self = 4");

    /* top-10: por self desc -> Geom 4, Juego 4, Fisica 3, Sombras 2, Dibujo 1
     * empate exacto Geom(4.0)/Juego(4.0): nombre asc -> Geom antes */
    GPA_ZonaStat top[GPA_TOP]; uint32_t ntop = 0;
    FASE(GPA_Top10(top, &ntop) == GPA_OK && ntop == 5, "top10 de 5");
    FASE(strcmp(top[0].nombre, "Geom") == 0, "top[0] = Geom (self 4)");
    FASE(strcmp(top[1].nombre, "Juego") == 0, "top[1] = Juego (self 4)");
    FASE(strcmp(top[2].nombre, "Fisica") == 0 &&
         strcmp(top[3].nombre, "Sombras") == 0 &&
         strcmp(top[4].nombre, "Dibujo") == 0,
         "resto: Fisica 3, Sombras 2, Dibujo 1");

    /* frame 2: presupuesto en exceso */
    double tics2[] = { 0, 20 };
    reloj_reset(tics2, 2);
    GPA_FrameBegin();
    GPA_ZonaBegin("Juego", 15.0);
    GPA_ZonaEnd();
    GPA_FrameEnd();
    FASE(GPA_ZonaAt(0, &s) == GPA_OK && s.exceso, "Juego EXCESO (20 > 15)");

    /* reporte determinista */
    char buf[1024]; size_t usados = 0;
    FASE(GPA_Reporte(buf, sizeof buf, &usados) == GPA_OK && usados > 0,
         "reporte textual");
    FASE(strstr(buf, "PERF: 1 zonas") == buf, "reporte: encabezado PERF");
    FASE(strstr(buf, "EXCESO") != 0, "reporte: marca EXCESO");
    printf("%s", buf);

    GPA_Shutdown();
    printf("demo_gprofile: %d/%d fases OK -> EXIT %d\n",
           fases_ok, fases_total, fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
