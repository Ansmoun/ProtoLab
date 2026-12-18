/* gconsole_core.c — núcleo de gconsole (F2 #9, U-6 CHARLIE).
 *
 * Estado estático único, cero malloc tras Init. Despachador único en
 * orden fijo (id Tech T1, lectura-concepto): comando registrado → cvar
 * de gconf → desconocido contado. gconf es la autoridad: los SET/GET
 * pasan por GC_Id/GC_Type/GC_Set(x)/GC_Get(x), jamás por estado propio.
 * Determinista: la transcripción es función pura de la entrada.
 */
#include "gconsole.h"
#include "../../gconf/src/gconf.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GCON_MAX_DESC 48

typedef struct GCONRegistro {
    char        nombre[GCON_TOK];
    char        desc[GCON_MAX_DESC];
    GCONCmdFn   fn;
    int         usado;
} GCONRegistro;

static struct {
    int          inited;
    int          ejecutando;
    char         entrada[GCON_BUF];
    int          nEntrada;
    char         salida[GCON_SALIDA];
    int          nSalida;
    GCONRegistro comandos[GCON_MAX_CMD];
    GCONStats    stats;
    char         ultimoError[96];
} gcon;

/* ------------------------------------------------------------------ */
/* errores como valores + salida                                       */

static void gcon_err(const char *msg) { strncpy(gcon.ultimoError, msg, sizeof gcon.ultimoError - 1); gcon.ultimoError[sizeof gcon.ultimoError - 1] = 0; }

static void salida(const char *txt, int n)
{
    if (n < 0) n = (int)strlen(txt);
    if (gcon.nSalida + n > GCON_SALIDA) {
        int cabe = GCON_SALIDA - gcon.nSalida;
        memcpy(gcon.salida + gcon.nSalida, txt, (size_t)cabe);
        gcon.nSalida = GCON_SALIDA;
        gcon.stats.descartados += (uint32_t)(n - cabe);
        gcon_err("salida llena: bytes descartados contados");
        return;
    }
    memcpy(gcon.salida + gcon.nSalida, txt, (size_t)n);
    gcon.nSalida += n;
}

static void salidaf(const char *fmt, ...)
{
    char buf[GCON_LINEA];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n >= (int)sizeof buf) n = (int)sizeof buf - 1;
    salida(buf, n);
}

/* ------------------------------------------------------------------ */
/* tokenizer: espacios separan, comillas dobles agrupan UN token       */

static int tokeniza(char *linea, char *argv[], int maxArgv)
{
    int argc = 0;
    char *p = linea;
    while (*p && argc < maxArgv) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if (*p == '"') {
            p++;
            argv[argc++] = p;
            while (*p && *p != '"') p++;
            if (*p) *p++ = 0;
        } else {
            argv[argc++] = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            if (*p) *p++ = 0;
        }
    }
    return argc;
}

static int token_largo(const char *s) { return (int)strlen(s); }

