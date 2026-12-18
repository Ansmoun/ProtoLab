# gconsole — REFERENCIAS (puerta 1, catálogo §6.10 F0 #9)

Qué se estudió, qué se adopta, qué se descarta y por qué. Sin transcripción
de código. Fichas del cuartel (`Central-/ordenes/ProtoLab/rescate/fichas/`).

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gconsole |
|---|---|---|
| `idtech/alfa-T1-cvar-consola.md` (id Tech 3: cvar.c 906 l. + cmd.c 715 l., lectura-concepto) | cvars con FLAGS de semántica, buffer de consola estático, despachador ÚNICO cvar→comando | SÍ el corazón del F0: toda variable se REGISTRA con nombre + defecto + flags; la consola encola TEXTO (línea a línea) y lo despacha por frame: primero cvar (set/get), luego comando registrado. Despachador único compartido por todas las capas. Buffer estático con presupuesto fijo (ring de líneas, sin malloc). |
| `idtech/alfa-T1-cvar-consola.md` | bitmask de clase de modificación + latch | SÍ la mitad barata: flag `modified` por cvar + consulta (el consumidor sabe QUÉ cambió sin recorrer todo); el LATCH (aplicación diferida en frontera de subsistema) queda para F1 (necesita consumidores reales que latching). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el contrato duro: la MISMA secuencia de `Execute` produce el MISMO log byte a byte (tokenizador determinista sin locale, sin azar); gemelos memcmp + golden del digest del log. |
| `defold/bravo-D18-log.md` | log como módulo con nivel | Concepto (formato de línea prefixado); gconsole no depende de glog: su ring de líneas ES el log de la consola (el buffer de Quake), prefixado con el tipo (`cvar`/`cmd`/`err`). |
| `verificacion/*` | práctica de la casa | Oráculo gtest: checks contabilizados, fuzz determinista con modelo espejo (techo de cvars/comandos/lineas del ring, tokenizador), golden byte a byte, presupuesto GT_Budget. |

## Base vendored

Ninguna. C99 puro: tokenizador propio (split por espacios, máx
`GCN_MAX_TOKENS` 15 tokens, sin quotes en F0 — se documenta), ring de
líneas fijo, tabla de cvars/comandos fija. La composición con gconf
(cvars "vivos" del roadmap) es F1 y se hará SOLO por API pública de
gconf (GC_Id/GC_OnChange); el F0 es autocontenido y verificable aislado.

## Práctica del repo que gconsole ya sigue

- Errores como valores: registro rechaza con -1 (duplicado, sin
  espacio, nombre vacío/largo); Execute devuelve 0/-1 y registra la
  causa en el log (`err: ...`).
- Determinismo de la casa: tokenización estable, orden de despacho
  fijo, log ring FIFO con sobrescritura contable (stats).
- Presupuesto medido y publicado con GT_Budget y límite duro.
- Compile-out `-DGCN_DISABLED` (stubs, ghost test).

## Qué se descarta y por qué

- **CVAR_USERINFO/servidor, cheat flags de red** (id Tech): no hay
  servidor en F0; los flags de semántica se reservan como BITS pero F0
  solo define `GCN_F_READONLY` (ROM de Quake) y `GCN_F_CHEAT` (no
  cambia sin `cheats 1`) — ambos verificables sin red.
- **Autocompletado** (Cvar_CommandCompletion): es UI de consola
  (render), no núcleo; queda para la capa raylib (F1).
- **Historial de comandos y binds**: territorio de la capa de input/UI;
  el núcleo guarda SOLO el log de salida (el buffer de Quake).
- **Script files / exec de .cfg**: F1 (necesita gsave/gassets para el
  fichero); el F0 ejecuta líneas que LE LLEGAN por API.

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (código GPL-2 de Quake III: cero transcripción,
solo concepto según la regla del cuartel).
