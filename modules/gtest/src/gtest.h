/* gtest.h — framework de verificación de la casa (ProtoLab, F0 #2).
 *
 * Una API para TODOS los oráculos de ProtoLab: checks exactos,
 * goldens byte a byte, fuzz determinista por semilla y presupuestos
 * con límite duro. Un check fallido CONTABILIZA (jamás exit()); el
 * proceso decide al final con GT_ExitCode().
 *
 * Contratos (roadmap §4.2): C99, determinismo (cero reloj en la
 * lógica de verificación), sin malloc en checks, errores como valores.
 */
#ifndef GTEST_H
#define GTEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct GTTester GTTester;

/* ---------------------------------------------------------- ciclo de vida */

GTTester* GT_New(const char* name);
void      GT_Free(GTTester* t);

/* ----------------------------------------------------------------- checks */

/* genérico: fmt estilo printf describe qué se esperaba */
void GT_Check(GTTester* t, bool cond, const char* fmt, ...);
void GT_CheckEqU64(GTTester* t, uint64_t got, uint64_t want, const char* message);
void GT_CheckEqI64(GTTester* t, int64_t got, int64_t want, const char* message);
/* near SOLO para float y SIEMPRE con eps explícito */
void GT_CheckEqF64(GTTester* t, double got, double want, double eps,
                   const char* message);
/* memcmp exacto byte a byte */
void GT_CheckBytes(GTTester* t, const void* got, const void* want,
                   size_t n, const char* message);

/* ------------------------------------------------------- golden (puerta) */

/* GT_UPDATE_GOLDEN=1 en el entorno: escribe el archivo y pasa.
 * Sin la variable: compara byte a byte; difiere = fallo con el
 * primer offset divergente. */
void GT_Golden(GTTester* t, const char* path, const void* data, size_t n);
/* mismo protocolo para reportes de texto (sin NUL final en la
 * comparación: se compara lo emitido) */
void GT_GoldenText(GTTester* t, const char* path, const char* texto);

/* ----------------------------------------------------- fuzz determinista */

/* fn devuelve 0 = caso ok, != 0 = código de fallo.
 * LCG32 propio: la iteración i consume dos números (a, b) → los mismos
 * casos para la misma (semilla, iteraciones). iteraciones < 10000 es
 * FALLO por diseño (la casa exige >= 10k). */
typedef int (*GTFuzzFn)(uint32_t caso, uint32_t a, uint32_t b, void* ud);
void GT_Fuzz(GTTester* t, const char* name, uint32_t seed,
             uint32_t iteraciones, GTFuzzFn fn, void* ud);

/* ------------------------------------------------------ presupuesto duro */

/* SOLO para medir (CLOCK_MONOTONIC); jamás en la lógica verificada. */
double GT_NowMs(void);
/* medido > limite => check fallido (el presupuesto es un test). */
void GT_Budget(GTTester* t, const char* name, double measured_ms,
               double limite_ms);

/* -------------------------------------------------- comparación de runs */

/* FNV-1a 64: hash del estado serializado de una run; dos runs con el
 * mismo hash y mismo tamaño son la misma run a efectos de la casa. */
uint64_t GT_Hash(const void* data, size_t n);
void GT_CheckEqHash(GTTester* t, uint64_t h1, uint64_t h2, const char* message);

/* ------------------------------------------------------- reporte y salida */

uint32_t GT_Passed(const GTTester* t);
uint32_t GT_Failed(const GTTester* t);
/* línea canónica del reporte unificado:
 *   "<nombre>: <passed> checks, <failed> fallos"          */
void GT_Summary(const GTTester* t);
int  GT_ExitCode(const GTTester* t);   /* 0 verde, 1 con fallos */

#endif /* GTEST_H */
