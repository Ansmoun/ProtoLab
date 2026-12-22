# ESTADO — ProtoLab/telemetry (módulo 14)

- **Sesión iniciada 2026-12-15 02:51 UTC** (jornada 5 h; cierre 06:51 UTC).
- v0.1.0 — UNIDAD 1 verde: núcleo + oráculo + modo fantasma.
  - `src/rlt.h` API pública (contrato antes que implementación): scopes
    anidables (pila fija 16), contadores, gauges, presupuestos global y por
    canal, historia en anillo 128, lectura O(1), captura determinista +
    checksum FNV-1a, reloj INYECTABLE, compile-out con `-DRLT_DISABLED`.
  - `../../test/telemetry/test_core.c`: **30/30 checks ok** (reloj inyectado; detectó 2 bugs
    reales antes del commit: scopes colgados se descartaban en FrameEnd en
    vez de cerrarse con su tiempo, e índices del anillo).
  - Oráculo: `../../test/telemetry/oracle.c` guion fijo de 8 frames → `../../test/telemetry/golden/
    captura_v1.txt`, diff byte a byte verificado 2×.
  - **Coste medido: 0.0035 ms/frame con 16 canales** (restricción declarada
    ≤ 0.05 ms; 14× de margen; 2000 frames en sandbox). Zero malloc.
  - Modo fantasma: mismo consumidor compila y corre con `-DRLT_DISABLED`
    (0 canales, 0 checksum) — verificado también compilando el propio núcleo.
  - docs/MOTOR.md: dos mundos (Tracy/Remotery/Unity-Unreal/ImGui ×
    r_speeds/showturtle/contadores de época) con la tabla de fusión, lo
    adoptado/descartado y límites honestos. Escrita ANTES de programar.
- Pendiente (siguiente unidad): capa fina raylib (`rlt_raylib.h` overlay con
  escalones de calidad 0-3) + demo "la fábrica" + captura PNG del demo.
- v0.2.0 — UNIDAD 2 verde: capa fina raylib + demo "la fábrica".
  - `src/rlt_raylib.h`: overlay solo-lectura del núcleo con escalones de
    calidad 0-3 (parametrizado), barras de presupuesto en rojo al pasarse
    (stat de Unreal) y sparklines de historia (ImGui), F1 cicla en vivo.
    Validado contra stub de raylib: compila, enlaza y corre headless.
  - `../../examples/telemetry/demo.c` "la fábrica": 4 subsistemas con trabajo real de CPU
    (spin calibrado), curvas de carga, F1 escalon / F2 pico de IA (over
    en vivo) / F3 pausa / F4 captura CSV / F5 física ligera; `--shot` para
    captura PNG. Compilación verificada contra stub (el binario real exige
    el entorno raylib del laboratorio, como rlight).
  - docs/API.md: referencia completa con convenciones de coste, formato de
    captura, errores comunes y las 6 decisiones de diseño con su porqué.
- v0.3.0 — UNIDAD 3 verde: captura parametrizada + comparador de regresiones.
  - `RLT_CaptureStart(f, modo)` ahora bitmask: `RLT_CAP_PER_FRAME` /
    `RLT_CAP_SUMMARY` / ambos (parametrización de detalle de captura
    prometida en MOTOR.md 5). Resumen al cerrar: por canal frames/avg/max/
    framesOver (contadores: total); nuevo `overCount` por canal.
  - `../../test/telemetry/compare.c`: baseline vs actual con tolerancia (contadores
    exactos, ms tolerancia relativa + suelo 0.05 ms); frames desiguales y
    canales ausentes/nuevos = regresión; exit 1 para CI. Probado: dos
    corridas del oráculo a tolerancia 0 = 0 regresiones; captura truncada =
    REGRESION detectada (rc=1).
  - ../../test/telemetry/test_core.c ahora **35/35** (resumen: avg/max/overCount de ia,
    sin filas por frame en modo resumen). El golden NO cambió (modo
    per-frame intacto, retrocompatible).
  - Correcciones del camino (producidas por los propios checks): el
    presupuesto declarado tras los frames no es retroactivo; fflush+fseek
    antes de releer un tmpfile (stdio).
  - Límite honesto nuevo: el binario del demo exige el entorno raylib del
    laboratorio (sin X11/ni GPU aquí); su compilación está verificada contra
    stub y su lógica contra los tests headless.
