/* gconsole_core.c — núcleo de gconsole (F0): cvars + comandos +
 * despachador único + log ring. Ver docs/DISENO.md.
 *
 * Detalles de contrato:
 *   - parseo propio int/float/bool SIN locale (determinismo H2)
 *   - tokenizador propio: split por ' ' literal, tokens sin vacíos,
 *     máx GCN_MAX_TOKENS; el resto de la línea no se descarta: los
 *     tokens sobrantes se ignoran y la causa va al log
 *   - todo rechazo de Execute registra su causa en el log
 *   - el ring descarta la línea MÁS VIEJA (nunca se bloquea)
 */
#include "gconsole.h"

#include <stdio.h>
#include <string.h>

#ifndef GCN_DISABLED

/* -------- utilidades sin locale ---------------------------------------- */

static bool nombre_ok(const char* n) {
    if (!n || !*n || strlen(n) > GCN_NAME_MAX) return false;
    for (const char* p = n; *p; p++)
        if (*p == ' ' || *p < 33) return false;
    return true;
}

/* entero decimal con signo (sin strtol: locale) */
static int64_t parse_int(const char* s, int64_t defecto) {
    if (!s || !*s) return defecto;
    bool neg = *s == '-';
    if (*s == '-' || *s == '+') s++;
    if (!*s) return defecto;
    int64_t v = 0;
    for (; *s; s++) {
        if (*s < '0' || *s > '9') return defecto;
        v = v * 10 + (*s - '0');
    }
    return neg ? -v : v;
}

/* float decimal "[-]d[.d]" (sin strtod: locale; sin exponente en F0) */
static double parse_float(const char* s, double defecto) {
    if (!s || !*s) return defecto;
    bool neg = *s == '-';
    if (*s == '-' || *s == '+') s++;
    double v = 0;
    int enteros = 0;
    for (; *s >= '0' && *s <= '9'; s++) {
        v = v * 10 + (*s - '0');
        enteros++;
    }
    if (*s == '.') {
        s++;
        double f = 0, p = 0.1;
        int decimales = 0;
        for (; *s >= '0' && *s <= '9'; s++) {
            f += (*s - '0') * p;
            p *= 0.1;
            decimales++;
        }
        if (enteros + decimales == 0) return defecto;
        v += f;
    } else if (enteros == 0) {
        return defecto;
    }
    if (*s) return defecto; /* basura al final = defecto */
    return neg ? -v : v;
}

static bool parse_bool(const char* s, bool defecto) {
    if (!s) return defecto;
    if (!strcmp(s, "1") || !strcmp(s, "true") || !strcmp(s, "on")) return true;
    if (!strcmp(s, "0") || !strcmp(s, "false") || !strcmp(s, "off"))
        return false;
    return defecto;
}

/* -------- vida ---------------------------------------------------------- */

int GCN_Init(GCConsole* c)
{
    if (!c) return -1;
    memset(c, 0, sizeof *c);
    GCN_Log(c, "consola lista");
    return 0;
}

/* -------- log ring FIFO ------------------------------------------------- */

void GCN_Log(GCConsole* c, const char* texto)
{
    if (!c || !texto) return;
    uint32_t pos;
    if (c->logLen < GCN_LOG_LINES) {
        pos = (c->logHead + c->logLen) % GCN_LOG_LINES;
        c->logLen++;
    } else {
        pos = c->logHead; /* ring lleno: pisa la MÁS VIEJA */
        c->logHead = (c->logHead + 1) % GCN_LOG_LINES;
        c->stats.logDropped++;
    }
    snprintf(c->log[pos], GCN_LOG_LINE, "%s", texto);
}

int GCN_LogLine(GCConsole* c, uint32_t i, char* out, uint32_t cap)
{
    if (!c || i >= c->logLen) return -1;
    const char* linea = c->log[(c->logHead + i) % GCN_LOG_LINES];
    uint32_t len = (uint32_t)strlen(linea);
    if (out && cap) {
        uint32_t copiar = len < cap - 1 ? len : cap - 1;
        memcpy(out, linea, copiar);
        out[copiar] = 0;
    }
    return (int)len;
}

const GCNStats* GCN_GetStats(GCConsole* c) { return c ? &c->stats : NULL; }

/* -------- registro ------------------------------------------------------- */

