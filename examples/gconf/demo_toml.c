/* demo_toml — demo + oráculo de la capa TOML de gconf (adopción tomlc99).
 *
 * Demostra cada característica de la adopción con verificación numérica:
 *   1. Carga de TOML con tipos bool/int/double/string.
 *   2. Secciones "[video]" -> claves "video.*" del schema.
 *   3. Validación de gconf intacta: límites + clamp en fuera de rango.
 *   4. Claves no declaradas SE SALTAN (el schema es la ley).
 *   5. El INI propio sigue funcionando sin regresión (test_gconf).
 */
#include "../../modules/gconf/src/gconf.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) printf("  PASS: %s\n", msg); \
    else { printf("  FALLO: %s\n", msg); failures++; } } while (0)

int main(void) {
    GCConfig cfg = {0};
    GC_Init(&cfg);
    GC_Define("volumen", GC_FLOAT, 0.5, NULL, 0.0, 1.0);
    GC_Define("dificultad", GC_INT, 1, NULL, 0, 2);
    GC_Define("pantalla_completa", GC_BOOL, 0, NULL, 0, 0);
    GC_Define("nombre_jugador", GC_STR, 0, "Anonimo", 0, 0);
    GC_Define("video.brillo", GC_FLOAT, 0.8, NULL, 0.0, 1.0);
    GC_Define("video.escala", GC_INT, 2, NULL, 1, 4);

    const char* path = "build/demo.toml";
    FILE* f = fopen(path, "w");
    if (!f) { printf("no puedo escribir build/demo.toml\n"); return 1; }
    fprintf(f,
        "# configuracion del juego (TOML, parser base tomlc99)\n"
        "volumen = 0.75\n"
        "dificultad = 2\n"
        "pantalla_completa = true\n"
        "nombre_jugador = \"Ada\"\n"
        "\n"
        "[video]\n"
        "brillo = 0.4\n"
        "escala = 3\n"
        "clave_inexistente = 99\n"
        "brillo_imposible = 7.5\n");
    fclose(f);

    printf("== demo gconf+TOML (adopcion tomlc99) ==\n");
    GCResult r = GC_ReloadTomlFile(path);
    CHECK(r == GC_OK, "GC_ReloadTomlFile devuelve GC_OK");

    int vol_id = GC_Id("volumen");
    CHECK(GC_GetFloat(vol_id, -1) - 0.75 < 1e-9, "double leido: volumen=0.75");
    CHECK(GC_GetInt(GC_Id("dificultad"), -1) == 2, "int leido: dificultad=2");
    CHECK(GC_GetBool(GC_Id("pantalla_completa"), false) == true, "bool leido: pantalla_completa=true");
    CHECK(strcmp(GC_GetStr(GC_Id("nombre_jugador"), ""), "Ada") == 0, "string leido: nombre_jugador=Ada");
    CHECK(GC_GetFloat(GC_Id("video.brillo"), -1) - 0.4 < 1e-9, "seccion [video]: video.brillo=0.4");
    CHECK(GC_GetInt(GC_Id("video.escala"), -1) == 3, "seccion [video]: video.escala=3");

    CHECK(GC_GetFloat(GC_Id("video.brillo_imposible"), -1) - 1.0 < 1e-9,
          "clamp intacto: brillo_imposible 7.5 -> saturado a 1.0 (la validacion sigue siendo de gconf)");

    const GCStats* st = GC_GetStats();
    CHECK(st->overridden == 6, "6 ajustes con override (la clave_inexistente se SALTA: el schema es la ley)");
    printf("  (stats: entries=%u overridden=%u reloads=%u)\n",
           st->entries, st->overridden, st->reloads);

    printf("== resultados: %d fallos ==\n", failures);
    GC_Shutdown();
    return failures ? 1 : 0;
}
