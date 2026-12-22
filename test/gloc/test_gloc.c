/* test_gloc.c — ORÁCULO del módulo gloc (F0: bajo gtest). */
#include "gloc.h"
#include "../../modulos/gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

/* F0: framework de la casa. Cada check se CONTABILIZA; jamás exit(). */
static GTTester* g_t;

#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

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

/* -------- F0: fuzz gtest 20k (modelo exacto) + presupuesto + golden ---- */

#define FZ_NLANG 4
#define FZ_NKEY  8

typedef struct {
    char langName[FZ_NLANG][8];
    /* mapa clave->texto del modelo: [idioma][clave]; NULL = ausente */
    char vals[FZ_NLANG][FZ_NKEY][16];
    int  tiene[FZ_NLANG][FZ_NKEY];
    int  cargado[FZ_NLANG];
    int  activo;      /* índice o -1 */
    int  fallback;    /* índice o -1 */
    uint32_t ids[FZ_NKEY]; /* id del modelo por clave */
    int idSet[FZ_NKEY];    /* la clave ya pasó por Intern */
    int internada[FZ_NKEY]; /* GLC_Text/TextOf/Intern/Load internan */
    char err[256];
    char buf[256];
    char out[128];
} FzCtx;

static FzCtx g_fz;
static GLCWorld* g_w;

static const char* clave(int k, char* dst, size_t cap)
{
    snprintf(dst, cap, "k%d", k);
    return dst;
}

/* texto según la cadena del modelo: activo -> fallback -> NULL */
static const char* modelo_texto(FzCtx* m, int k)
{
    if (m->activo >= 0 && m->tiene[m->activo][k])
        return m->vals[m->activo][k];
    if (m->fallback >= 0 && m->tiene[m->fallback][k])
        return m->vals[m->fallback][k];
    return NULL;
}

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso;
    FzCtx* m = (FzCtx*)ud;
    uint32_t lang = a % FZ_NLANG, k = b % FZ_NKEY;
    char kb[8];
    clave((int)k, kb, sizeof kb);

    switch (a % 5) {
    case 0: { /* LoadLanguage: subconjunto de claves generado por bits */
        m->buf[0] = '\0';
        int esperadas = 0;
        for (int j = 0; j < FZ_NKEY; j++) {
            if ((b >> j) & 1u) {
                char linea[32];
                snprintf(linea, sizeof linea, "k%d = v%u_%d\n", j,
                         (a >> 4) % 1000, j);
                strcat(m->buf, linea);
                esperadas++;
            }
        }
        int rc = GLC_LoadLanguage(g_w, m->langName[lang], m->buf);
        if (!m->cargado[lang] && rc >= 0) m->cargado[lang] = 1;
        if (rc != esperadas) return 1;   /* 1ª carga: pares válidos      */
        for (int j = 0; j < FZ_NKEY; j++) {
            if ((b >> j) & 1u) {
                m->tiene[lang][j] = 1;
                m->internada[j] = 1;     /* la carga internó la clave    */
                snprintf(m->vals[lang][j], 16, "v%u_%d", (a >> 4) % 1000, j);
            } else {
                m->tiene[lang][j] = 0;   /* recarga REEMPLAZA el set     */
            }
        }
        if (m->activo < 0 && rc >= 0) m->activo = (int)lang; /* 1º = activo */
        break;
    }
    case 1: { /* SetLanguage / fallback / estado activo */
        int quiero = (int)((b / FZ_NKEY) % FZ_NLANG);
        if (m->cargado[quiero]) {
            if (!GLC_SetLanguage(g_w, m->langName[quiero])) return 2;
            m->activo = quiero;
        } else {
            if (GLC_SetLanguage(g_w, m->langName[quiero])) return 2;
        }
        const char* act = GLC_Language(g_w);
        if (m->activo < 0) {
            if (act != NULL) return 2;
        } else if (!act || strcmp(act, m->langName[m->activo]) != 0) {
            return 2;
        }
        break;
    }
    case 2: { /* Text: cadena activo -> fallback -> clave misma */
        const char* t = GLC_Text(g_w, kb);
        if (m->activo >= 0) m->internada[k] = 1; /* Text internó */
        const char* mt = modelo_texto(m, (int)k);
        if (mt) {
            if (!t || strcmp(t, mt) != 0) return 3;
        } else {
            if (!t || strcmp(t, kb) != 0) return 3;
        }
        /* TextOf directo al idioma lang (sin cambiar activo) */
        const char* to = GLC_TextOf(g_w, m->langName[lang], kb);
        if (m->cargado[lang]) m->internada[k] = 1; /* TextOf internó */
        if (m->cargado[lang] && m->tiene[lang][k]) {
            if (!to || strcmp(to, m->vals[lang][k]) != 0) return 3;
        }
        const char* act = GLC_Language(g_w);
        if (m->activo >= 0 && (!act ||
            strcmp(act, m->langName[m->activo]) != 0)) return 3;
        break;
    }
    case 3: { /* Intern idempotente + TextById coherente con el modelo
               * (TextById: activo -> fallback -> NULL; Text cae a la
               * clave misma, por eso se compara contra el MODELO) */
        uint32_t id = GLC_Intern(g_w, kb);
        if (id == 0xFFFFFFFFu) return 4;
        m->internada[k] = 1;
        if (!m->idSet[k]) {
            m->ids[k] = id;
            m->idSet[k] = 1;
        } else if (m->ids[k] != id) {
            return 4; /* id estable entre recargas */
        }
        const char* byId = GLC_TextById(g_w, id);
        const char* mt = modelo_texto(m, (int)k);
        if (mt) {
            if (!byId || strcmp(byId, mt) != 0) return 4;
        } else if (byId != NULL) {
            return 4;
        }
        break;
    }
    default: { /* stats contra el modelo */
        GLCStats st;
        GLC_GetStats(g_w, &st);
        int langs = 0;
        for (int i = 0; i < FZ_NLANG; i++)
            if (m->cargado[i]) langs++;
        if (st.languages != (uint32_t)langs) return 5;
        int internadas = 0;
        for (int j = 0; j < FZ_NKEY; j++)
            if (m->internada[j]) internadas++;
        if (st.keys != (uint32_t)internadas) return 5;
        int entries = 0;
        if (m->activo >= 0)
            for (int j = 0; j < FZ_NKEY; j++)
                if (m->tiene[m->activo][j]) entries++;
        if (st.entries != (uint32_t)entries) return 5;
        break;
    }
    }
    return 0;
}

