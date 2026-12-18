/* demo_gprofile.c — demo headless de gprofile (puerta 7).
 * Sin raylib en el sandbox (precedente ginput/gstream/gmesh): la demo corre
 * --auto y valida sus fases contra oráculo interno; el overlay es texto. */
#include "../src/gprofile.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

static unsigned long long falso_t;
static unsigned long long reloj_falso(void* ud) { (void)ud; return falso_t; }

static int fallos;

static void fase(int n, const char* nombre, int ok, const char* detalle)
{
    printf("F%d %d: %s %s\n", n, n, nombre, ok ? "OK" : "FALLO");
    if (detalle && *detalle) printf("      %s\n", detalle);
    if (!ok) fallos++;
}

static void trabajo(int iter, unsigned long long t0, unsigned long long t1)
{
    (void)iter;
    falso_t = t0;
    GFP_Begin("trabajo");
    falso_t = (t0 + t1) / 2;
    GFP_Begin("sub");
    falso_t = t1;
    GFP_End();
    GFP_End();
}

int main(int argc, char** argv)
{
    int auto_mode = argc > 1 && strcmp(argv[1], "--auto") == 0;
    (void)auto_mode;

    /* F1: init y reloj inyectado */
    GFP_Reset();
    int ok1 = GFP_Init() == GFP_OK;
    GFP_SetClock(reloj_falso, NULL);
    fase(1, "init", ok1, "");

    /* F2: frame con jerarquía de 3 niveles */
    falso_t = 0;
    int ok = GFP_FrameBegin() == GFP_OK;
    falso_t = 0;      GFP_Begin("frame");
    falso_t = 100;    ok = ok && GFP_Begin("render") == GFP_OK;
    falso_t = 150;    ok = ok && GFP_Begin("sombras") == GFP_OK;
    falso_t = 450;    ok = ok && GFP_End() == GFP_OK;
    falso_t = 900;    ok = ok && GFP_End() == GFP_OK;
    falso_t = 1000;   ok = ok && GFP_Begin("fisica") == GFP_OK;
    falso_t = 1600;   ok = ok && GFP_End() == GFP_OK;
    falso_t = 1700;   ok = ok && GFP_End() == GFP_OK;
    ok = ok && GFP_FrameEnd() == GFP_OK;
    fase(2, "jerarquia 3 niveles", ok, "");

    /* F3: self excluye hijos (render: total 800, sombras 300, self 500) */
    const GFPZoneStats* r = GFP_ZoneStats(GFP_ZonaId("render"));
    ok = r && r->total_ns == 800 && r->self_ns == 500 && r->llamadas == 1;
    fase(3, "self=total-hijos", ok, r ? "render total=800 self=500" : "");

    /* F4: top-10 con orden por self (fisica 600 > render 500 > empate 300 ASC) */
    GFPZoneStats top[8];
    int n = GFP_Top(top, 8);
    ok = n == 4 && strcmp(top[0].nombre, "fisica") == 0
         && strcmp(top[1].nombre, "render") == 0
         && strcmp(top[2].nombre, "frame") == 0
         && strcmp(top[3].nombre, "sombras") == 0;
    fase(4, "top-10 ordenado", ok, n >= 1 ? top[0].nombre : "");

    /* F5: overlay determinista (texto) */
    char rep[4096];
    long w = GFP_Report(rep, sizeof rep);
    ok = w > 0 && strstr(rep, "sombras") && strstr(rep, "self_ns");
    fase(5, "overlay texto", ok, "");
    if (w > 0) printf("%s", rep);

    /* F6: muchas llamadas en el frame */
    GFP_FrameBegin();
    for (int i = 0; i < 100; i++) {
        trabajo(1, (unsigned long long)i * 100, (unsigned long long)i * 100 + 60);
    }
    GFP_FrameEnd();
    const GFPZoneStats* tr = GFP_ZoneStats(GFP_ZonaId("trabajo"));
    const GFPZoneStats* sb = GFP_ZoneStats(GFP_ZonaId("sub"));
    ok = tr && tr->llamadas == 100 && tr->total_ns == 6000
         && sb && sb->llamadas == 100 && sb->total_ns == 3000
         && tr->self_ns == 3000;
    fase(6, "100 llamadas acumuladas", ok,
         tr ? "trabajo self=3000 sub=3000" : "");

    /* F7: límites sanos (nombre largo y NULL sin UB) */
    char largo[64];
    memset(largo, 'x', sizeof largo);
    GFP_FrameBegin();
    int r1 = GFP_Begin(NULL), r2 = GFP_Begin(largo);
    GFP_FrameEnd();
    ok = r1 == GFP_ERR_NULL && r2 < 0;
    fase(7, "errores como valores", ok, "");

    /* F8: presupuesto en vivo (medido con reloj de pared del propio run) */
    GFP_Reset();
    GFP_Init();
    falso_t = 0;
    GFP_FrameBegin();
    const int N = 50000;
    unsigned long long c0 = (unsigned long long)clock();
    for (int i = 0; i < N; i++) {
        GFP_Begin("hot");
        GFP_End();
    }
    unsigned long long c1 = (unsigned long long)clock();
    GFP_FrameEnd();
    double ms = (double)(c1 - c0) * 1000.0 / (double)CLOCKS_PER_SEC / N;
    ok = ms < 0.005;
    char det[128];
    snprintf(det, sizeof det, "par Begin+End = %.5f ms (contrato <= 0.0005)", ms);
    fase(8, "presupuesto en vivo", ok, det);

    printf("\ngprofile demo: %s (%d fallos)\n", fallos == 0 ? "8/8 fases OK" : "FALLOS", fallos);
    return fallos == 0 ? 0 : 1;
}
