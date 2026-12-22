/* ginput — receta multijugador declarada en README: "un snapshot global
 * (perfiles de bindings ya existen para montar N jugadores)". SOLO API
 * pública: dos jugadores = dos espacios de acción (prefijo P1_/P2_)
 * atados a fuentes distintas, más intercambio de perfil serializado. */
#include "ginput.h"

#include <stdio.h>
#include <string.h>

static int g_total, g_fallan;

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static void frame(void) { GI_Update(); }

int main(void) {
    printf("== ginput — receta multijugador (2 jugadores, snapshot global) ==\n\n");

    GIConfig cfg = {0};
    CHECK(GI_Init(&cfg) == GIN_OK);

    /* fuentes físicas: teclado P1 y mando P2 */
    int kb = GI_AddSource("teclado", 8, 2);
    int pad = GI_AddSource("mando", 16, 4);
    CHECK(kb >= 0 && pad >= 0);

    /* espacios de acción por jugador (la convención del proyecto) */
    int p1_salto = GI_AddAction("P1_salto");
    int p1_x = GI_AddAction("P1_x");
    int p1_fuego = GI_AddAction("P1_fuego");
    int p2_salto = GI_AddAction("P2_salto");
    int p2_x = GI_AddAction("P2_x");
    int p2_fuego = GI_AddAction("P2_fuego");
    CHECK(p1_salto >= 0 && p1_x >= 0 && p1_fuego >= 0);
    CHECK(p2_salto >= 0 && p2_x >= 0 && p2_fuego >= 0);
    CHECK(GI_Bind(p1_salto, kb, 0, false) == GIN_OK);
    CHECK(GI_Bind(p1_x, kb, 0, true) == GIN_OK);
    CHECK(GI_Bind(p1_fuego, kb, 1, false) == GIN_OK);
    CHECK(GI_Bind(p2_salto, pad, 0, false) == GIN_OK);
    CHECK(GI_Bind(p2_x, pad, 0, true) == GIN_OK);
    CHECK(GI_Bind(p2_fuego, kb, 2, false) == GIN_OK); /* COMPARTEN teclado */

    /* 1. independencia: cada señal solo levanta SU acción */
    GI_SetButton(kb, 0, true);
    frame();
    CHECK(GI_Down("P1_salto") && !GI_Down("P2_salto"));
    GI_SetButton(kb, 0, false);
    GI_SetButton(pad, 0, true);
    frame();
    CHECK(GI_Down("P2_salto") && !GI_Down("P1_salto"));
    GI_SetButton(pad, 0, false);

    /* 2. ejes cruzados: P1 con teclado, P2 con mando, a la vez.
     * Contrato del snapshot: el valor de acción es 0..1 (dead zone 0.12
     * escalada; el signo negativo del eje NO llega a la acción) */
    GI_SetAxis(kb, 0, 0.7f);
    GI_SetAxis(pad, 0, 0.8f);
    frame();
    CHECK(GI_Value("P1_x") > 0.6f && GI_Value("P1_x") < 0.7f); /* (0.7-0.12)/0.88 */
    CHECK(GI_Value("P2_x") > 0.7f && GI_Value("P2_x") < 0.85f);
    CHECK(GI_RawValue("P1_x") > 0.6f && GI_RawValue("P1_x") < 0.7f);
    GI_SetAxis(kb, 0, 0);
    GI_SetAxis(pad, 0, 0);
    frame();
    CHECK(GI_Value("P1_x") == 0.0f && GI_Value("P2_x") == 0.0f);

    /* 2b. eje negativo: la acción vale 0 (el proyecto usa el signo vía
     * RawValue o su propia capa), y no contamina al otro jugador */
    GI_SetAxis(pad, 0, -0.8f);
    frame();
    CHECK(GI_Value("P2_x") == 0.0f);
    CHECK(GI_Value("P1_x") == 0.0f);
    GI_SetAxis(pad, 0, 0);

    /* 3. misma fuente física, dos jugadores: botones distintos, sin veto */
    GI_SetButton(kb, 1, true);
    GI_SetButton(kb, 2, true);
    frame();
    CHECK(GI_Down("P1_fuego") && GI_Down("P2_fuego"));
    GI_SetButton(kb, 1, false);
    GI_SetButton(kb, 2, false);
    frame();
    CHECK(!GI_Down("P1_fuego") && !GI_Down("P2_fuego"));

    /* 4. intercambio de perfil: serializar TODO, vaciar, recargar: idéntico */
    uint8_t buf[512];
    uint32_t n = GI_SerializeBindings(buf, sizeof buf);
    CHECK(n > 0 && n < sizeof buf);
    GI_UnbindAll(p1_salto);
    GI_UnbindAll(p1_x);
    GI_UnbindAll(p1_fuego);
    GI_UnbindAll(p2_salto);
    GI_UnbindAll(p2_x);
    GI_UnbindAll(p2_fuego);
    frame();
    CHECK(!GI_Down("P1_salto") && !GI_Down("P2_salto"));
    CHECK(GI_LoadBindings(buf, n) == GIN_OK);
    GI_SetButton(kb, 0, true);
    GI_SetAxis(pad, 0, 0.8f);
    frame();
    CHECK(GI_Down("P1_salto"));          /* el perfil volvió intacto */
    CHECK(GI_Value("P2_x") > 0.7f);      /* y P2 también */
    GI_SetButton(kb, 0, false);

    /* 5. perfiles degenerados, deterministas: cabecera corta rechaza;
     * count=0 es un perfil VACÍO legítimo que deja todo muerto */
    uint8_t corto[2] = {1, 2};
    CHECK(GI_LoadBindings(corto, 2) == GIN_ERR_DATA);
    uint8_t vacio[4] = {0, 0, 0, 0};
    CHECK(GI_LoadBindings(vacio, 4) == GIN_OK);
    GI_SetButton(pad, 0, true);
    frame();
    CHECK(!GI_Down("P2_salto")); /* perfil vacío: nada vivo */
    GI_SetButton(pad, 0, false);
    CHECK(GI_LoadBindings(buf, n) == GIN_OK); /* el perfil completo vuelve */
    GI_SetButton(pad, 0, true);
    frame();
    CHECK(GI_Down("P2_salto"));
    GI_SetButton(pad, 0, false);

    GI_Shutdown();
    printf("\nmultijugador (ginput): %d pasan, %d fallan\n",
           g_total - g_fallan, g_fallan);
    return g_fallan ? 1 : 0;
}
