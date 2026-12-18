/* gconsole — núcleo (despachador único; sin raylib, sin malloc) */
#include "gconsole.h"
#include "gconf.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    char         nombre[24];
    GCN_ComandoFn fn;
    void*        ud;
} Comando;

typedef struct {
    char     colapos[GCN_MAX_COLA][GCN_MAX_LINEA];
    uint32_t ncola, icola;              /* FIFO por anillo */

    char     salida[GCN_MAX_SALIDA][GCN_MAX_LINEA];
    uint32_t nsalida, isalida;          /* anillo; 0 = más antigua viva */
    uint32_t descartes_salida;

    char     historial[GCN_MAX_HISTORIAL][GCN_MAX_LINEA];
    uint32_t nhist, ihist;

    Comando  comandos[GCN_MAX_COMANDOS];
    uint32_t ncomandos;

    uint32_t cambios, desconocidos, ejecutadas;
    uint32_t descartes_cola;
} Estado;

static Estado g;

const char* GCN_ResultStr(GCN_Result r)
{
    switch (r) {
    case GCN_OK:         return "OK";
    case GCN_ERR_ARGS:   return "ARGS";
    case GCN_ERR_LLENO:  return "LLENO";
    case GCN_ERR_ESTADO: return "ESTADO";
    }
    return "?";
}

void GCN_Init(void) { memset(&g, 0, sizeof g); }
void GCN_Shutdown(void) { GCN_Init(); }

/* ---------------- salida e historial (anillos) ----------------------- */

static void salir(const char* linea)
{
    char* dst = g.salida[(g.isalida + g.nsalida) % GCN_MAX_SALIDA];
    if (g.nsalida == GCN_MAX_SALIDA) {
        /* anillo lleno: la más antigua muere */
        g.isalida = (g.isalida + 1) % GCN_MAX_SALIDA;
        --g.nsalida;
        ++g.descartes_salida;
    }
    size_t n = strlen(linea);
    if (n >= GCN_MAX_LINEA) n = GCN_MAX_LINEA - 1;
    memcpy(dst, linea, n);
    dst[n] = 0;
    ++g.nsalida;
}

static void historizar(const char* linea)
{
    char* dst = g.historial[(g.ihist + g.nhist) % GCN_MAX_HISTORIAL];
    if (g.nhist == GCN_MAX_HISTORIAL) {
        g.ihist = (g.ihist + 1) % GCN_MAX_HISTORIAL;
        --g.nhist;
    }
    size_t n = strlen(linea);
    if (n >= GCN_MAX_LINEA) n = GCN_MAX_LINEA - 1;
    memcpy(dst, linea, n);
    dst[n] = 0;
    ++g.nhist;
}

/* ---------------- entrada -------------------------------------------- */

GCN_Result GCN_Enviar(const char* linea)
{
    if (!linea) return GCN_ERR_ARGS;
    if (g.ncola == GCN_MAX_COLA) {
        ++g.descartes_cola;
        return GCN_ERR_LLENO;    /* la línea se pierde CON rastro (stats) */
    }
    char* dst = g.colapos[(g.icola + g.ncola) % GCN_MAX_COLA];
    size_t n = strlen(linea);
    if (n >= GCN_MAX_LINEA) n = GCN_MAX_LINEA - 1;  /* recorte honesto */
    memcpy(dst, linea, n);
    dst[n] = 0;
    ++g.ncola;
    return GCN_OK;
}

/* ---------------- cvars vivas (gconf es la ley) ----------------------- */

static void cvar_print(const char* nombre, int id)
{
    char lin[GCN_MAX_LINEA];
    switch (GC_Type(id)) {
    case GC_INT:
        snprintf(lin, sizeof lin, "%s = %lld", nombre,
                 (long long)GC_GetInt(id, 0));
        break;
    case GC_FLOAT:
        snprintf(lin, sizeof lin, "%s = %.4f", nombre,
                 GC_GetFloat(id, 0.0));
        break;
    case GC_BOOL:
        snprintf(lin, sizeof lin, "%s = %s", nombre,
                 GC_GetBool(id, 0) ? "true" : "false");
        break;
    default:
        snprintf(lin, sizeof lin, "%s = %s", nombre, GC_GetStr(id, ""));
        break;
    }
    salir(lin);
}

