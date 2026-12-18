# gconsole — DISEÑO (puerta 2, catálogo §6.10 F0 #9)

Contrato verificable del módulo. El PORQUÉ vive en `docs/REFERENCIAS.md`;
la fuente de verdad de la API es `src/gconsole.h`. Escrito ANTES del
código de la unidad F0 (testamento: docs antes que código).

## Objetivo del roadmap (§6.10 F1)

"gconsole: `~` abre consola, cvars de gconf vivos, comandos básicos
(tp, spawn, reload, budget)". El núcleo F0 es C99 headless: registro de
cvars + comandos + despachador único + log ring, sin I/O ni render. La
capa `~`/render es F1 (raylib); el puente a gconf es F1 SOLO por API
pública (GC_Id/GC_OnChange).

## API pública (`src/gconsole.h`)

- Vida: `GCN_Init(GCConsole* c)` — capacidades fijas por `-D`:
  `GCN_MAX_CVARS` 256, `GCN_MAX_CMDS` 64, `GCN_LOG_LINES` 128,
  `GCN_LOG_LINE` 96, `GCN_MAX_TOKENS` 15, `GCN_NAME_MAX` 31.
- Cvars:
  - `GCN_CvarRegister(c, nombre, defectoTexto, flags) → id | -1`
    (duplicado / sin espacio / nombre vacío o > GCN_NAME_MAX).
  - `GCN_Get(c, id) → const char* | NULL`; `GCN_Set(c, id, valor) →
    0 | -1` (id inválido, flag READONLY, CHEAT sin `cheats` activado).
    Set MARCA `modified` y dispara el callback de cambio registrado.
  - `GCN_GetInt/GetFloat/GetBool(c, id, defecto)` (strto* deterministas,
    sin locale: C locale fijo por contrato), `GCN_IsModified(c, id)`,
    `GCN_ClearModified(c, id)`, `GCN_ModifiedCount(c)`.
  - Callback: `GCN_OnChange(c, id, fn, userData) → 0 | -1` (un callback
    por cvar; fn(id, userData) DESPUÉS de aplicar el valor).
  - Flags: `GCN_F_READONLY` (no Set), `GCN_F_CHEAT` (no Set sin haber
    registrado el cvar "cheats" en 1).
- Comandos: `GCN_CmdRegister(c, nombre, fn, userData) → id | -1`
  (mismo rechazo); `GCN_CmdCount(c)`.
- Ejecución: `GCN_Execute(c, linea) → 0 | -1` (c o linea NULL/vacía).
  Tokeniza (espacios, máx 15 tokens), despacha: si token[0] es cvar →
  1 token: log `cvar nombre = valor`; 2+ tokens: Set + log
  `cvar nombre <- valor` (o `err: readonly` / `err: cheat`); si es
  comando → fn(tokenCount, tokens, userData) + log `cmd nombre (n
  tokens)`; si no es ni lo uno ni lo otro → log `err: desconocido
  nombre` y -1.
- Log ring FIFO: `GCN_Log(c, texto)` escribe una línea prefixada;
  `GCN_LogCount(c)`, `GCN_LogLine(c, i, out, cap) → len | -1` (i en
  orden de llegada, con sobrescritura contable: `GCN_LogDropped(c)`).
- Stats: `GCN_GetStats(c) → GCNStats{executes, cvarSets, cmdCalls,
  unknowns, logDropped}`.

## Máquina de estados

1. Init: tablas vacías, `cheats=0` interno, ring vacío.
2. Registro: nombre copiado, defecto copiado, modified=0.
3. Execute: tokeniza en un buffer fijo del frame (sin malloc), despacha
   cvar→comando→error, cada resultado produce UNA línea de log.
4. El log ring escribe en orden de llegada; si no cabe la línea se
   trunca a GCN_LOG_LINE-1 (sin cortar UTF-8 a la mitad no hay: F0 es
   ASCII de la casa); si el ring está lleno se descarta la línea MÁS
   VIEJA y sube logDropped (nunca se bloquea).

## Códigos de error

-1 = argumentos nulos, sin espacio, duplicado, nombre inválido, id
inválido, readonly/cheat, línea desconocida. Todo rechazo de Execute
REGISTRA su causa en el log (la consola nunca calla).

## Determinismo

- Tokenizador propio sin locale (split por ' ' literal, tokens sin
  vacíos); misma línea = mismos tokens = mismo despacho = mismas líneas
  de log. Gemelos memcmp sobre el log completo (volcado de las
  LOG_LINES líneas en orden de llegada).
- strto* reemplazados por parseo propio entero/float sin locale.
- Prohibido `-ffast-math` para el parseo float (IEEE-754).

## Límites y presupuesto

- 256 cvars, 64 comandos, 128 líneas de log de 96 chars, 15 tokens por
  línea (compilables con -D).
- Presupuesto: registro de 256 cvars + 64 comandos + 1000 Execute de
  línea corta ≤ 1.00 ms (GT_Budget, medido, fecha en ESTADO.md); ×4
  bajo sanitizers.

## Compile-out

`-DGCN_DISABLED`: stubs que devuelven -1/0/NULL según firma; ghost test.