- v0.3.1 — UNIDAD 4 verde: docs/ROADMAP.md (5 fases hasta v1.0, Fase 4 =
  sellado del contrato de coste en el Celeron del admin) + defines
  RLT_CAP_* visibles también en modo fantasma. Suite completa verde:
  ghost ok, **35/35**, oráculo golden 8/8, comparador 2× tolerancia 0.

## Estado de madurez del módulo (regla de la orden admin)

- Oráculo en verde: **SÍ** (golden byte a byte + 35 checks + comparador).
- Parametrización probada: **SÍ** (escalones de overlay, presupuestos
  global/por canal, 3 modos de captura, compile-out de build, soft-toggle
  de runtime — todo con test).
- Doc al día: **SÍ** (MOTOR dos-mundos ANTES de código, API completa,
  ROADMAP fases, README de uso).
- Demo sólida: **SÍ con raylib 6 real (RLSW software + Xvfb)** — ver
  DOBLE PASADA abajo. Verificación visual fina en GPU del laboratorio
  sigue como acción para el COORD/admin.

## DOBLE PASADA (orden COORD U56/U57) — con números

- Setup U56 ejecutado: `setup_x11root.sh` + `setup_raylib6_rlsw.sh` del
  cuartel + shim xkb + Xvfb :99 — raylib 6.2 real compilado en el sandbox
  (el parche rlsw NO se aplica solo con el script; aplicar a mano y
  recompilar; OJO: FLAG_VSYNC_HINT revienta el camino software).
- PRIMERA pasada (headless): oráculo completo re-corrido — **35/35
  checks**, golden 8/8, comparador 0 regresiones (tol 0), ghost ok,
  **coste 0.0034 ms/frame** con 16 canales (contrato ≤ 0.05).
- SEGUNDA pasada (raylib real): demo `--shot --frames 240` corre limpia
  (EXIT 0) y la captura PNG se verificó por análisis de píxeles (fondo,
  barras del overlay y sparklines presentes). Ajustes que salieron:
  FLAG_VSYNC_HINT quitado de la demo (mismo segfault de
  `RGFW_window_swapInterval_OpenGL` que en Cámara) y `<stdlib.h>` para
  `atoi`. Nota de entorno: la captura de rlsw sale BGR + volteada
  (peculiaridad de captura, no del módulo).
- Re-lectura contra la doc: API usada = API docada; presupuestos
  respetados; dependencias: ninguna (el módulo base no llama a nadie).




ACUSE [R01] (ALFA) - 2026-12-15 ~03:50 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: 35/35 + golden 0 regresiones, coste 0.0034 ms/frame; demo real EXIT 0

## UNIDAD puente — Laboratorio completo → Telemetría (2026-12-15)

- **Qué**: composabilidad SOLO API pública con SEIS módulos a la vez: un
  frame multi-módulo (mazo + campo fBm + ruta 3D + cámara + agentes IA +
  partículas + audio) medido canal a canal por RLT, con presupuestos por
  canal y gauges verificados. Oráculo nuevo `../../test/telemetry/test_bridge_lab.c`,
  integrado en `make test`.
- **Evidencia**: puente 10/10 PASS — 10 canales creados (7 scopes +
  gauge `salas` + gauge `vivas` + contador `celdas`), `rlia_tick` medido
  en los 30 frames (0.00017 ms, contrato ≤ 0.05), `rlpg_dungeon` generado
  UNA vez (totalCount=1, 0.0001 ms), cero over-budget, `RLT_Get`
  consistente en todos los canales.
- **Dependencias declaradas**: `procedural`, `representa3d`, `camera`,
  `ia`, `particles`, `audio` (solo este oráculo; módulos 1-10 de ALFA
  midiéndose entre sí por API pública).

## UNIDAD — puente laboratorio v2: los 10 módulos en un frame (2026-12-15 ~04:41 UTC)

- **Qué**: `../../test/telemetry/test_bridge_lab.c` v2 — el puente ya componía 6 módulos
  consumidores (procedural, R3, cámara, IA, partículas, audio); ahora
  añade Texturas (5), Deformación (19) y Post-proceso (18) en el MISMO
  frame: textura procedural → decal animado → atlas; chapa de goma con
  impacto que recupera; cadena de 5 efectos con presupuesto que degrada.
  Telemetría (14) es el décimo módulo y SOLO mide: 16 canales con
  presupuestos, gauges `decal_u`/`abolladura`/`fx_activos`.