static int printable_ok(const char *s)
{
    for (; *s; s++)
        if ((unsigned char)*s < 32 || (unsigned char)*s == 127) return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* conversión tipada hacia gconf (el TIPO del schema manda)            */

static int bool_de(const char *s)
{
    if (!strcmp(s, "1") || !strcmp(s, "true") || !strcmp(s, "on") ||
        !strcmp(s, "si") || !strcmp(s, "yes"))
        return 1;
    return 0;
}

static void cvar_get(int id, const char *nombre)
{
    switch (GC_Type(id)) {
    case GC_INT:
        salidaf("%s = %lld (int)\n", nombre, (long long)GC_GetInt(id, 0));
        break;
    case GC_FLOAT:
        salidaf("%s = %g (float)\n", nombre, GC_GetFloat(id, 0.0));
        break;
    case GC_BOOL:
        salidaf("%s = %s (bool)\n", nombre,
                GC_GetBool(id, 0) ? "true" : "false");
        break;
    default:
        salidaf("%s = %s (str)\n", nombre, GC_GetStr(id, ""));
        break;
    }
}

static void cvar_set(int id, const char *nombre, const char *valor)
{
    GCResult rc = GC_OK;
    switch (GC_Type(id)) {
    case GC_INT: {
        char *fin = NULL;
        long long v = strtoll(valor, &fin, 10);
        if (fin == valor || *fin) {
            salidaf("%s: valor int inválido '%s'\n", nombre, valor);
            gcon.stats.erroresArg++;
            return;
        }
        rc = GC_SetInt(id, v);
        break;
    }
    case GC_FLOAT: {
        char *fin = NULL;
        double v = strtod(valor, &fin);
        if (fin == valor || *fin) {
            salidaf("%s: valor float inválido '%s'\n", nombre, valor);
            gcon.stats.erroresArg++;
            return;
        }
        rc = GC_SetFloat(id, v);
        break;
    }
    case GC_BOOL:
        rc = GC_SetBool(id, bool_de(valor));
        break;
    default:
        rc = GC_SetStr(id, valor);
        break;
    }
    if (rc == GC_OK) {
        cvar_get(id, nombre);
        gcon.stats.cvars++;
    } else {
        /* el rechazo de gconf (rango/tipo) NO es error de la consola:
         * la autoridad respondió, se imprime y se cuenta */
        salidaf("%s: gconf rechazó (rc=%d)\n", nombre, (int)rc);
        gcon.stats.cvars++;
    }
}

/* ------------------------------------------------------------------ */
/* los 8 comandos base (integrados, no registrables)                   */

static void cmd_echo(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) salidaf("%s%s", argv[i], i + 1 < argc ? " " : "");
    salida("\n", 1);
}

static void cmd_help(int argc, char *argv[])
{
    if (argc >= 2) {
        for (int i = 0; i < GCON_MAX_CMD; i++)
            if (gcon.comandos[i].usado &&
                !strcmp(gcon.comandos[i].nombre, argv[1])) {
                salidaf("%s: %s\n", gcon.comandos[i].nombre,
                        gcon.comandos[i].desc);
                return;
            }
        salidaf("help: comando '%s' no registrado\n", argv[1]);
        gcon.stats.desconocidas++;
        return;
    }
    salida("comandos base: echo help list get set reset clear stats\n", -1);
    for (int i = 0; i < GCON_MAX_CMD; i++)
        if (gcon.comandos[i].usado)
            salidaf("%s: %s\n", gcon.comandos[i].nombre,
                    gcon.comandos[i].desc);
}

static void cmd_list(int argc, char *argv[])
{
    (void)argc; (void)argv;
    const GCStats *gs = GC_GetStats();
    salidaf("gconf: %u ajustes declarados (%u overridden)\n", gs->entries,
            gs->overridden);
    for (int id = 0; id < (int)GC_GetStats()->entries; id++) {
        const char *nom = GC_Name(id);
        if (!nom) break;
        salidaf("  %s [%s]%s = ", nom,
                GC_Type(id) == GC_INT     ? "int"
                : GC_Type(id) == GC_FLOAT ? "float"
                : GC_Type(id) == GC_BOOL  ? "bool"
                                          : "str",
                GC_IsOverridden(id) ? " override" : "");
        cvar_get(id, nom);
    }
}

static void cmd_get(int argc, char *argv[])
{
    if (argc != 2) {
        salida("uso: get <cvar>\n", -1);
        gcon.stats.erroresArg++;
        return;
    }
    int id = GC_Id(argv[1]);
    if (id < 0) {
        salidaf("get: '%s' no declarado en gconf\n", argv[1]);
        gcon.stats.desconocidas++;
        return;
    }
    salidaf("%s [%s]%s\n", argv[1],
            GC_Type(id) == GC_INT     ? "int"
            : GC_Type(id) == GC_FLOAT ? "float"
            : GC_Type(id) == GC_BOOL  ? "bool"
                                      : "str",
            GC_IsOverridden(id) ? " override" : "");
    cvar_get(id, argv[1]);
    gcon.stats.cvars++;
}

