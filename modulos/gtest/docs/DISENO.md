# gtest — DISEÑO (puerta 2, escrito ANTES del código)

Framework de verificación de la casa (roadmap §6.10 #2, fase F0).
C99 puro, sin dependencias, sin malloc en checks. Un solo propósito:
que TODOS los oráculos de ProtoLab se escriban igual y su reporte sea
comparable entre módulos y entre pares auditores.

## API pública (contrato final)

```c
typedef struct GTTester GTTester;          /* opaco */

/* ciclo de vida */
GTTester* GT_New(const char* nombre);      /* "gpack oráculo" etc.     */
void      GT_Free(GTTester* t);

/* checks (contabilizan; jamás exit()) */
void GT_Check(GTTester* t, bool cond, const char* fmt, ...); /* genérico */
void GT_CheckEqU64(GTTester* t, uint64_t got, uint64_t want, const char* que);
void GT_CheckEqI64(GTTester* t, int64_t  got, int64_t  want, const char* que);
void GT_CheckEqF64(GTTester* t, double got, double want, double eps, const char* que);
void GT_CheckBytes(GTTester* t, const void* got, const void* want,
                   size_t n, const char* que);           /* memcmp exacto */

/* golden byte a byte: escribe (GT_UPDATE_GOLDEN=1) o compara */
void GT_Golden(GTTester* t, const char* ruta, const void* datos, size_t n);
/* reporte legible del golden (texto): mismo contrato */
void GT_GoldenText(GTTester* t, const char* ruta, const char* texto);

/* fuzz determinista: misma semilla → mismos casos; mínimo 10k por defecto */
typedef int (*GTFuzzFn)(uint32_t caso, uint32_t a, uint32_t b, void* ud);
/* la fn devuelve 0 = ok, != 0 = fallo (código) */
void GT_Fuzz(GTTester* t, const char* nombre, uint32_t semilla,
             uint32_t iteraciones, GTFuzzFn fn, void* ud);

/* presupuesto con límite duro: superarlo = check fallido */
double GT_NowMs(void);                      /* solo para MEDIR, nunca lógica */
void GT_Budget(GTTester* t, const char* nombre, double medido_ms,
               double limite_ms);

/* comparación de runs (techo): hash FNV-1a 64 del estado serializado */
uint64_t GT_Hash(const void* datos, size_t n);
void GT_CheckEqHash(GTTester* t, uint64_t hashRun1, uint64_t hashRun2,
                    const char* que);

/* reporte unificado + salida */
uint32_t GT_Passed(const GTTester* t);
uint32_t GT_Failed(const GTTester* t);
void GT_Summary(const GTTester* t);         /* "NOMBRE: P checks, F fallos" */
int  GT_ExitCode(const GTTester* t);        /* 0 verde, 1 con fallos        */
```

## Estructuras de datos (contexto real, no el opaco del header)

```c
struct GTTester {
    char     nombre[64];
    uint32_t passed, failed;
    uint32_t grupos;          /* grupos registrados (fuzz/budget/golden) */
};
```

Sin arrays dinámicos: cada fallo se IMPRIME en el momento (stdout,
una línea `FALLO: ...`), el contexto solo acumula contadores. Los
reportes grandes viven en los logs del módulo, no en RAM.

## Máquina de estados / flujo

1. `GT_New` → contadores a 0.
2. Checks/`GT_Fuzz`/`GT_Budget`/`GT_Golden` → cada unidad suma a passed
   o failed e imprime su línea; ningún check lanza ni sale.
3. `GT_Summary` imprime la línea canónica del reporte unificado:
   `<nombre>: <passed> checks, <failed> fallos`.
4. `GT_ExitCode` → 0/1; el `main` del oráculo devuelve eso.

## Golden: protocolo exacto

- `GT_UPDATE_GOLDEN=1` en el entorno → escribe el archivo nuevo y el
  check pasa (el par revisa el diff del golden en el commit).
- Sin la variable → lee y compara byte a byte; si difiere: fallo con
  primer offset divergente + tamaño esperado vs real.
- Golden de texto (`GT_GoldenText`): mismo protocolo para reportes.

## Fuzz: protocolo exacto

- LCG32 propio (`s = s*1664525 + 1013904223`), la iteración i consume
  DOS números del generador → `a`, `b` deterministas por (semilla, i).
- `iteraciones < 10000` = check fallido por diseño (la casa exige
  ≥10k; el mínimo no es negociable y el framework lo vigila).
- Cada iteración con fn != 0 cuenta como fallo con nombre de caso
  `nombre[<i>] (a,b) → código`; se imprimen máximo 8 fallos (los
  primeros) para no inundar el log.

## Presupuesto: protocolo exacto

- `GT_NowMs` usa `CLOCK_MONOTONIC` (solo medición, jamás lógica).
- `GT_Budget` falla si `medido > limite`; el README de cada módulo
  cita el número con fecha; el límite duro queda en el oráculo.

## Errores y límites

- Argumentos NULL de `t` en un check: ignorados (no crashea el runner).
- `GT_Golden` sin permiso de escritura: fallo contabilizado, rc 1.
- Máximo de grupos: sin límite duro (contadores u32).
- Qué NO hace gtest: no descubre tests, no paraleliza (eso es gci),
  no enlaza con el código bajo prueba (cada módulo lo llama), no
  compara capturas de píxeles (eso es el oráculo visual del módulo).

## Determinismo

- Cero lectura de reloj en decisiones; `GT_NowMs` solo alimenta el
  número que se COMPARA contra el límite.
- Fuzz y hashes: funciones puras de sus entradas.
- `GT_Fuzz` con la misma semilla e iteraciones produce EXACTAMENTE los
  mismos casos → dos runs del mismo oráculo son byte a byte iguales.
