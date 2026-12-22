/* gloc — ProtoLab módulo 23: Localización (P-20)
 *
 * Tablas de texto por idioma con recarga en caliente. C99 puro, sin raylib,
 * sin malloc por consulta. DETERMINISTA: las claves se internan en ids
 * estables (el mismo buffer produce los mismos ids siempre) y el texto se
 * consulta CADA frame por id/clave — nunca se guardan punteros, así la
 * recarga en caliente no invalida a nadie (contrato RPG Maker: $data se
 * relee, los consumidores no).
 *
 * Formato de tabla (por idioma, un buffer de texto):
 *   # comentario
 *   clave = valor (UTF-8; los espacios alrededor de = se recortan)
 *   clave = valor multilínea con \n escapado
 * Líneas sin '=' se ignoran (contadas); clave duplicada: gana la última.
 */
#ifndef GLOC_H
#define GLOC_H

#include <stdbool.h>
#include <stdint.h>

typedef struct GLCWorld GLCWorld;

typedef struct GLCConfig {
    uint32_t maxKeys;      /* claves internables (0 => 512)                */
    uint32_t maxLanguages; /* idiomas simultáneos (0 => 8)                 */
} GLCConfig;

GLCWorld* GLC_New(const GLCConfig* cfg);
void      GLC_Free(GLCWorld* w);

/* Carga o RECARGA un idioma desde un buffer de texto. Si el idioma ya
 * existe, sus valores se sustituyen in situ (misma tabla de ids): eso ES la
 * recarga en caliente. Devuelve entradas cargadas o -1 si no cabe. */
int GLC_LoadLanguage(GLCWorld* w, const char* name, const char* buffer);

bool GLC_UnloadLanguage(GLCWorld* w, const char* name);
bool GLC_HasLanguage(GLCWorld* w, const char* name);

/* Idioma activo y idioma de reserva (fallback). Por defecto: el primero
 * cargado. La cadena de consulta es: activo -> fallback -> la clave misma. */
bool        GLC_SetLanguage(GLCWorld* w, const char* name);
bool        GLC_SetFallbackLanguage(GLCWorld* w, const char* name);
const char* GLC_Language(GLCWorld* w);
const char* GLC_FallbackLanguage(GLCWorld* w);

/* ---------------------------------------------------------- consultas */

const char* GLC_Text(GLCWorld* w, const char* key);
const char* GLC_TextOf(GLCWorld* w, const char* lang, const char* key);

/* Formato con argumentos posicionales (v0.2): toma el texto de la clave
 * (idioma activo con fallback) y sustituye cada token {n} (n = 0..9) por
 * args[n], escribiendo en el buffer DEL HOST (sin malloc, sin estado).
 * Determinista: un solo pase de izquierda a derecha. Un token sin argumento
 * ({9} con 3 args) se deja INTACTO; "{0}" literal se escapa con "{{0}}".
 * Devuelve la longitud escrita (sin NUL) o -1 si buffer/args inválidos;
 * truncado con techo cap (siempre termina en NUL si cap > 0). */
int GLC_Format(GLCWorld* w, const char* key, char* out, uint32_t cap,
               const char* const* args, int nargs);

/* Id estable de una clave (la interna si no existía). Válido entre
 * recargas: el texto se vuelve a pedir por id cada frame. */
uint32_t    GLC_Intern(GLCWorld* w, const char* key);
const char* GLC_TextById(GLCWorld* w, uint32_t id); /* NULL si no existe */
const char* GLC_KeyById(GLCWorld* w, uint32_t id);

/* Formato por ID (v0.3): igual que GLC_Format pero resolviendo el texto
 * por id internado (salta la búsqueda de clave en hot loops). Mismas
 * reglas de formato, retorno y truncado. -1 si id inexistente.          */
int GLC_FormatById(GLCWorld* w, uint32_t id, char* out, uint32_t cap,
                   const char* const* args, int nargs);

/* -------------------------------------------------------------- stats */

typedef struct GLCStats {
    uint32_t languages;
    uint32_t keys;            /* claves internadas                        */
    uint32_t entries;         /* entradas del idioma activo               */
    uint32_t misses;          /* consultas caídas al fallback o a la clave */
    uint32_t reloads;         /* recargas en caliente acumuladas          */
    uint32_t ignoredLines;    /* líneas sin '=' ignoradas al parsear      */
} GLCStats;

void GLC_GetStats(GLCWorld* w, GLCStats* out);

#endif /* GLOC_H */