static void cmd_set(int argc, char *argv[])
{
    if (argc != 3) {
        salida("uso: set <cvar> <valor>\n", -1);
        gcon.stats.erroresArg++;
        return;
    }
    int id = GC_Id(argv[1]);
    if (id < 0) {
        salidaf("set: '%s' no declarado en gconf\n", argv[1]);
        gcon.stats.desconocidas++;
        return;
    }
    cvar_set(id, argv[1], argv[2]);
}

static void cmd_reset(int argc, char *argv[])
{
    if (argc != 2) {
        salida("uso: reset <cvar>\n", -1);
        gcon.stats.erroresArg++;
        return;
    }
    int id = GC_Id(argv[1]);
    if (id < 0) {
        salidaf("reset: '%s' no declarado en gconf\n", argv[1]);
        gcon.stats.desconocidas++;
        return;
    }
    GCResult rc = GC_Reset(id);
    if (rc == GC_OK) {
        salidaf("%s = default\n", argv[1]);
        cvar_get(id, argv[1]);
        gcon.stats.cvars++;
    } else {
        salidaf("reset: gconf rechazó (rc=%d)\n", (int)rc);
    }
}

static void cmd_clear(int argc, char *argv[])
{
    (void)argc; (void)argv;
    gcon.nSalida = 0;
    salida("consola limpiada\n", -1);
}

static void cmd_stats(int argc, char *argv[])
{
    (void)argc; (void)argv;
    salidaf("lineas=%u comandos=%u cvars=%u desconocidas=%u errsArg=%u "
            "descartados=%u total=%llu\n",
            gcon.stats.lineasEjecutadas, gcon.stats.comandos,
            gcon.stats.cvars, gcon.stats.desconocidas, gcon.stats.erroresArg,
            gcon.stats.descartados, (unsigned long long)gcon.stats.lineasTotal);
}

static const char *NOMBASE[8] = { "echo", "help",  "list",  "get",
                                  "set",  "reset", "clear", "stats" };
static GCONCmdFn FNBASE[8] = { cmd_echo, cmd_help,  cmd_list,  cmd_get,
                               cmd_set,  cmd_reset, cmd_clear, cmd_stats };

/* ------------------------------------------------------------------ */
/* despachador único (orden FIJO: comando → cvar → desconocido)        */

static void despacha(int argc, char *argv[])
{
    if (argc == 0) return;
    for (int i = 0; i < 8; i++)
        if (!strcmp(argv[0], NOMBASE[i])) {
            FNBASE[i](argc, argv);
            gcon.stats.comandos++;
            return;
        }
    for (int i = 0; i < GCON_MAX_CMD; i++)
        if (gcon.comandos[i].usado && !strcmp(gcon.comandos[i].nombre, argv[0])) {
            gcon.comandos[i].fn(argc, argv);
            gcon.stats.comandos++;
            return;
        }
    int id = GC_Id(argv[0]);
    if (id >= 0) {
        if (argc == 1) {
            cvar_get(id, argv[0]);
            gcon.stats.cvars++;
        } else if (argc == 2) {
            cvar_set(id, argv[0], argv[1]);
        } else {
            salidaf("%s: cvar toma 0 o 1 argumento (%d dados)\n", argv[0],
                    argc - 1);
            gcon.stats.erroresArg++;
        }
        return;
    }
    salidaf("desconocido: %s\n", argv[0]);
    gcon.stats.desconocidas++;
}

/* ------------------------------------------------------------------ */
/* API                                                                 */

int GCON_Init(void)
{
    if (gcon.inited) { gcon_err("Init doble"); return GCON_ERR_STATE; }
    memset(&gcon, 0, sizeof gcon);
    gcon.inited = 1;
    return GCON_OK;
}

void GCON_Shutdown(void) { memset(&gcon, 0, sizeof gcon); }

