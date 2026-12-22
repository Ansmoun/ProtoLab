# gprofile — REFERENCIAS (puerta 1, ficha de creación catálogo §6.10 #7)

Qué se estudia, qué se adopta y qué se descarta. Fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) + módulos de la
casa que ya resolvieron piezas contiguas.

## Fichas del cuartel

### bgfx — alfa-B1 (arquitectura de abstracción) y alfa-B2 (views/orden del frame)

- **ADOPTA (B1 línea 53/78)**: "Stats de frame (CPU/GPU, peaks de
  buffers) expuestos" como extensión observadora del frame — gprofile
  es exactamente eso para la CPU: stats POR FRAME, jamás acumuladas
  para siempre (B2: el estado del frame es explícito y se cierra).
- **ADOPTA (B2)**: el orden del frame es determinista y las
  estadísticas se emiten en ese orden — el volcado de gprofile
  (top-N y dump) recorre las zonas por ÍNDICE de registro, no por
  hash ni por puntero.
- **DESCARTA**: GPU timers/query objects — el hardware del admin
  (HD 2000, Mesa 3.3) no los soporta de forma fiable; gprofile mide
  CPU con reloj INYECTADO.

### filament — alfa-F1 (docs de materiales)

- **ADOPTA**: "presupuesto: compilar solo variantes usadas" — la
  disciplina de presupuesto como contrato verificable: gprofile nace
  con límite duro en su propio oráculo (el profiler se mide a sí
  mismo; si ZoneBegin/End supera su presupuesto, el oráculo falla).
- **DESCARTA**: la instrumentación por histogramas GPU-side de
  Filament; escala equivocada para el Celeron 847.

### handmade-hero — bravo-H2 (replay y determinismo)

- **ADOPTA**: el reloj es INYECTADO (`GPR_SetClock`) — jamás leído del
  muro en la lógica; los tests usan reloj falso LCG y el perfil es
  reproducible byte a byte (la demo genera golden de perfil). Es la
  técnica que la casa ya validó en telemetry (reloj falso) y
  gaudio3d/perfil de la jornada perdida.
- **ADOPTA (lección OMEGA)**: los contadores ACUMULATIVOS (totales de
  sesión) quedan FUERA de la comparación byte a byte del dump: el
  golden cubre el frame; los totales se verifican con checks
  separados. (Hallazgo directo de Ansmoun/Central: ordenes/ProtoLab/LECCIONES-OMEGA-2026-12-18.md,
  fila "gconsole / gdraw / gdemo / gprofile".)

## Módulos de la casa (lo que ya existe y se consume)

- **telemetry**: receptor de stats (comparador, goldens). gprofile
  exporta su dump en TEXTO determinista; el puente telemetry es
  unidad posterior — aquí solo se garantiza que el formato es
  parseable línea a línea (clave, valor, sin separadores ambiguos).
- **gtest**: GT_Budget (límite duro), GT_GoldenText (golden de dump),
  GT_Fuzz (harness de la casa). gprofile se verifica con las mismas
  herramientas que todos los módulos F0.
- **gmem**: disciplina sin-malloc; gprofile no reserva nada dinámico:
  tabla fija de zonas + pila fija de jerarquía.

## Qué NO es gprofile

- No dibuja (overlay en pantalla = consumidor; aquí solo se generan
  los datos y el dump de texto).
- No toca la GPU ni mide VRAM.
- No altera el código instrumentado más allá de los pares
  ZoneBegin/ZoneEnd (cero asignaciones, cero locks).
- No es un muestreador: es instrumentación de pares begin/end con
  contabilidad exacta por zona.

## Code-first / fast-fps (MIT)

- **ADOPTA (concepto)**: benchmark con ruta fija y métricas avg/p99/worst,
  separando CPU/GPU y no fiándose solo de FPS headless.
  `GPR_BenchmarkSample` adopta el contrato de muestras, no el harness
  Rust. La ruta visual y los presets de calidad son del caller/gdemo.
