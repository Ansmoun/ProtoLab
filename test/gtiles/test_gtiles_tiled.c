/* test_gtiles_tiled — oráculo del cargador JSON Tiled (M2-2/R7).
 * Fixture real de Tiled (../../test/gtiles/fixtures/tiled_plataformas.json):
 *   - capa "suelo": fila 9 sólida completa, bloque con FLIP H en (6..8,4),
 *     tiles sólidos sueltos en (2,7) y (12,7)
 *   - capa "plataformas": one-way en (4..6,3)
 */
#include "gtiles.h"
#include "gtiles_tiled.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails = 0, checks = 0;

#define CHK(cond, msg)                                                  \
    do {                                                                \
        checks++;                                                       \
        if (!(cond)) {                                                  \
            fails++;                                                    \
            printf("FALLO %s (linea %d): %s\n", __func__, __LINE__, msg); \
        }                                                               \
    } while (0)

static char* lee_fixture(const char* ruta, size_t* len)
{
    FILE* f = fopen(ruta, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[n] = 0;
    *len = (size_t)n;
    return buf;
}

static void test_carga_basica(const char* ruta)
{
    size_t len = 0;
    char* txt = lee_fixture(ruta, &len);
    CHK(txt != NULL, "fixture legible");
    if (!txt) return;

    char err[128] = { 0 };
    GTLWorld* w = GTL_FromTiledJson(txt, len, err, sizeof err);
    CHK(w != NULL, err[0] ? err : "mapa Tiled carga");
    if (!w) { free(txt); return; }

    /* dims del mapa: el tile del atlas (0,0) existe tras el lazy-create   */
    CHK(GTL_Tile(w, 1) != NULL, "tile local 1 creado");
    CHK(GTL_Tile(w, 1)->atlasX == 0 && GTL_Tile(w, 1)->atlasY == 0,
        "atlas del tile 1 = (0,0)");
    CHK(GTL_Tile(w, 2) != NULL && GTL_Tile(w, 2)->atlasX == 16,
        "atlas del tile 2 = (16,0)");
    CHK(GTL_Tile(w, 3) != NULL && GTL_Tile(w, 3)->atlasY == 0
        && GTL_Tile(w, 3)->atlasX == 32, "atlas del tile 3 = (32,0)");

    /* propiedades: solid (id 0 y 2) y oneway (id 1)                        */
    CHK(GTL_Tile(w, 1)->solid && !GTL_Tile(w, 1)->oneWay, "tile 1 solid");
    CHK(GTL_Tile(w, 2)->solid && GTL_Tile(w, 2)->oneWay, "tile 2 oneway+solid");
    CHK(GTL_Tile(w, 3)->solid && !GTL_Tile(w, 3)->oneWay, "tile 3 solid");

    /* capa suelo: fila 9 sólida completa                                   */
    for (int x = 0; x < 20; x++)
        CHK(GTL_SolidAt(w, 0, (uint16_t)x, 9), "fila 9 solida");
    CHK(!GTL_SolidAt(w, 0, 15, 5), "celda vacia no solida");

    /* bloque con FLIP H: tile 3 + mascara                                  */
    CHK(GTL_TileAt(w, 0, 7, 4) == 3, "gid con flip resuelve al tile 3");
    CHK((GTL_MaskAt(w, 0, 7, 4) & GTL_FLIP_H) != 0, "FLIP H preservado");

    /* sueltos en y=7                                                        */
    CHK(GTL_TileAt(w, 0, 2, 7) == 3 && GTL_TileAt(w, 0, 12, 7) == 3,
        "tiles sueltos en y=7");

    /* capa plataformas: one-way en (4..6,3)                                 */
    CHK(GTL_TileAt(w, 1, 5, 3) == 2, "gid 2 en capa plataformas");
    CHK(GTL_OneWayAt(w, 1, 5, 3), "one-way detectado");
    CHK(!GTL_OneWayAt(w, 1, 10, 3), "celda vacia no one-way");

    /* colisiones sobre el mapa real                                        */
    GTLRect r = { 32.0f, 150.0f, 12.0f, 4.0f }; /* solapa la fila 9 (y=144) */
    CHK(GTL_SolidRect(w, 0, &r), "SolidRect contra el suelo");

    /* MoveBox con gravedad: el host barre en pasos (16 px) hasta el suelo  */
    float ox = 48.0f, oy = 100.0f;
    uint8_t bloqueos = 0;
    for (int paso = 0; paso < 50 && !(bloqueos & GTL_BLOCK_Y); paso++) {
        bloqueos = GTL_MoveBox(w, 0, &(GTLRect){ ox, oy, 16.0f, 16.0f },
                               0.0f, 4.0f, &ox, &oy);
    }
    CHK((bloqueos & GTL_BLOCK_Y) != 0, "suelo bloquea en Y");
    CHK(oy == 144.0f - 16.0f, "caja aterriza sobre y=144 (aterrizaje=128)");

    /* determinismo del cargador: dos cargas → serialización idéntica       */
    GTLWorld* w2 = GTL_FromTiledJson(txt, len, NULL, 0);
    CHK(w2 != NULL, "segunda carga OK");
    if (w2) {
        uint8_t a[4096], b[4096];
        uint32_t na = sizeof a, nb = sizeof b;
        CHK(GTL_Save(w, a, na, &na) == 0, "save A");
        CHK(GTL_Save(w2, b, nb, &nb) == 0, "save B");
        CHK(na == nb && memcmp(a, b, na) == 0,
            "dos cargas del mismo JSON = bytes idénticos");
        GTL_Free(w2);
    }

    GTL_Free(w);
    free(txt);
}

static void test_errores(void)
{
    char err[128] = { 0 };
    CHK(GTL_FromTiledJson(NULL, 0, err, sizeof err) == NULL, "NULL → NULL");
    CHK(GTL_FromTiledJson("{", 1, err, sizeof err) == NULL && err[0],
        "JSON truncado → NULL con mensaje");
    CHK(GTL_FromTiledJson("[]", 2, err, sizeof err) == NULL,
        "no-objeto → NULL");
    CHK(GTL_FromTiledJson("{\"width\":4,\"height\":4}", 20, err, sizeof err)
        == NULL, "sin tileset → NULL");
}

int main(void)
{
    test_carga_basica("../../test/gtiles/fixtures/tiled_plataformas.json");
    test_errores();

    printf("gtiles_tiled oráculo: %d checks, %d fallos\n", checks, fails);
    return fails ? 1 : 0;
}
