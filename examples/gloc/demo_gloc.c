/* demo_gloc.c — demo de 7 fases del módulo gloc (sin ventana).
 * Sale 0 solo si TODAS las fases pasan. */
#include "gloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

static const char* ES =
    "# tablas del juego (es)\n"
    "menu.start = Comenzar\n"
    "menu.exit = Salir\n"
    "dialogo.hola = ¡Hola, peregrino!\n"
    "hud.vida = Vida: %d/%d\n"
    "hud.linea = arriba\\nabajo\n";

static const char* EN =
    "# game tables (en)\n"
    "menu.start = Start\n"
    "menu.exit = Quit\n"
    "dialogo.hola = Hello, pilgrim!\n";

static const char* EN_V2 =
    "menu.start = START\n"
    "menu.exit = QUIT\n"
    "dialogo.hola = Hello there!\n"
    "menu.options = Options\n";

int main(void)
{
    /* F1: carga y consulta por clave */
    {
        INICIO(1);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "es", ES);
        GLC_LoadLanguage(w, "en", EN);
        bool ok = strcmp(GLC_Text(w, "menu.start"), "Comenzar") == 0
               && strcmp(GLC_Text(w, "hud.vida"), "Vida: %d/%d") == 0;
        OK(ok);
        GLC_Free(w);
    }

    /* F2: cambio de idioma en vivo (el consumidor no toca nada) */
    {
        INICIO(2);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "es", ES);
        GLC_LoadLanguage(w, "en", EN);
        const char* previo = NULL;
        bool ok = true;
        for (int frame = 0; frame < 6; frame++) {
            if (frame == 3)
                GLC_SetLanguage(w, "en");
            const char* t = GLC_Text(w, "dialogo.hola");
            if (previo && frame == 3)
                ok = ok && strcmp(previo, t) != 0; /* cambió en el frame 3 */
            previo = t;
        }
        ok = ok && strcmp(previo, "Hello, pilgrim!") == 0;
        OK(ok);
        GLC_Free(w);
    }

    /* F3: fallback en cadena */
    {
        INICIO(3);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "es", ES);
        GLC_LoadLanguage(w, "en", EN);
        GLC_SetLanguage(w, "en");
        GLC_SetFallbackLanguage(w, "es");
        bool ok = strcmp(GLC_Text(w, "hud.vida"), "Vida: %d/%d") == 0
               && strcmp(GLC_Text(w, "menu.start"), "Start") == 0
               && strcmp(GLC_Text(w, "fantasma"), "fantasma") == 0;
        OK(ok);
        GLC_Free(w);
    }

    /* F4: recarga en caliente — ids estables, textos nuevos */
    {
        INICIO(4);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "en", EN);
        uint32_t id = GLC_Intern(w, "menu.start");
        GLC_SetLanguage(w, "en");
        GLC_LoadLanguage(w, "en", EN_V2); /* el editor dispara la recarga */
        bool ok = GLC_Intern(w, "menu.start") == id
               && strcmp(GLC_TextById(w, id), "START") == 0
               && strcmp(GLC_Text(w, "menu.options"), "Options") == 0;
        GLCStats st;
        GLC_GetStats(w, &st);
        ok = ok && st.reloads == 1;
        OK(ok);
        GLC_Free(w);
    }

    /* F5: ids internados + clave por id */
    {
        INICIO(5);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "es", ES);
        uint32_t a = GLC_Intern(w, "menu.exit");
        uint32_t b = GLC_Intern(w, "menu.exit");
        bool ok = a == b && strcmp(GLC_KeyById(w, a), "menu.exit") == 0;
        OK(ok);
        GLC_Free(w);
    }

    /* F6: defensiva — entrada basura, límites, NULLs */
    {
        INICIO(6);
        GLCWorld* w = GLC_New(NULL);
        const char* basura = "esto no es una tabla\n###\n\nx=y\n";
        bool ok = GLC_LoadLanguage(w, "x", basura) == 1;
        ok = ok && strcmp(GLC_Text(w, "x"), "y") == 0
           && strcmp(GLC_Text(w, "esto no es una tabla"),
                     "esto no es una tabla") == 0
           && strcmp(GLC_Text(w, NULL), "") == 0
           && !GLC_SetLanguage(w, "nope");
        OK(ok);
        GLC_Free(w);
    }

    /* F7: coste — 512 claves, 100k consultas y una recarga completa */
    {
        INICIO(7);
        GLCWorld* w = GLC_New(NULL);
        char* tabla = (char*)malloc(64u * 1024u);
        size_t off = 0;
        for (int i = 0; i < 512; i++)
            off += (size_t)sprintf(tabla + off, "clave.%d = texto numero %d\n",
                                   i, i);
        GLC_LoadLanguage(w, "es", tabla);
        clock_t t0 = clock();
        uint32_t suma = 0;
        for (int i = 0; i < 100000; i++)
            suma += (uint32_t)strlen(GLC_Text(w, "clave.137"));
        double ms = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        t0 = clock();
        GLC_LoadLanguage(w, "es", tabla); /* recarga completa en caliente  */
        double msRecarga = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        bool ok = suma > 0 && ms < 100.0 && msRecarga < 10.0;
        printf("(100k consultas %.1f ms, recarga %.2f ms) ", ms, msRecarga);
        OK(ok);
        free(tabla);
        GLC_Free(w);
    }

    /* F8: formato con argumentos posicionales (v0.2) */
    {
        INICIO(8);
        GLCWorld* w = GLC_New(NULL);
        GLC_LoadLanguage(w, "es",
            "fmt.vida = Vida: {0} de {1}\n"
            "fmt.lit = {{0}} literal\n"
            "fmt.solo = solo {{}} llaves\n");
        char out[64];
        const char* args[] = { "80", "100" };
        GLC_Format(w, "fmt.vida", out, sizeof out, args, 2);
        bool ok1 = strcmp(out, "Vida: 80 de 100") == 0;
        GLC_Format(w, "fmt.vida", out, sizeof out, args, 1);
        bool ok2 = strcmp(out, "Vida: 80 de {1}") == 0;
        GLC_Format(w, "fmt.lit", out, sizeof out, args, 2);
        bool ok3 = strcmp(out, "{0} literal") == 0;
        GLC_Format(w, "fmt.solo", out, sizeof out, NULL, 0);
        bool ok4 = strcmp(out, "solo {} llaves") == 0;
        OK(ok1 && ok2 && ok3 && ok4);
        GLC_Free(w);
    }

    printf("\ngloc demo: %d/%d fases OK\n", fases_ok, fases_tot);
    return (fases_ok == fases_tot) ? 0 : 1;
}
