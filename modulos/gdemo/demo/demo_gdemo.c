/* demo_gdemo.c — demo headless de gdemo (F2 #10): fases EXIT 0.
 * Tres escenas compuestas (física, render, audio simuladas con LCG),
 * corridas con auto y shot; perfil headless con reloj falso visible.
 */
#include "../src/gdemo.h"
#include "gprofile.h"
#include <stdio.h>
#include <string.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

typedef struct { uint32_t estado, avances; } Est;

static void iniciar(void* ud) { Est* e = ud; e->estado = 777; e->avances = 0; }
static void avanzar(uint32_t f, void* ud)
{
    Est* e = ud;
    e->estado = e->estado * 1664525u + 1013904223u + f;
    ++e->avances;
}
static uint32_t huella(void* ud)
{
    Est* e = ud;
    return e->estado ^ (e->avances * 2654435761u);
}

static double g_tics[512];
static uint32_t g_nt, g_it;
static double reloj(void* ud)
{
    (void)ud;
    if (g_it >= g_nt) return g_tics[g_nt - 1];
    return g_tics[g_it++];
}

int main(void)
{
    FASE(GDM_ResultStr(GDM_OK)[0] == 'O', "result str");

    Est ef, er, ea;
    GDM_Init();
    FASE(GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 300,
        .iniciar = iniciar, .avanzar = avanzar, .huella = huella, .ud = &ef})
        == GDM_OK, "registrar fisica (300 frames)");
    FASE(GDM_Registrar(&(GDM_Escena){.nombre = "render", .frames = 200,
        .iniciar = iniciar, .avanzar = avanzar, .huella = huella, .ud = &er})
        == GDM_OK, "registrar render (200 frames)");
    FASE(GDM_Registrar(&(GDM_Escena){.nombre = "audio", .frames = 100,
        .iniciar = iniciar, .avanzar = avanzar, .huella = huella, .ud = &ea})
        == GDM_OK, "registrar audio (100 frames)");
    FASE(GDM_Count() == 3, "3 escenas registradas");

    char r1[512], r2[512]; size_t u = 0;
    FASE(GDM_Auto(r1, sizeof r1, &u) == GDM_OK, "--auto corrida 1");
    FASE(GDM_Auto(r2, sizeof r2, &u) == GDM_OK, "--auto corrida 2");
    FASE(strcmp(r1, r2) == 0, "auto bit-exacto entre corridas (H2)");
    printf("%s", r1);

    char s[128];
    FASE(GDM_Shot("render", 50, s, sizeof s, &u) == GDM_OK, "--shot render 50");
    printf("%s", s);
    FASE(GDM_Shot("fisica", 301, s, sizeof s, &u) == GDM_ERR_ESTADO,
         "shot > frames = ESTADO (honesto)");

    /* perfil headless con reloj falso */
    GPA_Init();
    GPA_SetReloj(reloj, 0);
    g_nt = 128; g_it = 0;
    for (uint32_t i = 0; i < g_nt; ++i) g_tics[i] = (double)i * 0.016;
    GDM_Perfil(1);
    FASE(GDM_Auto(r2, sizeof r2, &u) == GDM_OK, "auto perfilado");
    GPA_FrameEnd();
    GPA_ZonaStat zs;
    GPA_ZonaAt(1, &zs);
    FASE(zs.hits == 300, "perfil: fisica hits = 300");
    FASE(strcmp(r1, r2) == 0, "reporte idéntico con perfil (determinismo)");

    GDM_Shutdown();
    GPA_Shutdown();
    printf("demo_gdemo: %d/%d fases OK -> EXIT %d\n",
           fases_ok, fases_total, fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
