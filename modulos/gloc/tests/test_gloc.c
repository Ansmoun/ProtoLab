/* test_gloc.c — ORÁCULO del módulo gloc. */
#include "gloc.h"

#include <stdio.h>
#include <string.h>

static int checks = 0, fails = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        checks++;                                                         \
        if (!(cond)) {                                                    \
            fails++;                                                      \
            printf("FAIL ln %d: %s\n", __LINE__, #cond);                  \
        }                                                                 \
    } while (0)

static const char* ES =
    "# español\n"
    "menu.start = Comenzar\n"
    "menu.exit = Salir\n"
    "hud.vida = Vida: %d\n"
    "multiline = linea1\\nlinea2\n"
    "\n"
    "   ; comentario de punto y coma\n"
    "sin_separador\n"
    "  espacios   =    valor recortado   \n"
    "dup = primera\n"
    "dup = segunda\n";

static const char* EN =
    "# english\n"
    "menu.start = Start\n"
    "menu.exit = Quit\n"
    "menu.options = Options\n";

static void test_carga_y_consulta(void)
{
    GLCWorld* w = GLC_New(NULL);
    CHECK(w != NULL);

    CHECK(GLC_LoadLanguage(w, "es", ES) == 7); /* 7 pares válidos           */
    CHECK(GLC_HasLanguage(w, "es"));
    CHECK(!GLC_HasLanguage(w, "en"));
    CHECK(strcmp(GLC_Language(w), "es") == 0); /* primer idioma = activo   */

    CHECK(strcmp(GLC_Text(w, "menu.start"), "Comenzar") == 0);
    CHECK(strcmp(GLC_Text(w, "hud.vida"), "Vida: %d") == 0);
    CHECK(strcmp(GLC_Text(w, "multiline"), "linea1\nlinea2") == 0);
    CHECK(strcmp(GLC_Text(w, "espacios"), "valor recortado") == 0);
    CHECK(strcmp(GLC_Text(w, "dup"), "segunda") == 0); /* última gana       */

    GLCStats st;
    GLC_GetStats(w, &st);
    CHECK(st.ignoredLines == 1); /* solo "sin_separador": sin '='              */
    CHECK(st.entries == 6); /* claves DISTINCTAS (dup cuenta una)       */

    /* clave ausente: devuelve la clave misma */
    CHECK(strcmp(GLC_Text(w, "no.existe"), "no.existe") == 0);

    GLC_Free(w);
}

static void test_idiomas_y_fallback(void)
{
    GLCWorld* w = GLC_New(NULL);
    CHECK(GLC_LoadLanguage(w, "es", ES) == 7);
    CHECK(GLC_LoadLanguage(w, "en", EN) == 3);

    CHECK(GLC_SetLanguage(w, "en"));
    CHECK(strcmp(GLC_Text(w, "menu.start"), "Start") == 0);
    CHECK(strcmp(GLC_Text(w, "hud.vida"), "hud.vida") == 0); /* sin fallback aún */

    CHECK(GLC_SetFallbackLanguage(w, "es"));
    CHECK(strcmp(GLC_FallbackLanguage(w), "es") == 0);
    CHECK(strcmp(GLC_Text(w, "hud.vida"), "Vida: %d") == 0); /* cae a es      */
    CHECK(strcmp(GLC_Text(w, "menu.options"), "Options") == 0);

    GLCStats st;
    GLC_GetStats(w, &st);
    CHECK(st.misses == 1); /* hud.vida antes del fallback                     */
    CHECK(strcmp(GLC_Text(w, "nadie.la.tiene"), "nadie.la.tiene") == 0);
    GLC_GetStats(w, &st);
    CHECK(st.misses == 2);

    /* TextOf: consulta directa a un idioma sin cambiar el activo */
    CHECK(strcmp(GLC_TextOf(w, "es", "menu.start"), "Comenzar") == 0);
    CHECK(strcmp(GLC_Language(w), "en") == 0);
    CHECK(strcmp(GLC_TextOf(w, "fr", "menu.start"), "menu.start") == 0);

    /* set de idioma inexistente: falso, activo intacto */
    CHECK(!GLC_SetLanguage(w, "fr"));
    CHECK(strcmp(GLC_Language(w), "en") == 0);

    GLC_Free(w);
}