int GCN_CvarRegister(GCConsole* c, const char* nombre,
                     const char* defecto, uint32_t flags)
{
    if (!c || !nombre_ok(nombre)) return -1;
    if (GCN_CvarId(c, nombre) >= 0) return -1; /* duplicado */
    if (c->nCvars >= GCN_MAX_CVARS) return -1;
    GCNCvar* v = c->cvars + c->nCvars;
    memset(v, 0, sizeof *v);
    snprintf(v->nombre, sizeof v->nombre, "%s", nombre);
    snprintf(v->valor, sizeof v->valor, "%s", defecto ? defecto : "");
    v->flags = flags;
    return (int)c->nCvars++;
}

int GCN_CmdRegister(GCConsole* c, const char* nombre, GCNCmdFn fn,
                    void* userData)
{
    if (!c || !nombre_ok(nombre) || !fn) return -1;
    for (uint32_t i = 0; i < c->nCmds; i++)
        if (!strcmp(c->cmds[i].nombre, nombre)) return -1;
    for (uint32_t i = 0; i < c->nCvars; i++)
        if (!strcmp(c->cvars[i].nombre, nombre)) return -1; /* colisión */
    if (c->nCmds >= GCN_MAX_CMDS) return -1;
    GCNCmd* m = c->cmds + c->nCmds;
    memset(m, 0, sizeof *m);
    snprintf(m->nombre, sizeof m->nombre, "%s", nombre);
    m->fn = fn;
    m->fnData = userData;
    return (int)c->nCmds++;
}

int GCN_CvarId(GCConsole* c, const char* nombre)
{
    if (!c || !nombre) return -1;
    for (uint32_t i = 0; i < c->nCvars; i++)
        if (!strcmp(c->cvars[i].nombre, nombre)) return (int)i;
    return -1;
}

/* -------- cvars ---------------------------------------------------------- */

const char* GCN_Get(GCConsole* c, int id)
{
    if (!c || id < 0 || (uint32_t)id >= c->nCvars) return NULL;
    return c->cvars[id].valor;
}

int GCN_Set(GCConsole* c, int id, const char* valor)
{
    if (!c || id < 0 || (uint32_t)id >= c->nCvars || !valor) return -1;
    GCNCvar* v = c->cvars + id;
    if (v->flags & GCN_F_READONLY) {
        GCN_Log(c, "err: readonly");
        return -1;
    }
    if ((v->flags & GCN_F_CHEAT) && !c->cheats) {
        GCN_Log(c, "err: cheat");
        return -1;
    }
    snprintf(v->valor, sizeof v->valor, "%s", valor);
    if (!strcmp(v->nombre, "cheats")) c->cheats = parse_bool(valor, false);
    v->modified = true;
    c->stats.cvarSets++;
    if (v->fn) v->fn(id, v->fnData);
    return 0;
}

int64_t GCN_GetInt(GCConsole* c, int id, int64_t defecto)
{
    return parse_int(GCN_Get(c, id), defecto);
}

double GCN_GetFloat(GCConsole* c, int id, double defecto)
{
    return parse_float(GCN_Get(c, id), defecto);
}

bool GCN_GetBool(GCConsole* c, int id, bool defecto)
{
    return parse_bool(GCN_Get(c, id), defecto);
}

bool GCN_IsModified(GCConsole* c, int id)
{
    if (!c || id < 0 || (uint32_t)id >= c->nCvars) return false;
    return c->cvars[id].modified;
}

void GCN_ClearModified(GCConsole* c, int id)
{
    if (!c || id < 0 || (uint32_t)id >= c->nCvars) return;
    c->cvars[id].modified = false;
}

uint32_t GCN_ModifiedCount(GCConsole* c)
{
    if (!c) return 0;
    uint32_t n = 0;
    for (uint32_t i = 0; i < c->nCvars; i++)
        if (c->cvars[i].modified) n++;
    return n;
}

int GCN_OnChange(GCConsole* c, int id, GCNChangeFn fn, void* userData)
{
    if (!c || id < 0 || (uint32_t)id >= c->nCvars) return -1;
    c->cvars[id].fn = fn;
    c->cvars[id].fnData = userData;
    return 0;
}

/* -------- despachador único --------------------------------------------- */