int GCON_Escribe(const char *texto)
{
    if (!gcon.inited) { gcon_err("Escribe sin Init"); return GCON_ERR_STATE; }
    if (!texto) { gcon_err("Escribe NULL"); return GCON_ERR_ARG; }
    size_t n = strlen(texto);
    if (n == 0) return GCON_OK;
    if ((int)n > GCON_BUF - 1 - gcon.nEntrada) {
        gcon.stats.descartados += (uint32_t)n;
        gcon_err("entrada llena: bytes contados como descartados");
        return GCON_ERR_FULL;
    }
    memcpy(gcon.entrada + gcon.nEntrada, texto, n);
    gcon.nEntrada += (int)n;
    gcon.entrada[gcon.nEntrada] = 0;
    return GCON_OK;
}

int GCON_Ejecuta(void)
{
    if (!gcon.inited) { gcon_err("Ejecuta sin Init"); return GCON_ERR_STATE; }
    if (gcon.ejecutando) { gcon_err("Ejecuta anidada"); return GCON_ERR_STATE; }
    gcon.ejecutando = 1;
    int lineas = 0;
    while (gcon.nEntrada > 0) {
        char *fin = memchr(gcon.entrada, '\n', (size_t)gcon.nEntrada);
        if (!fin) break;
        int len = (int)(fin - gcon.entrada);
        char linea[GCON_LINEA];
        if (len >= GCON_LINEA) {
            salidaf("(línea de %d bytes truncada a %d)\n", len, GCON_LINEA - 1);
            len = GCON_LINEA - 1;
        }
        memcpy(linea, gcon.entrada, (size_t)len);
        linea[len] = 0;
        int restante = gcon.nEntrada - (len + 1);
        memmove(gcon.entrada, gcon.entrada + len + 1, (size_t)restante);
        gcon.nEntrada = restante;

        char *argv[GCON_MAX_ARGS];
        int argc = tokeniza(linea, argv, GCON_MAX_ARGS);
        if (argc == 0) continue; /* línea en blanco: no cuenta */
        gcon.stats.lineasEjecutadas++;
        gcon.stats.lineasTotal++;
        lineas++;
        despacha(argc, argv);
    }
    gcon.ejecutando = 0;
    return lineas;
}

int GCON_Comando(const char *nombre, const char *desc, GCONCmdFn fn)
{
    if (!gcon.inited) { gcon_err("Comando sin Init"); return GCON_ERR_STATE; }
    if (!nombre || !*nombre || !fn || token_largo(nombre) >= GCON_TOK ||
        (desc && token_largo(desc) >= GCON_MAX_DESC) || !printable_ok(nombre)) {
        gcon_err("Comando: argumento inválido");
        return GCON_ERR_ARG;
    }
    for (int i = 0; i < GCON_MAX_CMD; i++)
        if (gcon.comandos[i].usado && !strcmp(gcon.comandos[i].nombre, nombre)) {
            gcon_err("Comando duplicado (nunca se pisa)");
            return GCON_ERR_ARG;
        }
    for (int i = 0; i < 8; i++)
        if (!strcmp(NOMBASE[i], nombre)) {
            gcon_err("Comando base: nombre reservado");
            return GCON_ERR_ARG;
        }
    for (int i = 0; i < GCON_MAX_CMD; i++) {
        if (gcon.comandos[i].usado) continue;
        strncpy(gcon.comandos[i].nombre, nombre, GCON_TOK - 1);
        strncpy(gcon.comandos[i].desc, desc ? desc : "", GCON_MAX_DESC - 1);
        gcon.comandos[i].fn = fn;
        gcon.comandos[i].usado = 1;
        return GCON_OK;
    }
    gcon_err("tabla de comandos llena");
    return GCON_ERR_FULL;
}

int GCON_Salida(char *dst, int cap)
{
    if (!dst || cap < 0) { gcon_err("Salida: argumento inválido"); return GCON_ERR_ARG; }
    int n = gcon.nSalida < cap ? gcon.nSalida : cap;
    memcpy(dst, gcon.salida, (size_t)n);
    int sobra = gcon.nSalida - n;
    memmove(gcon.salida, gcon.salida + n, (size_t)sobra);
    gcon.nSalida = sobra;
    return n;
}

const char *GCON_UltimaError(void) { return gcon.ultimoError; }

const GCONStats *GCON_Stats(void) { return &gcon.stats; }