static void cvar_set(const char* nombre, const char* valor)
{
    int id = GC_Id(nombre);
    if (id < 0) {
        char lin[GCN_MAX_LINEA];
        snprintf(lin, sizeof lin, "cvar no declarado: %s", nombre);
        salir(lin);
        return;
    }
    GCResult r = GC_OK;
    switch (GC_Type(id)) {
    case GC_INT: {
        long long v = 0;
        if (sscanf(valor, "%lld", &v) != 1) r = GC_ERR_TYPE;
        else r = GC_SetInt(id, v);
        break;
    }
    case GC_FLOAT: {
        double v = 0;
        if (sscanf(valor, "%lf", &v) != 1) r = GC_ERR_TYPE;
        else r = GC_SetFloat(id, v);
        break;
    }
    case GC_BOOL:
        if (strcmp(valor, "true") == 0 || strcmp(valor, "1") == 0)
            r = GC_SetBool(id, 1);
        else if (strcmp(valor, "false") == 0 || strcmp(valor, "0") == 0)
            r = GC_SetBool(id, 0);
        else r = GC_ERR_TYPE;
        break;
    default:
        r = GC_SetStr(id, valor);
        break;
    }
    if (r == GC_OK) {
        ++g.cambios;
        cvar_print(nombre, id);
    } else {
        char lin[GCN_MAX_LINEA];
        snprintf(lin, sizeof lin, "error set %s (%s)", nombre,
                 r == GC_ERR_TYPE ? "tipo" :
                 r == GC_ERR_REJECT ? "rechazo strict" : "error");
        salir(lin);
    }
}

/* ---------------- comandos integrados --------------------------------- */

static const char* const INTEGRADOS[8] = {
    "clear", "echo", "help", "historial", "list", "reset", "set", "stats"
};

static Comando* buscar_host(const char* nombre)
{
    for (uint32_t i = 0; i < g.ncomandos; ++i)
        if (strcmp(g.comandos[i].nombre, nombre) == 0) return &g.comandos[i];
    return 0;
}

static int es_integrado(const char* nombre)
{
    for (int i = 0; i < 8; ++i)
        if (strcmp(INTEGRADOS[i], nombre) == 0) return 1;
    return 0;
}

static void cmd_help(void)
{
    char lin[GCN_MAX_LINEA];
    salir("comandos:");
    /* integrados en orden fijo (ya asc) */
    for (int i = 0; i < 8; ++i) {
        snprintf(lin, sizeof lin, "  %s", INTEGRADOS[i]);
        salir(lin);
    }
    /* host en orden strcmp asc (selección por puestos, sin malloc) */
    int usado[GCN_MAX_COMANDOS];
    memset(usado, 0, sizeof usado);
    for (uint32_t k = 0; k < g.ncomandos; ++k) {
        int mejor = -1;
        for (uint32_t i = 0; i < g.ncomandos; ++i) {
            if (usado[i]) continue;
            if (mejor < 0 ||
                strcmp(g.comandos[i].nombre, g.comandos[mejor].nombre) < 0)
                mejor = (int)i;
        }
        usado[mejor] = 1;
        snprintf(lin, sizeof lin, "  %s", g.comandos[mejor].nombre);
        salir(lin);
    }
}

static void cmd_list(void)
{
    char lin[GCN_MAX_LINEA];
    int n = (int)GC_GetStats()->entries;
    if (n > 64) n = 64;                  /* techo honesto de la selección */
    /* selección por puestos strcmp asc sobre los ids (sin malloc) */
    int usado[64];
    memset(usado, 0, sizeof usado);
    for (int k = 0; k < n; ++k) {
        int mejor = -1;
        for (int i = 0; i < n; ++i) {
            if (usado[i]) continue;
            if (mejor < 0 || strcmp(GC_Name(i), GC_Name(mejor)) < 0)
                mejor = i;
        }
        usado[mejor] = 1;
        cvar_print(GC_Name(mejor), mejor);
    }
    (void)lin;
}

static void cmd_stats(void)
{
    char lin[GCN_MAX_LINEA];
    snprintf(lin, sizeof lin,
             "ejecutadas=%u cambios=%u desconocidos=%u "
             "descartes_cola=%u descartes_salida=%u",
             (unsigned)g.ejecutadas, (unsigned)g.cambios,
             (unsigned)g.desconocidos, (unsigned)g.descartes_cola,
             (unsigned)g.descartes_salida);
    salir(lin);
}

