# gconsole — DISEÑO (puerta 2, ficha de creación catálogo §6.10 #9)

Contrato verificable ANTES del código. Todo lo de aquí se prueba con
números en la puerta 4 o se marca NO-objetivo.

## Modelo

- **Buffer de texto fijo (8192 bytes)**: `GCO_Exec(texto)` AÑADE al
  final; `GCO_InsertText(texto)` inserta AL FRENTE (X17: lo compuesto
  se re-ejecuta antes que lo pendiente). El buffer guarda texto crudo
  sin separar líneas; `GCO_Drain()` lo drena LÍNEA a LÍNEA (`\n`,
  aceptando `\r\n` como un solo corte). Un añadido que no cabe se
  TRUNCA con contador exacto (`stats.bytesDropped`) — nunca desborde.
  Drenar el buffer vacío es un no-op correcto (devuelve 0).
- **Tokenizer en la frontera del drain**: cada línea se parte en
  tokens: hasta 15 tokens, cada uno ≤ 63 chars (los que exceden se
  truncan con contador `stats.tokensTruncated`); comillas dobles
  agrupan un token con espacios (sin escapes — contrato de la era);
  el resto de la línea tras el token 15 se cuenta en
  `stats.argsDropped`. Tokens modifican NADA fuera de su ejecución.
- **Despachador único (T1, orden FIJO)**: primera palabra →
  1) cvar registrada: 1 token = IMPRIME `nombre es valor` al anillo;
     2 tokens = SET por la cadena de gates;
  2) comando registrado: callback `fn(argc, argv, ud)` con argv[0] =
     el nombre; el callback solo imprime y toca cvars por API —
     jamás llama a Drain (re-entrada prohibida: `GCO_Drain` en curso
     hace que Exec devuelva `GCO_ERR_REENTRANT` contado);
  3) desconocido: imprime `unknown: <token>` y cuenta
     `stats.unknownLines`. El orden cvar→comando se verifica con un
     nombre registrado en AMBAS tablas (gana cvar — contrato).
- **Cvars vivas (tabla fija 64)**: nombre ≤ 31 (truncado registrado),
  valor string canónico ≤ 47, default, flags, callback de cambio
  opcional. Cadena de gates (X9): nombre inexistente → `ERR_NOT_FOUND`
  (sin auto-registro); `GCO_CVAR_ROM` → `ERR_ROM` y no cambia; valor
  NULL o "" → RESET al default; valor nuevo → callback UNA vez con
  (viejo, nuevo) y bitmask `GCO_ModifiedFlags()`. Caché numérica
  actualizada en el mismo set: `GCO_CvarInt/Float` leen la caché con
  parseo determinista (strtol/strtod, sin locale).
- **LATCH (X17)**: `GCO_CVAR_LATCH` guarda `latched` SIN tocar el
  valor vivo; `GCO_ApplyLatched()` aplica todas las latch pendientes
  (con callback y bitmask por cada una, en orden id ASC) y devuelve
  cuántas aplicó. Set de una latch NO dispara callback (solo
  `ApplyLatched`).
- **8 comandos base registrados en Init** (orden id = este orden):
  `echo` (argv[1..] al anillo), `set` (cvar 2 tokens vía gates),
  `toggle` (cvar bool/int alterna 0↔1), `listCvars` (una línea por
  cvar, id ASC: `nombre valor flags`), `listCmds` (id ASC: `nombre
  desc`), `help` (`help <nombre>` imprime desc de comando o cvar,
  sin argumento lista las 2 tablas), `clear` (resetea el ANILLO de
  salida, no el buffer), `stats` (imprime contadores de sesión).
- **Anillo de salida fijo (128 líneas × 79 chars + \0)**: `GCO_Print`
  añade (partiendo en líneas si excede; línea > 78 chars se trunca
  con contador); anillo lleno SOBREESCRIBE la más vieja y cuenta
  `stats.outputOverwritten`. Lectura por índice estable:
  `GCO_OutputGet(i, out)` con i=0 = más vieja VIVA; `GCO_OutputCount`
  da cuántas hay. Sin punteros expuestos: el consumidor copia.
- **Ciclo de vida**: `GCO_Init` resetea TODO (tablas, buffer, anillo,
  latch, contadores) — el estado NO sobrevive al ciclo (regresión
  OMEGA de gmesh/ganim, verificada en oráculo con Init→Shutdown→Init
  y salida idéntica a la primera vez). `GCO_Shutdown` borra
  callbacks colgantes. Doble Init es no-op contado (`badCalls`).
- **Contadores de sesión** (`stats`): acumulativos — FUERA del
  golden byte a byte (lección OMEGA), verificados con checks
  exactos separados.

## API pública (contrato — src/gconsole.h)