/* tokeniza en place (buffer fijo del llamador); devuelve nTokens */
static uint32_t tokenizar(char* buf, char* tokens[], uint32_t max)
{
    uint32_t n = 0;
    char* p = buf;
    while (*p && n < max) {
        while (*p == ' ') p++;
        if (!*p) break;
        tokens[n++] = p;
        while (*p && *p != ' ') p++;
        if (*p) *p++ = 0;
    }
    return n;
}

int GCN_Execute(GCConsole* c, const char* linea)
{
    if (!c || !linea || !*linea) return -1;
    char buf[GCN_LOG_LINE];
    snprintf(buf, sizeof buf, "%s", linea);
    char* tokens[GCN_MAX_TOKENS];
    uint32_t n = tokenizar(buf, tokens, GCN_MAX_TOKENS);
    if (!n) return -1;
    c->stats.executes++;

    /* 1) cvar */
    int id = GCN_CvarId(c, tokens[0]);
    if (id >= 0) {
        if (n == 1) {
            char l[GCN_LOG_LINE];
            snprintf(l, sizeof l, "cvar %s = %s", tokens[0],
                     c->cvars[id].valor);
            GCN_Log(c, l);
            return 0;
        }
        int rc = GCN_Set(c, id, tokens[1]);
        char l[GCN_LOG_LINE];
        if (rc == 0)
            snprintf(l, sizeof l, "cvar %s <- %s", tokens[0], tokens[1]);
        else
            snprintf(l, sizeof l, "err: %s no cambia", tokens[0]);
        GCN_Log(c, l);
        return rc;
    }

    /* 2) comando */
    for (uint32_t i = 0; i < c->nCmds; i++) {
        if (!strcmp(c->cmds[i].nombre, tokens[0])) {
            c->cmds[i].fn((int)i, (int)n, (const char* const*)tokens,
                          c->cmds[i].fnData);
            c->stats.cmdCalls++;
            char l[GCN_LOG_LINE];
            snprintf(l, sizeof l, "cmd %s (%u tokens)", tokens[0], n);
            GCN_Log(c, l);
            return 0;
        }
    }

    /* 3) desconocido */
    char l[GCN_LOG_LINE];
    snprintf(l, sizeof l, "err: desconocido %s", tokens[0]);
    GCN_Log(c, l);
    c->stats.unknowns++;
    return -1;
}

#else /* GCN_DISABLED: stubs de la casa */

int GCN_Init(GCConsole* c) { (void)c; return -1; }
int GCN_CvarRegister(GCConsole* c, const char* n, const char* d, uint32_t f)
{ (void)c; (void)n; (void)d; (void)f; return -1; }
int GCN_CmdRegister(GCConsole* c, const char* n, GCNCmdFn fn, void* ud)
{ (void)c; (void)n; (void)fn; (void)ud; return -1; }
const char* GCN_Get(GCConsole* c, int id) { (void)c; (void)id; return NULL; }
int GCN_Set(GCConsole* c, int id, const char* v)
{ (void)c; (void)id; (void)v; return -1; }
int64_t GCN_GetInt(GCConsole* c, int id, int64_t d)
{ (void)c; (void)id; return d; }
double GCN_GetFloat(GCConsole* c, int id, double d)
{ (void)c; (void)id; return d; }
bool GCN_GetBool(GCConsole* c, int id, bool d) { (void)c; (void)id; return d; }
bool GCN_IsModified(GCConsole* c, int id) { (void)c; (void)id; return false; }
void GCN_ClearModified(GCConsole* c, int id) { (void)c; (void)id; }
uint32_t GCN_ModifiedCount(GCConsole* c) { (void)c; return 0; }
int GCN_OnChange(GCConsole* c, int id, GCNChangeFn fn, void* ud)
{ (void)c; (void)id; (void)fn; (void)ud; return -1; }
int GCN_CvarId(GCConsole* c, const char* n) { (void)c; (void)n; return -1; }
int GCN_Execute(GCConsole* c, const char* l) { (void)c; (void)l; return -1; }
int GCN_LogLine(GCConsole* c, uint32_t i, char* out, uint32_t cap)
{ (void)c; (void)i; (void)out; (void)cap; return -1; }
void GCN_Log(GCConsole* c, const char* t) { (void)c; (void)t; }
const GCNStats* GCN_GetStats(GCConsole* c) { (void)c; return NULL; }

#endif /* GCN_DISABLED */
