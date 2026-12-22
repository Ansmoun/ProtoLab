/* gconf_toml — capa TOML de gconf (módulo 17)
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): si existe implementación open-source
 * madura, se ADOPTA y se ADAPTA a la API. Base adoptada: tomlc99 (MIT,
 * vendor/toml.c — un solo .c/.h, C99, cero dependencias). El parser INI
 * propio de GC_ReloadText sigue intacto: TOML es una capa de archivo AÑADIDA,
 * no un reemplazo destructivo (A/B posible en todo momento).
 *
 * Mapeo: clave de primer nivel o "[seccion]" -> "seccion.clave" del schema.
 * Tipos detectados en orden bool -> int -> double -> string; validación,
 * límites, clamp/strict y callbacks de cambio son SIEMPRE de gconf (la base
 * ajena nunca toca estado directamente: pasa por GC_Set*).
 */
#include "gconf.h"
#include "vendor/toml.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void gc_toml_aplicar(const char* nombre, toml_table_t* tab, const char* clave,
                            uint32_t* ok, uint32_t* unknown, uint32_t* bad) {
    int id = GC_Id(nombre);
    if (id < 0) { (*unknown)++; return; }

    toml_datum_t b = toml_bool_in(tab, clave);
    if (b.ok) { GC_SetBool(id, b.u.b != 0); (*ok)++; return; }

    toml_datum_t i = toml_int_in(tab, clave);
    if (i.ok) { GC_SetInt(id, i.u.i); (*ok)++; return; }

    toml_datum_t d = toml_double_in(tab, clave);
    if (d.ok) { GC_SetFloat(id, d.u.d); (*ok)++; return; }

    toml_datum_t s = toml_string_in(tab, clave);
    if (s.ok) { GC_SetStr(id, s.u.s); free(s.u.s); (*ok)++; return; }

    (*bad)++;
}

GCResult GC_ReloadTomlFile(const char* ruta) {
    if (!ruta || !ruta[0]) return GC_ERR_ARG;
    FILE* fp = fopen(ruta, "r");
    if (!fp) return GC_ERR_ARG;

    char errbuf[200];
    toml_table_t* root = toml_parse_file(fp, errbuf, sizeof errbuf);
    fclose(fp);
    if (!root) return GC_ERR_ARG;

    uint32_t ok = 0, unknown = 0, bad = 0;
    int idx = 0;
    const char* clave;
    while ((clave = toml_key_in(root, idx++)) != NULL) {
        toml_table_t* sub = toml_table_in(root, clave);
        if (sub) {
            int j = 0;
            const char* subclave;
            char nombre[GC_MAX_NAME + 1];
            while ((subclave = toml_key_in(sub, j++)) != NULL) {
                snprintf(nombre, sizeof nombre, "%s.%s", clave, subclave);
                gc_toml_aplicar(nombre, sub, subclave, &ok, &unknown, &bad);
            }
        } else {
            gc_toml_aplicar(clave, root, clave, &ok, &unknown, &bad);
        }
    }
    toml_free(root);

    return GC_OK;
}
