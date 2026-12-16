/* gtiles_tiled — cargador de mapas JSON de Tiled (M2-2/R7). API pública. */
#ifndef GTILES_TILED_H
#define GTILES_TILED_H

#include <stddef.h>

typedef struct GTLWorld GTLWorld;

/* Parsea un mapa JSON exportado por Tiled (formato .tmj/.json) y construye
 * un GTLWorld equivalente: capas tilelayer (gids + flips mapeados a las
 * máscaras del módulo), tileset → tiles locales con coords de atlas
 * calculadas (margin/spacing/columns) y propiedades "solid"/"oneway".
 * Solo se toma el PRIMER tileset (contrato: una textura por mundo); los
 * objectgroup/imagelayer se descartan. Sin I/O: el host pasa el texto.
 * Devuelve NULL y escribe `err` (si err!=NULL y errcap>0) ante cualquier
 * JSON inválido, incompleto o con campos ausentes. */
GTLWorld* GTL_FromTiledJson(const char* text, size_t len,
                            char* err, size_t errcap);

#endif /* GTILES_TILED_H */
