/* gconsole — ProtoLab módulo NUEVO (F0 #9, catálogo §6.10): consola de
 * desarrollador.
 *
 * Núcleo C99 headless: registro de cvars (con flags de semántica) +
 * comandos + DESPACHADOR ÚNICO (línea → cvar → comando → error) +
 * log ring FIFO. Sin I/O, sin render, sin malloc. La capa `~`/render es
 * F1 (raylib); el puente a gconf es F1 SOLO por API pública.
 *
 * Contratos (docs/DISENO.md):
 *   - misma secuencia de Execute = mismo log byte a byte (tokenizador
 *     determinista sin locale)
 *   - errores como valores: -1 con la causa SIEMPRE en el log
 *   - el ring nunca se bloquea: línea más vieja se descarta (contable)
 *   - compile-out: -DGCN_DISABLED (stubs, ghost test)
 */
#ifndef GCONSOLE_H
#define GCONSOLE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GCN_MAX_CVARS
#define GCN_MAX_CVARS 256
#endif
#ifndef GCN_MAX_CMDS
#define GCN_MAX_CMDS 64
#endif
#ifndef GCN_LOG_LINES
#define GCN_LOG_LINES 128
#endif
#ifndef GCN_LOG_LINE
#define GCN_LOG_LINE 96
#endif
#ifndef GCN_MAX_TOKENS
#define GCN_MAX_TOKENS 15
#endif
#ifndef GCN_NAME_MAX
#define GCN_NAME_MAX 31
#endif

/* flags de semántica (T1, subset verificable sin red) */
#define GCN_F_READONLY 1u /* no Set (ROM de Quake) */
#define GCN_F_CHEAT    2u /* no Set sin el cvar "cheats" en 1 */

typedef struct {
    uint32_t executes;   /* líneas ejecutadas */
    uint32_t cvarSets;   /* sets aplicados (por API o por consola) */
    uint32_t cmdCalls;   /* comandos invocados */
    uint32_t unknowns;   /* líneas desconocidas */
    uint32_t logDropped; /* líneas descartadas por ring lleno */
} GCNStats;

typedef void (*GCNCmdFn)(int id, int nTokens, const char* const* tokens,
                         void* userData);
typedef void (*GCNChangeFn)(int id, void* userData);

typedef struct {
    char     nombre[GCN_NAME_MAX + 1];
    char     valor[GCN_LOG_LINE]; /* el valor es texto (Quake) */
    uint32_t flags;
    bool     modified;
    GCNChangeFn fn;
    void*    fnData;
} GCNCvar;

typedef struct {
    char      nombre[GCN_NAME_MAX + 1];
    GCNCmdFn  fn;
    void*     fnData;
} GCNCmd;

typedef struct {
    GCNCvar  cvars[GCN_MAX_CVARS];
    uint32_t nCvars;
    GCNCmd   cmds[GCN_MAX_CMDS];
    uint32_t nCmds;

    /* log ring FIFO (orden de llegada) */
    char     log[GCN_LOG_LINES][GCN_LOG_LINE];
    uint32_t logLen;   /* líneas vivas (<= GCN_LOG_LINES) */
    uint32_t logHead;  /* índice de la MÁS VIEJA */
    GCNStats stats;

    bool cheats; /* el cvar "cheats" (registrable) habilita GCN_F_CHEAT */
} GCConsole;

/* vida: 0 = ok | -1 = c NULL */
int GCN_Init(GCConsole* c);

/* registro: id >= 0 | -1 (duplicado, sin espacio, nombre inválido) */
int GCN_CvarRegister(GCConsole* c, const char* nombre,
                     const char* defecto, uint32_t flags);
int GCN_CmdRegister(GCConsole* c, const char* nombre, GCNCmdFn fn,
                    void* userData);

/* cvars: valor como TEXTO (Quake); parseo propio sin locale */
const char* GCN_Get(GCConsole* c, int id); /* NULL si id inválido */
int GCN_Set(GCConsole* c, int id, const char* valor); /* 0 | -1 */
int64_t GCN_GetInt(GCConsole* c, int id, int64_t defecto);
double GCN_GetFloat(GCConsole* c, int id, double defecto);
bool GCN_GetBool(GCConsole* c, int id, bool defecto);
bool GCN_IsModified(GCConsole* c, int id);
void GCN_ClearModified(GCConsole* c, int id);
uint32_t GCN_ModifiedCount(GCConsole* c);
int GCN_OnChange(GCConsole* c, int id, GCNChangeFn fn, void* userData);
int GCN_CvarId(GCConsole* c, const char* nombre); /* -1 si no existe */

/* despachador único: 0 = línea atendida | -1 = c/linea nula o vacía,
 * o token[0] desconocido (causa SIEMPRE en el log) */
int GCN_Execute(GCConsole* c, const char* linea);

/* log ring: len de la línea i (orden de llegada) | -1 si fuera de rango;
 * out NULL cuenta la longitud sin copiar */
int GCN_LogLine(GCConsole* c, uint32_t i, char* out, uint32_t cap);
void GCN_Log(GCConsole* c, const char* texto); /* prefixa y encola */
const GCNStats* GCN_GetStats(GCConsole* c);

#ifdef __cplusplus
}
#endif
#endif /* GCONSOLE_H */
