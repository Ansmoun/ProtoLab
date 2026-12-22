/* gpack — ProtoLab módulo 25: Empaquetado del Juego (P-11)
 *
 * Formato de paquete GPK1: cabecera versionada + tabla de entradas
 * (nombre, offset, tamaño) + blob de datos alineado a 16. Constructor
 * (in-memory, orden determinista) y lector zero-copy (las consultas
 * devuelven punteros DENTRO del buffer montado, como FileAccessMemory).
 * C99 puro, sin malloc por consulta.
 *
 * Fusión (docs/ENGINE.md): Godot (.pck v2: tabla al final, alineación,
 * remap), Defold (archivos en arpa, mounts), LÖVE (.love = zip montable).
 */
#ifndef GPACK_H
#define GPACK_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct GPKBuilder GPKBuilder;
typedef struct GPKPack GPKPack;

/* ----------------------------------------------------------- constructor */

GPKBuilder* GPKB_New(void);
void        GPKB_Free(GPKBuilder* b);

/* Añade un archivo (nombre sin '/', max 255 bytes; datos copiados).
 * 0 = ok, -1 = inválido, -2 = sin memoria. Duplicado: rechazado.         */
int GPKB_Add(GPKBuilder* b, const char* name, const void* data, uint32_t size);

/* Escribe el paquete a un FILE (little-endian, entradas ordenadas por
 * nombre, datos alineados a 16). 0 = ok.                                 */
int GPKB_Write(GPKBuilder* b, FILE* out);

/* Tamaño final del paquete sin escribirlo. */
uint32_t GPKB_TotalSize(GPKBuilder* b);

/* ---------------------------------------------------------------- lector */

/* Monta un paquete desde un buffer DEL HOST (zero-copy: los datos no se
 * copian). NULL si la cabecera no es válida o el buffer queda corto.     */
GPKPack*    GPK_Mount(const void* buf, uint32_t size);
void        GPK_Unmount(GPKPack* p);

uint32_t    GPK_Count(const GPKPack* p);
const char* GPK_Name(const GPKPack* p, uint32_t i); /* SIN NUL final       */
uint32_t    GPK_NameLen(const GPKPack* p, uint32_t i);
uint32_t    GPK_Size(const GPKPack* p, uint32_t i);
const void* GPK_Data(const GPKPack* p, uint32_t i); /* dentro del buffer  */

/* Búsqueda binaria por nombre (la tabla está ordenada). -1 si no está.   */
int32_t GPK_Find(const GPKPack* p, const char* name);

/* Búsqueda por PREFIJO (v0.3): índice de la PRIMERA entrada cuyo nombre
 * empieza por prefix[0..len) (la tabla está ordenada), -1 si no hay
 * ninguna. El prefijo vacío (len 0) devuelve 0 si hay entradas. Con la
 * tabla ordenada, el rango completo se enumera desde el índice retornado
 * mientras GPK_Name(i) siga empezando por el prefijo.                  */
int32_t GPK_FindPrefix(const GPKPack* p, const char* prefix, uint32_t len);

/* ------------------------------------------------- integridad (v0.2) */

/* Versión del formato montado: 1 = GPK1 sin checksums, 2 = GPK2 con
 * FNV-1a de 32 bits por entrada. 0 si args malos.                        */
uint32_t GPK_Version(const GPKPack* p);

/* FNV-1a de 32 bits (offset basis 2166136261, primo 16777619): la misma
 * función que el constructor guarda por entrada; disponible al host para
 * verificar blobs sueltos.                                               */
uint32_t GPK_Fnv1a(const void* data, uint32_t size);

/* Checksum ALMACENADO de la entrada i (0 si GPK1 o args malos).          */
uint32_t GPK_Checksum(const GPKPack* p, uint32_t i);

/* Verificación íntegra del paquete montado: recalcula el FNV-1a de cada
 * entrada y la compara con la almacenada. 0 = íntegro; n>0 = primera
 * entrada corrupta (índice+1); -1 = args malos; 0 si GPK1 (sin checksums
 * que verificar: el host decide con GPK_Version).                        */
int GPK_Verify(const GPKPack* p);

/* -------------------------------------------------------------- errores */

const char* GPK_StrError(int code); /* códigos negativos de las APIs      */

#endif /* GPACK_H */