static void test_ids_estables(void)
{
    GLCWorld* w = GLC_New(NULL);
    GLC_LoadLanguage(w, "es", ES);
    GLC_LoadLanguage(w, "en", EN);

    uint32_t idStart = GLC_Intern(w, "menu.start");
    uint32_t idVida = GLC_Intern(w, "hud.vida");
    CHECK(idStart != idVida && idStart != GLC_Intern(w, "menu.exit"));
    CHECK(GLC_Intern(w, "menu.start") == idStart); /* idempotente            */
    CHECK(strcmp(GLC_KeyById(w, idStart), "menu.start") == 0);
    CHECK(GLC_KeyById(w, 99999) == NULL);

    CHECK(GLC_SetFallbackLanguage(w, "es"));
    CHECK(GLC_SetLanguage(w, "en"));
    CHECK(strcmp(GLC_TextById(w, idStart), "Start") == 0);

    /* RECARGA EN CALIENTE: mismo idioma, mismos ids, textos nuevos         */
    GLC_LoadLanguage(w, "en", "menu.start = START NOW\nmenu.exit = EXIT\nmenu.options = Options\n");
    GLCStats st;
    GLC_GetStats(w, &st);
    CHECK(st.reloads == 1);
    CHECK(GLC_Intern(w, "menu.start") == idStart); /* ids intactos           */
    CHECK(strcmp(GLC_TextById(w, idStart), "START NOW") == 0);
    CHECK(strcmp(GLC_TextById(w, idVida), "Vida: %d") == 0); /* fallback es  */
    CHECK(strcmp(GLC_TextById(w, GLC_Intern(w, "multiline")), "linea1\nlinea2") == 0); /* es por fallback */

    /* clave nueva durante la recarga: id fresco y texto accesible          */
    uint32_t idNew = GLC_Intern(w, "menu.options");
    CHECK(strcmp(GLC_TextById(w, idNew), "Options") == 0);

    GLC_Free(w);
}

static void test_limites_y_defensiva(void)
{
    GLCConfig cfg = {0};
    cfg.maxLanguages = 2;
    cfg.maxKeys = 8;
    GLCWorld* w = GLC_New(&cfg);

    CHECK(GLC_LoadLanguage(w, "a", "k1=v1\nk2=v2\n") == 2);
    CHECK(GLC_LoadLanguage(w, "b", "k1=v1b\n") == 1);
    CHECK(GLC_LoadLanguage(w, "c", "k=v\n") == -1); /* no cabe               */

    /* más claves que maxKeys: las de más se ignoran sin colgar             */
    const char* grande = "k1=a\nk2=b\nk3=c\nk4=d\nk5=e\nk6=f\nk7=g\nk8=h\nk9=i\n";
    CHECK(GLC_SetLanguage(w, "b"));
    CHECK(GLC_LoadLanguage(w, "b", grande) == 8);
    CHECK(strcmp(GLC_Text(w, "k9"), "k9") == 0);
    CHECK(strcmp(GLC_Text(w, "k8"), "h") == 0);

    /* línea kilométrica: ignorada, no desborda */
    char larga[3000];
    memset(larga, 'x', sizeof(larga) - 1);
    larga[0] = 'k';
    larga[1] = '=';
    larga[sizeof(larga) - 1] = '\0';
    CHECK(GLC_LoadLanguage(w, "b", larga) == 0);

    /* defensiva: NULLs y vacíos */
    CHECK(GLC_LoadLanguage(w, NULL, "a=b\n") == -1);
    CHECK(GLC_LoadLanguage(w, "b", NULL) == -1);
    CHECK(GLC_LoadLanguage(w, "", "a=b\n") == -1);
    CHECK(strcmp(GLC_Text(w, NULL), "") == 0);
    CHECK(strcmp(GLC_Text(w, ""), "") == 0);
    CHECK(!GLC_SetLanguage(w, NULL));
    CHECK(!GLC_HasLanguage(w, NULL));
    CHECK(GLC_Language(NULL) == NULL);
    CHECK(GLC_Intern(w, "") == 0xFFFFFFFFu);
    CHECK(GLC_Intern(NULL, "x") == 0xFFFFFFFFu);

    /* unload: el idioma descargado deja de existir */
    CHECK(GLC_SetFallbackLanguage(w, "a"));
    CHECK(GLC_UnloadLanguage(w, "b"));
    CHECK(!GLC_HasLanguage(w, "b"));
    CHECK(GLC_Language(w) == NULL); /* b era el activo: se invalida           */
    CHECK(strcmp(GLC_FallbackLanguage(w), "a") == 0); /* a sigue de fallback  */
    CHECK(strcmp(GLC_Text(w, "k1"), "k1") == 0); /* sin activo: clave misma    */
    CHECK(!GLC_UnloadLanguage(w, "zzz"));

    /* recargar tras unload NO cuenta como recarga en caliente (idioma nuevo) */
    CHECK(GLC_LoadLanguage(w, "b", "k1=uno\n") == 1);
    GLCStats st;
    GLC_GetStats(w, &st);
    CHECK(st.reloads == 2); /* grande + larga (vacía), ambas recargas de "b"  */

    GLC_Free(w);
}

