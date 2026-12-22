/* gassets_gpk — puente fino gassets (28) × gpack (25): HOST GPK v0.2
 *
 * Monta paquetes GPK1 (gpack) como FUENTES de assets para el pipeline
 * (gassets). Orden de resolución: el ÚLTIMO montado gana (semántica de
 * parche: el mod pisa la base, como rodir sobre basedir en Xash3D,
 * ficha X20). La importación es EXPLÍCITA: GA_GPK_Import busca el nombre
 * del asset en las fuentes (última primero) y lo publica en gassets
 * (versión++, suciedad transitiva por el manifiesto). Sin malloc en
 * import (la tabla de fuentes es fija); los bytes los copia GA_Publish
 * a su arena. Solo APIs públicas de ambos módulos.
 */
#ifndef GASSETS_GPK_H
#define GASSETS_GPK_H

#include "gassets.h"
#include "gpack.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GAGPK_MAX_SOURCES 8   /* fuentes montadas (fijas, sin malloc) */

/* Registra un paquete montado (GPK_Mount del host) como fuente.
 * 0 = ok, -1 = sin hueco, -2 = pack nulo. La última fuente montada
 * tiene prioridad en la resolución. */
int GA_GPK_RegisterSource(const GPKPack *pack);

/* Número de fuentes registradas. */
int GA_GPK_SourceCount(void);

/* Vacía la lista de fuentes (nueva sesión / nuevo mundo). */
void GA_GPK_ResetSources(void);

/* Importa el asset (por su NOMBRE registrado en gassets) desde las
 * fuentes, última primero. 0 = publicado (versión nueva, sucio);
 * GA_ERR_NOT_FOUND = el nombre no está en ninguna fuente;
 * GA_ERR_ARG = id malo / módulos no iniciados. */
int GA_GPK_Import(int assetId);

/* ¿En qué fuente está el nombre del asset? Índice de fuente (0 = la
 * primera montada) o -1 si no está. */
int GA_GPK_WhereIs(int assetId);

#ifdef __cplusplus
}
#endif

#endif /* GASSETS_GPK_H */
