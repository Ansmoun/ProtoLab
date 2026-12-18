# gconsole — REFERENCIAS (puerta 1, ficha de creación catálogo §6.10 #9)

Qué se estudia, qué se adopta y qué se descarta. Fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) + módulos de la
casa que ya resolvieron piezas contiguas.

## Fichas del cuartel

### idtech — alfa-T1 (cvars y consola de Quake III, GPL-2 concepto)

- **ADOPTA (cmd.c:27-38,138-168)**: la consola es un BUFFER FIJO de
  texto que se ejecuta línea a línea por frame (`Cbuf_Execute` drena,
  `Cmd_ExecuteString` despacha) — gconsole copia el MODELO: buffer
  estático con presupuesto fijo + drenaje explícito por frame, nunca
  ejecución re-entrante desde la impresión.
- **ADOPTA (cvar.c:219-246)**: el set marca `modified` y orilla a un
  BITMASK de clase de modificación — el engine sabe QUÉ clase de
  cambios hubo sin recorrer todas las variables. gconsole expone
  `GCO_ModifiedFlags()` con el mismo contrato.
- **ADOPTA (cvar.c:466-471)**: despachador ÚNICO: la primera palabra de
  la línea prueba primero si es cvar (1 arg = imprimir, 2 = setear) y
  si no, busca comando registrado. Una sola puerta para UI, juego y
  debug — orden de resolución FIJO y verificado.
- **DESCARTA**: CVAR_USERINFO y todo protocolo de servidor — el motor
  es single-player determinista; no hay capa remota.
- **DESCARTA**: globals sueltos y strings sin límite (lección de la
  propia ficha): toda cadena en gconsole tiene tope documentado y
  truncamiento contado, jamás desborde.

### xash3d — bravo-X9 (cvars) y bravo-X17 (consola, GPL-3 concepto)

- **ADOPTA (X9, cvar.c:744-782)**: el seteo NUNCA escribe directo:
  cadena de gates (¿existe? → ¿es ROM? → valor nulo = reset al default
  → notificar). La política vive en UN punto de entrada.
- **ADOPTA (X17, cvar.c:327-341)**: cambios DIFERIDOS por flags, no
  callbacks directos re-entrantes: el LATCH guarda el valor nuevo sin
  aplicarlo y `GCO_ApplyLatched()` lo aplica en frontera — el callback
  de cambio de una cvar viva se dispara con (viejo, nuevo) exactamente
  una vez por set aceptado, jamás dentro del tokenizer.
- **ADOPTA (X17, cmd.c:130-160)**: `InsertText` al FRENTE del buffer:
  lo compuesto se re-ejecuta antes que lo pendiente — orden FIFO de
  líneas intacto para lo demás, verificado con oráculo.
- **DESCARTA (X9)**: sentinel de auto-registro de cvars estáticas y
  dos generaciones de structs — en gconsole toda cvar se registra
  explícita antes de usarse; el auto-registro oculta errores (el
  oráculo debe ver el ERR_NOT_FOUND, no curarlo).
- **DESCARTA (X17)**: privilegios cliente/admin y persistencia
  selectiva a config — eso es territorio de gconf (schema + INI) y
  gsave (atomicidad); gconsole NO persiste nada (NO-objetivo).

### godot — bravo-G5 (ProjectSettings + EngineDebugger, MIT)

- **ADOPTA (project_settings.h)**: registro ORDENADO con orden de
  presentación — `listCvars` y `listCmds` listan por ÍNDICE de
  registro (id ASC), nunca por hash ni puntero: el dump es estable y
  golden-able.
- **ADOPTA (engine_debugger.h)**: el consumidor de la consola (gui,
  telemetry) lee SALIDA, no comparte estado: gconsole escribe en un
  anillo fijo de líneas que se drena por índice — sin acoplamiento.
- **DESCARTA**: overrides por feature-tag yVariant/serialización —
  escala y mecanismo del editor de Godot, no de una consola de
  runtime de la era.

### handmade-hero — bravo-H2 (replay y determinismo)

- **ADOPTA**: TODAS las rutas de gconsole son deterministas: sin
  reloj del muro, sin punteros en la salida, sin orden de hash. La
  demo headless genera salida reproducible byte a byte.
- **ADOPTA (lección OMEGA, fila "gconsole" de
  docs/LECCIONES-OMEGA-2026-12-18.md)**: los CONTADORES ACUMULATIVOS
  de sesión (líneas totales, desconocidos, sets rechazados) quedan
  FUERA de la comparación byte a byte del dump: el golden cubre el
  estado vivo (cvars, buffer pendiente, anillo de salida); los
  contadores se verifican con checks separados.

## Módulos de la casa (lo que ya existe y se consume)

- **gconf**: motor de CONFIGURACIÓN con schema, validación y
  persistencia INI. gconsole NO duplica eso: las cvars de gconsole son
  estado RUNTIME de la consola (toggles, tasas, flags de debug) con
  notificación viva; el puente cvar→gconf (exponer un ajuste del
  schema como cvar) es unidad posterior y aquí solo se documenta la
  costura (nombre = id de ajuste, sin copia de valores).
- **gtest**: GT_Check/GT_GoldenText/GT_Fuzz/GT_Budget/GT_Hash —
  verificación idéntica a la de todos los módulos F0/F1/F2.
- **gmem**: disciplina sin-malloc; gconsole reserva CERO dinámico:
  buffer fijo, tablas fijas, anillo fijo.
- **gtest precedente de oracle counts**: la lección OMEGA marca 39–78
  checks para esta familia de fichas; el oráculo apunta a ese rango.

## Qué NO es gconsole

- No persiste (gsave/gconf), no dibuja (gui consume el anillo), no
  ejecuta scripts de archivo (techo posterior: alias/exec).
- Techo NO-objetivo de esta unidad: autocompletado e historial.