typedef struct Foto {
    uint32_t idStart, idVida, keys, reloads, misses;
} Foto;

static void escenario(GLCWorld* w, Foto* f)
{
    GLC_LoadLanguage(w, "es", ES);
    GLC_LoadLanguage(w, "en", EN);
    GLC_SetLanguage(w, "en");
    GLC_SetFallbackLanguage(w, "es");
    f->idStart = GLC_Intern(w, "menu.start");
    f->idVida = GLC_Intern(w, "hud.vida");
    GLC_Text(w, "menu.start");
    GLC_Text(w, "hud.vida");
    GLC_Text(w, "fantasma");
    GLC_LoadLanguage(w, "en", "menu.start = START\n");
    f->keys = GLC_Intern(w, "multiline");
    GLCStats st;
    GLC_GetStats(w, &st);
    f->reloads = st.reloads;
    f->misses = st.misses;
}

static void test_determinismo(void)
{
    GLCWorld* a = GLC_New(NULL);
    GLCWorld* b = GLC_New(NULL);
    Foto fa, fb;
    escenario(a, &fa);
    escenario(b, &fb);
    CHECK(memcmp(&fa, &fb, sizeof(Foto)) == 0);
    CHECK(strcmp(GLC_Text(a, "menu.start"), GLC_Text(b, "menu.start")) == 0);
    CHECK(strcmp(GLC_Text(a, "hud.vida"), GLC_Text(b, "hud.vida")) == 0);
    GLC_Free(a);
    GLC_Free(b);
}