static void cmd_historial(void)
{
    char lin[GCN_MAX_LINEA];
    for (uint32_t i = 0; i < g.nhist; ++i) {
        snprintf(lin, sizeof lin, "%u %s", (unsigned)i,
                 g.historial[(g.ihist + i) % GCN_MAX_HISTORIAL]);
        salir(lin);
    }
}

/* ejecuta una línea YA drenada de la cola; raw = copia intacta (historial
 * y resto crudo de echo), tok = copia que se tokeniza */
static void ejecutar_linea(const char* raw, char* tok)
{
    /* línea vacía o de espacios: no-op (no entra al historial) */
    char* p = tok;
    while (*p == ' ' || *p == '\t') ++p;
    if (*p == 0) return;

    ++g.ejecutadas;
    historizar(raw);

    /* resto crudo de la línea tras el primer token (para echo), capturado
     * ANTES de tokenizar */
    char resto_buf[GCN_MAX_LINEA];
    {
        const char* r = p;
        while (*r && *r != ' ' && *r != '\t') ++r;
        while (*r == ' ' || *r == '\t') ++r;
        size_t n = strlen(r);
        if (n >= GCN_MAX_LINEA) n = GCN_MAX_LINEA - 1;
        memcpy(resto_buf, r, n);
        resto_buf[n] = 0;
    }

    /* tokenize sobre la copia tok: máx 8 tokens; excedente al último */
    char* argv[GCN_MAX_ARGC];
    int argc = 0;
    char* q = p;
    while (*q && argc < GCN_MAX_ARGC) {
        while (*q == ' ' || *q == '\t') ++q;
        if (*q == 0) break;
        argv[argc++] = q;
        while (*q && *q != ' ' && *q != '\t') ++q;
        if (*q) *q++ = 0;
    }
    /* resto crudo al último token (la línea jamás se trunca a medias) */
    if (argc == GCN_MAX_ARGC && *q) {
        while (*q == ' ' || *q == '\t') ++q;
        if (*q) {
            size_t n = strlen(argv[argc - 1]);
            size_t fin = (size_t)(tok + GCN_MAX_LINEA - 1 - argv[argc - 1]);
            if (n < fin) {
                argv[argc - 1][n] = ' ';
                memcpy(argv[argc - 1] + n + 1, q, fin - n - 1);
            }
        }
    }

    const char* cmd = argv[0];

    /* 1) integrados (orden fijo: ganan a todo) */
    if (strcmp(cmd, "help") == 0) { cmd_help(); return; }
    if (strcmp(cmd, "list") == 0) { cmd_list(); return; }
    if (strcmp(cmd, "stats") == 0) { cmd_stats(); return; }
    if (strcmp(cmd, "historial") == 0) { cmd_historial(); return; }
    if (strcmp(cmd, "clear") == 0) {
        g.nsalida = 0;
        g.isalida = 0;
        return;
    }
    if (strcmp(cmd, "echo") == 0) {
        salir(resto_buf);
        return;
    }
    if (strcmp(cmd, "set") == 0 || strcmp(cmd, "reset") == 0) {
        if (argc < 2) {
            salir("falta cvar");
            return;
        }
        if (strcmp(cmd, "set") == 0) {
            if (argc < 3) {
                salir("falta valor");
                return;
            }
            cvar_set(argv[1], argv[2]);
        } else {
            int id = GC_Id(argv[1]);
            if (id < 0) {
                char lin[GCN_MAX_LINEA];
                snprintf(lin, sizeof lin, "cvar no declarado: %s", argv[1]);
                salir(lin);
            } else {
                GC_Reset(id);
                cvar_print(argv[1], id);
            }
        }
        return;
    }

    /* 2) comandos del host */
    Comando* c = buscar_host(cmd);
    if (c) {
        c->fn(argc, argv, c->ud);
        return;
    }

    /* 3) cvar de gconf: "nombre valor" = set, "nombre" = print */
    int id = GC_Id(cmd);
    if (id >= 0) {
        if (argc >= 2) cvar_set(cmd, argv[1]);
        else cvar_print(cmd, id);
        return;
    }

    /* 4) desconocido */
    char lin[GCN_MAX_LINEA];
    snprintf(lin, sizeof lin, "desconocido: %s", cmd);
    salir(lin);
    ++g.desconocidos;
}