static void test_fuzz_gtest(void)
{
    /* presupuesto duro: lookup GLC_Text */
    char kb[8];
    double t0 = GT_NowMs();
    enum { N = 20000 };
    volatile size_t hundir = 0;
    for (int i = 0; i < N; i++) {
        clave(i % FZ_NKEY, kb, sizeof kb);
        hundir += (size_t)GLC_Text(g_w, kb)[0];
    }
    double msPorConsulta = (GT_NowMs() - t0) / (double)N;
    printf("coste: GLC_Text lookup = %.4f ms (<= 0.02)\n", msPorConsulta);
    (void)hundir;
    GT_Budget(g_t, "GLC_Text lookup", msPorConsulta, 0.02);

    /* fuzz 20k: mundo limpio + modelo limpio */
    memset(&g_fz, 0, sizeof g_fz);
    for (int i = 0; i < FZ_NLANG; i++)
        snprintf(g_fz.langName[i], 8, "L%d", i);
    g_fz.activo = -1;
    g_fz.fallback = -1;
    GLC_Free(g_w);
    g_w = GLC_New(NULL);
    CHECK(g_w != NULL);
    GT_Fuzz(g_t, "gloc", 0x6C0CA7u, 20000u, f_op, &g_fz);

    /* golden byte a byte: digest FNV de los textos finales de k0..k7
     * en los 4 idiomas + ids internados */
    uint64_t digest = 0xcbf29ce484222325ull;
    for (int i = 0; i < FZ_NLANG; i++) {
        for (int j = 0; j < FZ_NKEY; j++) {
            const char* t = GLC_TextOf(g_w, g_fz.langName[i],
                                       clave(j, kb, sizeof kb));
            const char* s = t ? t : "(ausente)";
            for (const char* p = s; *p; p++) {
                digest ^= (uint8_t)*p;
                digest *= 0x100000001b3ull;
            }
        }
    }
    for (int j = 0; j < FZ_NKEY; j++) {
        digest ^= g_fz.ids[j];
        digest *= 0x100000001b3ull;
    }
    GT_Golden(g_t, "../../test/gloc/golden/fuzz_digest_v1.bin", &digest,
              sizeof digest);
    GLC_Free(g_w);
}

int main(void)
{
    g_t = GT_New("gloc oráculo");
    g_w = GLC_New(NULL);

    test_carga_y_consulta();
    test_idiomas_y_fallback();
    test_ids_estables();
    test_limites_y_defensiva();
    test_determinismo();
    test_formato();
    test_formato_por_id();
    test_fuzz_gtest();

    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