static void test_formato(void)
{
    GLCWorld* w = GLC_New(NULL);
    CHECK(w != NULL);
    CHECK(GLC_LoadLanguage(w, "es",
          "fmt.vida = Vida: {0} de {1}\n"
          "fmt.lit = {{0}} literal\n"
          "fmt.vacio = sin tokens\n") == 3);
    CHECK(GLC_LoadLanguage(w, "en", "fmt.solo_en = only {0} here\n") == 1);
    CHECK(GLC_SetLanguage(w, "es"));
    CHECK(GLC_SetFallbackLanguage(w, "en"));

    char out[128];
    const char* a1[] = { "80", "100" };
    CHECK(GLC_Format(w, "fmt.vida", out, sizeof out, a1, 2) == 15);
    CHECK(strcmp(out, "Vida: 80 de 100") == 0);
    CHECK(GLC_Format(w, "fmt.vida", out, sizeof out, a1, 1) == 15);
    CHECK(strcmp(out, "Vida: 80 de {1}") == 0);
    CHECK(GLC_Format(w, "fmt.lit", out, sizeof out, a1, 2) == 11);
    CHECK(strcmp(out, "{0} literal") == 0);
    const char* vacio[] = { NULL };
    CHECK(GLC_Format(w, "fmt.vida", out, sizeof out, vacio, 1) == 16);
    CHECK(strcmp(out, "Vida: {0} de {1}") == 0);
    CHECK(GLC_Format(w, "fmt.solo_en", out, sizeof out, a1, 1) == 12);
    CHECK(strcmp(out, "only 80 here") == 0);
    CHECK(GLC_Format(w, "fmt.vacio", out, sizeof out, NULL, 0) == 10);
    CHECK(strcmp(out, "sin tokens") == 0);
    CHECK(GLC_Format(w, "no.existe", out, sizeof out, a1, 1) == 9);
    CHECK(strcmp(out, "no.existe") == 0);
    char chico[6];
    int rc = GLC_Format(w, "fmt.vida", chico, sizeof chico, a1, 2);
    CHECK(rc == 5 && strcmp(chico, "Vida:") == 0);
    CHECK(GLC_LoadLanguage(w, "es",
          "fmt.vida = Vida: {0} de {1}\n"
          "fmt.lit = {{0}} literal\n"
          "fmt.vacio = sin tokens\n"
          "fmt.esc = {{0}} y }} final\n") == 4);
    CHECK(GLC_Format(w, "fmt.esc", out, sizeof out, NULL, 0) == 13);
    CHECK(strcmp(out, "{0} y } final") == 0);
    CHECK(GLC_Format(w, "fmt.vida", NULL, sizeof out, a1, 2) == -1);
    CHECK(GLC_Format(w, "fmt.vida", out, 0, a1, 2) == -1);
    CHECK(GLC_Format(w, "fmt.vida", out, sizeof out, a1, -1) == -1);
    GLC_Free(w);
}

static void test_formato_por_id(void)
{
    GLCWorld* w = GLC_New(NULL);
    CHECK(w != NULL);
    CHECK(GLC_LoadLanguage(w, "es", "fmt.vida = Vida: {0} de {1}\n") == 1);
    CHECK(GLC_SetLanguage(w, "es"));

    char out[128];
    const char* a1[] = { "80", "100" };
    uint32_t id = GLC_Intern(w, "fmt.vida");
    CHECK(GLC_FormatById(w, id, out, sizeof out, a1, 2) == 15);
    CHECK(strcmp(out, "Vida: 80 de 100") == 0);

    /* equivalencia exacta con GLC_Format por clave                        */
    char out2[128];
    GLC_Format(w, "fmt.vida", out2, sizeof out2, a1, 2);
    CHECK(strcmp(out, out2) == 0);

    /* recarga en caliente: el id sigue válido y formatea el texto NUEVO   */
    CHECK(GLC_LoadLanguage(w, "es", "fmt.vida = HP {0}/{1}\n") == 1);
    CHECK(GLC_FormatById(w, id, out, sizeof out, a1, 2) == 9);
    CHECK(strcmp(out, "HP 80/100") == 0);

    /* id inexistente y defensiva                                          */
    CHECK(GLC_FormatById(w, 99999, out, sizeof out, a1, 2) == -1);
    CHECK(GLC_FormatById(w, id, NULL, sizeof out, a1, 2) == -1);
    CHECK(GLC_FormatById(w, id, out, 0, a1, 2) == -1);
    CHECK(GLC_FormatById(w, id, out, sizeof out, a1, -1) == -1);
    CHECK(GLC_FormatById(NULL, id, out, sizeof out, a1, 2) == -1);

    GLC_Free(w);
}

int main(void)
{
    test_carga_y_consulta();
    test_idiomas_y_fallback();
    test_ids_estables();
    test_limites_y_defensiva();
    test_determinismo();
    test_formato();
    test_formato_por_id();

    printf("gloc oráculo: %d checks, %d fallos\n", checks, fails);
    return (fails == 0) ? 0 : 1;
}