- **Lección del oráculo**: cazó una suposición falsa mía — los pesos por
  defecto de postfx suman 0.09 (tabla RLP_DEFAULT_W), no 0.04 como decía
  el comentario del header; con presupuesto 0.06 corren 3 de 5 y con 0,
  los 5. El comentario del header de rlp.h quedó desactualizado con la
  tabla real (nota para su módulo).
- **Makefile**: LDLIBS de la demo alineado con el patrón del laboratorio
  (faltaban Xrandr/Xext/Xrender/GLX/...; la demo no enlazaba desde
  entorno limpio).
- **Doble pasada**: puente 10→20/20 PASS; suite completa del módulo verde
  (oráculo golden 8/8 + comparador 0 regresiones tol 0); demo RLSW/Xvfb
  EXIT 0 con captura verificada por píxeles (19 colores, barras HUD
  ×3606, rojo presupuesto ×316, texto blanco).

## EVIDENCIA — extracción real fuera del repo (2026-12-15 ~04:44 UTC)

- Prueba de la promesa del laboratorio: consumidor en `/tmp/extract`
  (FUERA del repo) con SOLO `rlt.h`+`rlt_core.c`, `rlpg.h`+`rlpg_core.c`,
  `rlr3.h`+`rlr3_core.c` copiados: compila con -Wall -Wextra y 0 warnings,
  genera terreno fBm desde la semilla legible "TALLER-42" (seed text →
  FNV), malla 1089 verts, canal RLT "verts" reporta 1089. EXIT 0.
- Tres módulos extraídos y reutilizados por APIs públicas, cero rutas del
  laboratorio, cero includes internos.

## v0.4.0 — extensión P-08: DEBUG DRAW (rld)

- `src/rld.h` + `src/rld_core.c`: núcleo headless de primitivas de
  depuración (LINE2/CIRCLE2/BOX2/LINE3/BOX3), paleta de 16 colores por
  índice, persistencia por frames con alpha Q8 determinista (255/170/85
  para persist 3), purga estable que preserva el orden de emisión,
  presupuesto fijo 1024 con eviction contable (la nueva se descarta, la
  lista viva nunca se reordena), cero malloc/cero relojes.
- Oráculo: **1065/0** (incluye barrido del presupuesto) + ESPEJO GOLDEN
  de 5 frames verificado a mano + fantasma (`-DRLD_DISABLED`).
  `make test` íntegro (suites previos + rld). ASan limpio.
- Contrato: `docs/DEBUGDRAW.md`. Capa raylib de dibujado: unidad siguiente.
- Fricción medida: 1 warning de variable sin uso en el oráculo (corregido
  antes del commit); el golden salió a la primera tras el diseño del
  decaimiento Q8.
- ACUSE [R05] (ALFA) - 2026-12-16 ~05:05 UTC - extensión P-08 cerrada con oráculo verde y contrato docado

- v0.4.1 — capa fina de dibujo de rld: `src/rld_raylib.h` (header-only,
  patrón ginput: incluye "raylib.h" antes; real o stub). `RLD_Draw2D`/
  `RLD_Draw3D` traducen las primitivas vivas en orden de emisión: BOX2 =
  4 aristas, BOX3 = 12 aristas exactas, color = paleta + alpha_q8.
  Validada contra stub grabador: **23/23** (`test_rld_layer.c`: nº de
  llamadas, coords/colores exactos, alpha 170 del frame 2, separación
  2D/3D) + ASan limpio. `make test` íntegro. Corrida con raylib REAL:
  `rlcheck` en el setup del cuartel (patrón ginput), fuera del oráculo.
  Fricción: 1 expectativa del test corregida (cada esquina del wire toca
  2 aristas, no 1).
  - ACUSE [R06] (ALFA) - 2026-12-16 ~05:15 UTC - capa de dibujo P-08 cerrada y validada contra stub
