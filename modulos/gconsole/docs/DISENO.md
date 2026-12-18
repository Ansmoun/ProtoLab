# gconsole — DISEÑO (puerta 2, ANTES de código)

Ficha de creación §6.10 F2 #9: consola + cvars vivos + 8 comandos base.
Mínimo = buffer de líneas + despachador único + 8 comandos. Techo (OTRA
unidad): autocompletado, historial. gconf es la AUTORIDAD de cvars:
gconsole despacha, no duplica estado.

## 1. API (borrador v0.1.0)

```c
#define GCON_VERSION "gconsole v0.1.0"
#define GCON_BUF      8192  /* bytes del buffer de entrada (fijo) */
#define GCON_SALIDA  16384  /* bytes del buffer de salida (fijo, anillo) */
#define GCON_MAX_ARGS    8  /* tokens por línea (comando + 7) */
#define GCON_MAX_CMD    32  /* comandos registrados (8 base + 24 juego) */
#define GCON_MAX_TOK    63  /* longitud máx de un token */

typedef enum GCONResult {
    GCON_OK = 0,
    GCON_ERR_ARG      = -1, /* argumento inválido (NULL, longitud) */
    GCON_ERR_STATE    = -2, /* Ejecuta sin Init / anidada */
    GCON_ERR_FULL     = -3, /* buffer de entrada/salida sin sitio */
    GCON_ERR_UNKNOWN  = -4  /* línea: ni comando ni cvar (CONTINÚA) */
} GCONResult;

typedef void (*GCONCmdFn)(int argc, char *argv[]); /* argv[0]=comando */

int  GCON_Init(void);                     /* 0 ok; idempotente NO (ERR_STATE) */
void GCON_Shutdown(void);

/* ENTRADA: encola texto (con o sin '\n'; línea incompleta espera resto).
 * Presupuesto POR FRAME: lo que no cabe queda y devuelve ERR_FULL. */
int  GCON_Escribe(const char *texto);

/* DRENA el buffer: ejecuta CADA línea completa contra el despachador.
 * Devuelve líneas ejecutadas (>=0) o error (<0). Una línea con error
 * UNKNOWN se cuenta y CONTINÚA (nunca aborta el drenaje). */
int  GCON_Ejecuta(void);

/* Comandos del juego (los 8 base viven integrados, no se registran). */
int  GCON_Comando(const char *nombre, const char *desc, GCONCmdFn fn);

/* SALIDA: anillo fijo; lo escrito por echo/help/errores. Lectura por
 * línea para el oráculo y el consumidor (gui/editor). */
int  GCON_Salida(char *dst, int cap);     /* vuelca y VACÍA; devuelve bytes */
const char *GCON_UltimaError(void);       /* motivo del último rechazo */

typedef struct GCONStats {                /* frame: reset en Ejecuta NO;
                                           * reset solo en Init */
    uint32_t lineasEjecutadas;
    uint32_t comandos;         /* despachados a callback */
    uint32_t cvars;            /* despachados a gconf (set/get) */
    uint32_t desconocidos;     /* ni comando ni cvar */
    uint32_t erroresArg;       /* línea mal formada (tokenizer) */
    uint32_t descartados;      /* bytes/entradas perdidas por FULL */
    uint64_t lineasTotal;      /* acumulado vida (FUERA de goldens, H2) */
} GCONStats;
const GCONStats *GCON_Stats(void);
```

## 2. Despachador único (orden FIJO, id Tech T1)

Por línea tokenizada (`argc`, `argv[]`, separador espacios, comillas
doble agrupan UN token con espacios — sin escapes):

1. **Comando registrado**: búsqueda en tabla fija (lineal por nombre,
   ≤32 entradas). Si existe → callback + `comandos++`.
2. **Cvar de gconf**: si `argv[0]` es una clave declarada
   (`GC_Id(argv[0]) >= 0`):
   - `argc == 1` → GET: imprime `nombre = valor` en la salida
     (`cvars++`).
   - `argc == 2` → SET: conversión por el TIPO del schema
     (`GC_Type`): int → `GC_SetInt` (strtol), float → `GC_SetFloat`
     (strtod, acepta coma NO — punto), bool → `GC_SetBool` (0/1,
     true/false, on/off, sí/no), str → `GC_SetStr`. El resultado de
     gconf se imprime (`nombre = valor` o el error honesto); el
     RECHAZO de gconf (rango/tipo) NO es error de la consola: se
     imprime y se cuenta como `cvars` (la autoridad ya respondió).
   - `argc > 2` → error de arg contado + mensaje.