GCN_Result GCN_Ejecutar(void)
{
    while (g.ncola > 0) {
        char raw[GCN_MAX_LINEA], tok[GCN_MAX_LINEA];
        memcpy(raw, g.colapos[g.icola], GCN_MAX_LINEA);
        memcpy(tok, g.colapos[g.icola], GCN_MAX_LINEA);
        g.icola = (g.icola + 1) % GCN_MAX_COLA;
        --g.ncola;
        ejecutar_linea(raw, tok);
    }
    return GCN_OK;
}

/* ---------------- comandos del host ----------------------------------- */

GCN_Result GCN_Registrar(const char* nombre, GCN_ComandoFn fn, void* ud)
{
    if (!nombre || !fn || !nombre[0]) return GCN_ERR_ARGS;
    if (es_integrado(nombre)) return GCN_ERR_LLENO;   /* sin sombras */
    if (buscar_host(nombre)) return GCN_ERR_LLENO;    /* sin reemplazo */
    if (g.ncomandos >= GCN_MAX_COMANDOS) return GCN_ERR_LLENO;
    Comando* c = &g.comandos[g.ncomandos++];
    size_t n = strlen(nombre);
    if (n >= sizeof c->nombre) n = sizeof c->nombre - 1;
    memcpy(c->nombre, nombre, n);
    c->nombre[n] = 0;
    c->fn = fn;
    c->ud = ud;
    return GCN_OK;
}

/* ---------------- consultas ------------------------------------------- */

uint32_t GCN_SalidaCount(void) { return g.nsalida; }

const char* GCN_SalidaAt(uint32_t i)
{
    if (i >= g.nsalida) return 0;
    return g.salida[(g.isalida + i) % GCN_MAX_SALIDA];
}

uint32_t GCN_DescartesSalida(void) { return g.descartes_salida; }

uint32_t GCN_HistorialCount(void) { return g.nhist; }

const char* GCN_HistorialAt(uint32_t i)
{
    if (i >= g.nhist) return 0;
    return g.historial[(g.ihist + i) % GCN_MAX_HISTORIAL];
}

uint32_t GCN_Cambios(void) { return g.cambios; }
uint32_t GCN_Desconocidos(void) { return g.desconocidos; }
uint32_t GCN_Ejecutadas(void) { return g.ejecutadas; }

/* ---------------- autocompletado (strcmp asc, sin malloc) -------------- */

static void candidata(const char* nombre, const char* prefijo,
                      const char* out[], uint32_t* n, uint32_t* total,
                      size_t lp)
{
    if (strncmp(nombre, prefijo, lp) != 0) return;
    ++*total;
    if (*n >= GCN_MAX_COMPLETAR) return;
    /* inserción strcmp asc en la tabla parcial */
    uint32_t k = 0;
    while (k < *n && strcmp(out[k], nombre) < 0) ++k;
    if (k < GCN_MAX_COMPLETAR) {
        for (uint32_t j = *n < GCN_MAX_COMPLETAR ? *n : GCN_MAX_COMPLETAR - 1;
             j > k; --j)
            out[j] = out[j - 1];
        out[k] = nombre;
    }
    if (*n < GCN_MAX_COMPLETAR) ++*n;
}

uint32_t GCN_Autocompletar(const char* prefijo, const char* out[GCN_MAX_COMPLETAR])
{
    if (!prefijo || !out) return 0;
    for (uint32_t i = 0; i < GCN_MAX_COMPLETAR; ++i) out[i] = 0;
    size_t lp = strlen(prefijo);
    uint32_t n = 0, total = 0;

    for (int i = 0; i < 8; ++i)
        candidata(INTEGRADOS[i], prefijo, out, &n, &total, lp);
    for (uint32_t i = 0; i < g.ncomandos; ++i)
        candidata(g.comandos[i].nombre, prefijo, out, &n, &total, lp);
    /* cvars del schema de gconf, en orden asc por selección de puestos */
    int nn = (int)GC_GetStats()->entries;
    if (nn > 64) nn = 64;                /* techo honesto de la selección */
    int usado[64];
    memset(usado, 0, sizeof usado);
    for (int k = 0; k < nn; ++k) {
        int mejor = -1;
        for (int i = 0; i < nn; ++i) {
            if (usado[i]) continue;
            if (mejor < 0 || strcmp(GC_Name(i), GC_Name(mejor)) < 0)
                mejor = i;
        }
        usado[mejor] = 1;
        candidata(GC_Name(mejor), prefijo, out, &n, &total, lp);
    }
    return total;
}