- ACUSE [R11] (ALFA) - 2026-12-16 ~06:25 UTC - demo headless de rld CERRADA: 4 fases deterministas (escena/persistencia/presupuesto/resumen), golden ../../test/telemetry/golden/rld_demo_v1.txt byte a byte, ASan/UBSan limpio, targets demo-rld y golden-rld. Fricción: 2 fallos míos de guion (índice de la línea roja 8 no 7; RLD_Count() reevaluado en la condición del bucle) — el nucleo no necesitó cambios.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/telemetry/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0) con el overlay REAL encendido (escalón 2).
  Comando exacto en README (target `make glshot`).
- `../../test/telemetry/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; panel 1896 px,
  barras 122 px, over rojo 283 px, cabecera 106 px, canales 134 px).
- `../../test/telemetry/ultima_corrida.log` — corrida completa: test_core 35/35, golden
  8/8 frames byte a byte, comparador 0 regresiones ×2, rld 1065/1065,
  rld_layer 23/23, modo fantasma ok, demo visual EXIT 0.
- Fixes cazados por el oráculo: (1) la demo apagaba el overlay en modo
  --shot — la evidencia salía sin el producto visual; (2) TakeScreenshot
  dentro del bucle (antes del swap) capturaba sin el frame pintado.
  Ambos corregidos en ../../examples/telemetry/demo.c y verificados con el oráculo.

**MADURO** según los 4 requisitos del registry.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox con FIX de auditoría al Makefile:
- `make test`: test_core 35/35 + golden 8/8 + comparador 0 regresiones +
  rld 1065/1065 + rld_layer 23/23 (sin cambios).
- `make asan` (NUEVO en el Makefile, no existía): 35/35 limpio bajo
  address+undefined.
- HALLAZGO y FIX de auditoría: los targets ../../examples/telemetry/shot/glshot no
  enlazaban sin X11ROOT (`-lGLdispatch` incondicional + LD_LIBRARY_PATH
  de un root inexistente). Corregido con el fallback de la casa
  (wildcard libGLdispatch.so + xvfb-run + LIBGL_ALWAYS_SOFTWARE).
- Post-fix: `make glshot` ×2 → PIXEL_ORACLE_OK (fábrica con overlay de
  telemetría) y capturas byte a byte idénticas ENTRE SÍ y a la
  `../../examples/telemetry/captura_final.png` commiteada (`cmp`).
- Veredicto: MADURO se SOSTIENE (bloqueador solo de enlazado, corregido).

## Unidad F0 (8 puertas, testamento v1.0) — CHARLIE 2026-12-18

**U-F0.1 — puertas 1-2 en formato nuevo.** `docs/REFERENCIAS.md` (fichas
cuartel telemetry alfa-AB/S4/B10 — veredicto CONSERVAR+ABSORBER 2, los 4
puntos del contrato S4 —, bgfx B1/B2, handmade H2, práctica de
verificación de la casa; adopta/descarta con citas) y `docs/DISENO.md`
(API rlt 21 símbolos + rld 12, contrato S4 como puerta 3, determinismo,
presupuestos con límite duro NUEVO para rld) ANTES del código.

**U-F0.2 — oráculos migrados a gtest + fuzz + goldens.** `test_core.c`
(35 checks clásicos 1:1 + fuzz determinista 20k con reloj falso avanzado
por LCG e invariantes por frame: FrameMs == delta exacto del reloj en
frames limpios, ids de canal coherentes, canales ≤ 64, toggle-off
deja el frame rancio y el invariante se omite — semántica real del
núcleo documentada) + golden TEXTO de la captura completa
`../../test/telemetry/golden/fuzz_captura_v1.txt` (GT_GoldenText, regen ×2 idéntica,
sha256 eab8d015...) + presupuesto GT_Budget duro (frame 16 canales =
0.0035 ms ≤ 0.05, medido 2026-12-18). `test_rld.c`: oráculo clásico
migrado (1067 checks con su loop de presupuesto por primitiva) + golden
espejo ahora bajo protocolo GT_Golden + presupuesto NUEVO: emisión
1024 primitivas + BeginFrame = 0.0000 ms ≤ 0.10. `test_rld_layer.c`
migrado (23 checks). `make asan` ahora cubre los tres oráculos. El
puente de laboratorio (9 módulos) y el comparador de capturas quedan
intactos como evidencia de integración (ORACULO 8/8 + COMPARADOR 0
regresiones re-verificados). Evidencia `../../test/telemetry/ultima_corrida.log`
(2026-12-18). Pendiente: puerta 8 (auditoría entre pares).