3. **Desconocido**: `desconocidos++` + `desconocido: <token>` a la
   salida; la línea SIGUE (GCON_Ejecuta nunca aborta por contenido).

## 3. Los 8 comandos base (integrados)

| Comando | Efecto |
|---|---|
| `echo <texto...>` | imprime el resto de la línea tal cual |
| `help [nombre]` | lista comandos+desc (o la de uno) |
| `list` | lista TODAS las cvars declaradas con tipo y valor vigente |
| `get <cvar>` | imprime nombre/tipo/valor/default/override |
| `set <cvar> <valor>` | ruta explícita de SET (mismo camino que implícito) |
| `reset <cvar>` | `GC_Reset` (vuelve al default del schema) |
| `clear` | vacía el buffer de salida |
| `stats` | imprime GCONStats + GC_GetStats resumidas |

`help` sobre cvar imprime su tipo/rango si el schema lo declaró.

## 4. Estructuras y máquina de estados

Estado estático único, cero malloc tras Init:
- **Entrada**: buffer lineal 8 KB con `n` bytes pendientes; `Escribe`
  añade (recorta con ERR_FULL + `descartados`), `Ejecuta` extrae
  línea a línea hasta '\n' (memmove del resto). Línea máx = 511 bytes
  (más largas se truncan con marca).
- **Salida**: anillo 16 KB; escritura por `salida(...)` con
  conteo de descartes si no cabe (nunca silencio).
- **Tabla de comandos**: fija 32, registro con nombre+desc+fn; duplicado
  = ERR_ARG (no se pisa).
- Máquina: `APAGADO → Init → ESCRIBE/EXECUTA… → Shutdown`. `Escribe`/
  `Ejecuta` sin Init = ERR_STATE. Ejecuta no reentrante (flag).

## 5. Determinismo y verificación (contrato para puertas 4-7)

- **Función pura**: mismo texto de entrada + mismo registro → misma
  transcripción de salida byte a byte. La golden es TEXTO
  (`GT_GoldenText`, `transcripcion_v1.txt`) sin timestamps ni
  acumulativos de vida (H2: `lineasTotal` fuera de la golden).
- **Oráculo** (gtest, estilo gbatch/gdraw): tokenizer (comillas,
  truncamientos, línea de 512), despacho en orden (comando vs cvar vs
  desconocido), los 8 comandos base con salida EXACTA, integración
  gconf (set/get/reset con tipos, clamp vs strict, rechazo impreso no
  aborta), presupuesto por frame (Escribe que no cabe = ERR_FULL +
  descartados; Ejecuta drena TODO lo encolado), errores como valores
  (Init doble, Ejecuta sin Init, comando duplicado), stats exactas.
- **Fuzz 12000 líneas** con MODELO ESPEJO: tokenizer espejo + modelo de
  salida esperada por línea + invariantes por iteración (stats,
  transcripción == modelo byte a byte).
- **Presupuesto duro** (`GT_Budget`): Ejecuta con 64 líneas (mezcla
  set/get/comandos) ≤ 0.10 ms; Escribe de 8 KB ≤ 0.05 ms. ASan ×4 con
  nota (método de la casa).
- **Demo** (puerta 7): sesión de debug determinista (crear schema
  gconf, definir 2 comandos de juego, encolar un guion, drenar) con
  transcripción visible en la captura + H2 ×2 + oráculo de píxeles.

## 6. Límites conscientes (no caben en el mínimo)

- Sin historial ni autocompletado (techo de la ficha, otra unidad).
- Sin exec de archivos (gconf ya tiene ReloadText/TomlFile para eso).
- Sin privilegio/cheats (sin red en F2), sin alias/macros (reentrada),
  sin multi-hilo (decisión de la casa).
- Tabla de comandos lineal (≤32): O(32) por línea es gratis frente al
  presupuesto; hash sería techo si el juego registra cientos.