```c
#define GCO_VERSION "gconsole v0.1.0"
typedef enum GCOResult {
    GCO_OK=0, GCO_ERR_ARG=-1, GCO_ERR_FULL=-2, GCO_ERR_NOT_FOUND=-3,
    GCO_ERR_DUP=-4, GCO_ERR_ROM=-5, GCO_ERR_REENTRANT=-6
} GCOResult;
typedef enum GCOFlags {
    GCO_CVAR_NONE=0, GCO_CVAR_ROM=1, GCO_CVAR_LATCH=2
} GCOFlags;
typedef void (*GCO_CmdFn)(int argc, char** argv, void* ud);
typedef void (*GCO_CvarFn)(const char* nombre, const char* viejo,
                           const char* nuevo, void* ud);
void  GCO_Init(void);
void  GCO_Shutdown(void);
GCOResult GCO_CmdAdd(const char* nombre, GCO_CmdFn fn, const char* desc, void* ud);
GCOResult GCO_CvarAdd(const char* nombre, const char* def, unsigned flags,
                      const char* desc, GCO_CvarFn fn, void* ud);
GCOResult GCO_CvarSet(const char* nombre, const char* valor);
const char* GCO_CvarGet(const char* nombre);   /* NULL si no existe */
int32_t     GCO_CvarInt(const char* nombre);
float       GCO_CvarFloat(const char* nombre);
unsigned    GCO_ModifiedFlags(void);           /* bit i = cvar id i tocada */
int         GCO_ApplyLatched(void);
void        GCO_Exec(const char* texto);
void        GCO_InsertText(const char* texto);
int         GCO_Drain(void);                   /* líneas ejecutadas */
void        GCO_Print(const char* texto);
int         GCO_OutputCount(void);
bool        GCO_OutputGet(int i, char out[80]);
int32_t     GCO_Stat(int cual);                /* contadores de sesión */
int         GCO_DumpState(char* buf, int cap); /* estado vivo parseable */
```

- `GCO_DumpState` escribe el ESTADO VIVO determinista (cvars id ASC
  `nombre=valor|flags`, buffer pendiente entre marcadores, anillo id
  ASC, latch pendientes) — texto parseable línea a línea, golden con
  `GT_GoldenText`. Sin contadores acumulativos dentro.
- Sin malloc en todo el módulo; sin reloj (no lo necesita: ninguna
  ruta depende del tiempo — el drenaje es por llamada, no por frame).

## Presupuestos (límite duro, medidos en puerta 5 con GT_Budget)

- `GCO_Drain` de 16 líneas triviales (echo de 2 tokens): ≤ 0.05 ms.
- `GCO_CvarSet` aceptado con callback: ≤ 0.005 ms.
- Bajo `__SANITIZE_ADDRESS__` el límite se relaja ×4 con nota impresa
  (precedente goctree/texturas de la casa).

## Verificación (puerta 4)

- **Oráculo gtest (~60 checks, rango OMEGA 39–78)**: tokenizer
  (comillas, truncado de token y de args, `\r\n`), orden de despacho
  (cvar gana sobre comando con el MISMO nombre; 1 token imprime, 2
  setean), gates de cvar (ROM rechaza, NULL/"" resetea a default con
  callback (viejo=default,nuevo=default), NOT_FOUND sin auto-curar),
  LATCH (no aplica hasta ApplyLatched; Apply aplica en id ASC una vez
  cada una), bitmask modified exacto, truncado del buffer con
  `bytesDropped` exacto, InsertText al frente (orden FIFO verificado
  con marcadores), anillo (wrap sobrescribe la más vieja; clear
  resetea conteo), re-entrada rechazada, doble Init no-op, reset
  total Init/Shutdown/Init idéntico (regresión), determinismo del
  dump (`GT_GoldenText` ×2), contadores exactos FUERA del golden.
- **Fuzz (GT_Fuzz, 20000 casos)**: secuencias pseudoaleatorias de
  Exec/Set/CvarAdd/CmdAdd/ApplyLatched/Drain contra MODELO ESPEJO
  independiente (misma semántica reimplementada en el test); H2 ×2
  por iteración EXCLUYENDO contadores (lección OMEGA) + invariante:
  mismo caso → mismo dump estado vivo.
- **Goldens**: `consola_estado_v1.txt` (dump tras secuencia fija) y
  `fuzz_consola_v1.txt` (dump final del fuzz), regen ×2 idénticas.
- **Presupuesto**: GT_Budget con medición real (min de 1000 tandas).
- **ASan+UBSan** sobre oráculo + fuzz + demo: 0 errores.

## Demo (puerta 7)

- **Headless autónoma C99 puro** (sin raylib/X11/zlib): transcripta
  una sesión fija (sets, toggles, latch, desconocidos, buffer lleno,
  wrap del anillo) → `--auto` corre N fases con checks internos y
  H2 ×2 del dump final byte a byte; escribe `ultima_corrida.log`.
- **Salida**: dump de estado final + sesión impresa a stdout —
  determinista, sin colores ni hora del muro.

## NO-objetivo (esta unidad)

- Autocompletado e historial (techo), alias/exec de archivos,
  persistencia, puente gconf, hilos y señales.
