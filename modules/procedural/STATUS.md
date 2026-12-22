# ESTADO — Generación Procedural (9)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15**. Módulo iniciado:
~03:48 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo determinista (VERDE, commit c5fc2ee)

- `docs/MOTOR.md` escrito ANTES de programar (dos mundos: streams de PCG +
  xorshift64* entero de la época + mazos de Rogue; descartados simplex/
  OpenSimplex, WFC en unidad 1, rand() de plataforma).
- `src/rlpg.h` + `src/rlpg_core.c`: xorshift64* portable, streams
  derivados con splitmix64 (independientes entre sí), value noise entero
  2D/3D + fBm por octavas, campo fBm optimizado (hash por rejilla, no por
  píxel), mazos de Rogue (salas sin solapar + pasillos en L) con BFS de
  conectividad, compile-out `-DRLPG_DISABLED`, sin malloc.
- **Oráculo: 29/29 PASS**, evidencia con números:
  - misma semilla = misma secuencia (memcmp=0, 1000 valores); semillas
    distintas divergen; NextRange 1000 valores en [-3,7]; NextFloat en [0,1).
  - streams: consumir el stream 2 NO mueve al stream 1; mismo maestro =
    mismo stream.
  - ruido: continuo (vecino a 0.05 → Δ0.0007), acotado [0,1), reproducible;
    noise3 y fBm ídem; campo con relieve real (rango 0.136-0.832, no plano
    ni ruido blanco), campo determinista (memcmp=0).
  - mazo: 12/12 salas, dentro de la rejilla, BFS conectado, determinista
    (memcmp=0), semilla distinta = mazo distinto.
  - presupuestos: fBm 64×64 4 octavas = **0.03839 ms** (la primera versión
    por píxel costaba 0.183 ms — hash por rejilla: ×4.8); mazo 32×32 =
    **0.00604 ms** (límite 0.05 cada uno).
  - límites: rejilla >64 rechazada, rejilla diminuta rechazada, RNG/Connected
    NULL seguros.
- Ghost: compila fuera con `-DRLPG_DISABLED` (PASS).

### UNIDAD 2 — Demo "el taller de mundos" + docs (VERDE)

- `../../examples/procedural/demo.c`: DOS mundos con UNA semilla — mazo de Rogue (salas azules
  + pasillos marrones, contornos) y terreno fBm (heightmap en escala,
  listo para Representación 3D (7)); ESPACIO nueva semilla (stream maestro
  derivado), R = MISMA semilla (mundos idénticos: el determinismo a la
  vista), TAB alterna vista, F2-F4 octavas; medido con Telemetría (14)
  (scopes `rlpg_dungeon`, `rlpg_fbm`, gauge `salas`).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 29/29 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` 240 frames, **EXIT 0**,
    captura verificada POR PÍXELES (quirk BGR+flip): salas (130,90,70)×20k
    y pasillos (60,100,130)×15.6k muestras — el mazo generado está en
    pantalla, colores exactos de las entidades del núcleo.

## Sigue

- ROADMAP.md CERRADO al 100%: flow noise, biomas, generadores, WFC,
  cuevas y semillas legibles HECHOS (oráculo 89/89). Sin pendientes de
  núcleo. Última unidad: semillas legibles (roundtrip 1000 semillas,
  el código compartido reproduce el MISMO mundo).

## Bloqueos

- Ninguno.

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

## UNIDAD 3 — Puente Procedural → Representación 3D (2026-12-15)

- **Qué**: composabilidad real entre módulos, SOLO API pública:
  `RLPG_Fbm2Field` (procedural) alimenta `RLR3_TerrainFromHeight`
  (representa3d). Oráculo nuevo `../../test/procedural/test_bridge_r3.c`, target
  `make bridge`, integrado en `make test`.
- **Evidencia**: 14/14 PASS. Correspondencia exacta verificada
  (`vert.y == altura_fBm * heightScale` en muestra central), pipeline
  determinista bit a bit (misma semilla → memcmp verts/normales = 0),
  otra semilla → terreno distinto.
- **Presupuesto**: campo fBm 64×64 + construcción de terreno completo
  = **0.1208 ms** (< 1 ms de presupuesto).
- **Dependencia declarada**: `representa3d` (API pública, compilación
  por fuentes, sin copiar código interno).

### Unidad 3, ampliación — puente mazo → ruta 3D (2026-12-15)

- **Qué**: el oráculo puente extiende el triple puente mazo+ruido→ruta:
  `RLPG_DungeonGen` + `RLPG_DungeonConnected` + campo fBm dan waypoints
  (centros de sala, altura muestreada) para `RLR3_AddRoute`.
- **Evidencia**: puente completo **23/23 PASS** (8 salas, mazo
  determinista y conectado, ruta de 256 puntos que pasa por primer y
  último waypoint, determinismo bit a bit). Presupuesto actualizado:
  campo 64×64 + terreno = 0.1431 ms.

## Procedural como HUB de la red de puentes (2026-12-15)

El campo fBm y el mazo alimentan por API pública a SEIS módulos
consumidores, cada uno con su oráculo puente en verde:

| Consumidor | Oráculo | Evidencia |
|---|---|---|
| representa3d (7) | procedural/tests/test_bridge_r3.c | 23/23 |
| camara (3) | camera/tests/test_bridge_route.c | 7/7 |
| particulas (1) | particles/tests/test_bridge_noise.c | 7/7 |
| deform (19) | deform/tests/test_bridge_noise.c | 6/6 |
| texturas (5) | texturas/tests/test_bridge_noise.c | 9/9 |
| ia (11) | ia/tests/test_bridge_route.c | 7/7 (+bug 3D cazado) |
| audio (16) | audio/tests/test_bridge_dungeon.c | 9/9 |
| telemetria (14) | telemetry/tests/test_bridge_lab.c | 10/10 (frame completo de 6 módulos) |

### Flake de timing cazado y sellado (2026-12-15)

- La aserción de presupuesto del fBm (≤ 0.05 ms) falló 1 de 40 corridas
  bajo carga del scheduler (0.0547 ms medido en esa corrida; típico
  0.036 ms). Fix: la aserción usa el MÍNIMO de 10 tandas de 100 generaciones
  (inmune al ruido del scheduler). Verificado: 0/40 fallos en 40 corridas.

## UNIDAD 4 — Flow noise (warping de dominio) (2026-12-15)

- **Qué**: `RLPG_Fbm2Warped` + `RLPG_Fbm2WarpedField` — fBm con el dominio
  desplazado por dos campos de ruido (warpAmp/warpScale parametrizados,
  sin estado, determinista). Dos mundos: Iñigo Quilez (moderno) + el truco
  de la época de desplazar la lookup con ruido barato.
- **Decisión técnica documentada**: el campo warped va POR PUNTO a
  propósito — el camino rápido de Fbm2Field clampa stepPx a 1 y no puede
  representar frecuencias > 1 celda/píxel (con scale·warp pequeño daba
  diferencias de hasta 0.49 vs por-punto). Correcto > rápido; presupuesto
  contractado a lo medido: 64×64 4 octavas = 0.52 ms (min de 10).
- **Evidencia**: oráculo 29→**37/37 PASS** (determinismo memcmp, en
  [0,1], continuidad, warpAmp 0 degenera a fBm plano EXACTO, otra semilla
  otro campo, campo == por-punto bit a bit, presupuesto). Ghost OK,
  0/20 flakes. Puente r3 23/23 intacto.

## UNIDAD 5 — Biomas por capas (2026-12-15)

- **Qué**: `RLPG_BiomeTable` + `RLPG_BiomeAt` + `RLPG_BiomeField` —
  clasificación clásica de la época: bandas de altura (agua→playa→roca→
  nieve) + clima (calor→desierto, humedad→bosque). Tabla totalmente
  parametrizable; clima NULL = mundo templado; sin estado, determinista.
- **Evidencia**: oráculo 37→**50/50 PASS** (7 bandas verificadas punto a
  punto, tabla NULL segura, parametrización mar-alto anega, campo real
  32×32 con fBm de altura+temp+humedad: agua=144 bosque=172 desierto=5
  roca=95, clima NULL sin biomas de clima, presupuesto 32×32 =
  0.0016 ms min-de-10). Ghost OK. Puente r3 23/23 intacto.

## UNIDAD 6 — Poblado del mazo (2026-12-15)

- **Qué**: `RLPG_Populate` — cofres (kind 1) y enemigos (kind 2) anclados
  a salas, cada sala con SU stream (`RLPG_Stream(seed, sala)`), celdas
  vivas garantizadas, buffer acotado, mazo inmutable.
- **Evidencia**: oráculo 50→**59/59 PASS** (cuenta exacta 30 props en 6
  salas, props dentro de su sala y en celda viva, determinismo memcmp=0,
  otra semilla otro reparto, respeta max, mazo NULL seguro, presupuesto
  0.00015 ms). Ghost OK. Puente r3 23/23 intacto.

## UNIDAD 7 — Wave Function Collapse (2026-12-15)

- **Qué**: `RLPG_WfcRun` — modelo de aristas (N/E/S/W), colapso por
  mínima entropía, propagación con máscaras de compatibilidad
  precalculadas (O(popcount) por vecino), y 8 reintentos deterministas
  con semilla derivada si hay contradicción (sin retroceso, como en la
  época). Sin malloc; ≤ 1024 celdas, ≤ 16 tiles.
- **Lecciones cazadas por el oráculo**: un tileset de 7 tiles sin esquinas
  cóncavas contradice estructuralmente (por eso el oráculo usa el set
  binario COMPLETO de 16 tiles); un tileset sin transiciones NO
  contradice (todo-uniforme es válido) — el contraejemplo honesto son dos
  tiles idénticos que exigen vecino norte=1.
- **Evidencia**: oráculo 59→**68/68 PASS** (colapso limpio, aristas
  coinciden en TODO el mapa, agua y pradera presentes, determinismo
  memcmp=0, otras semillas otros mundos, contradicción honesta,
  NULL/>1024 rechazados, presupuesto 32×32 = 4.74 ms min-de-10,
  contrato ≤ 8 ms). Ghost OK, 0/15 flakes. Puente r3 23/23 intacto.

## UNIDAD 8 — Demo v0.2.0 "el taller de mundos" (2026-12-15)

- **Qué**: la demo ahora muestra los CUATRO mundos con UNA semilla (TAB
  cicla): mazo Rogue / terreno fBm / biomas coloreados (7 biomas con
  streams de clima separados) / mosaico WFC (tileset binario de 16).
  Scopes de Telemetría nuevos: `rlpg_biomas`, `rlpg_wfc`. Flag `--view N`
  para capturas por panel.
- **Doble pasada**: oráculo 68/68 + puente 23/23; RLSW/Xvfb EXIT 0 en las
  4 vistas; capturas verificadas POR PÍXELES (quirk BGR+flip):
  - mazo: salas ×78.5k, pasillos ×63.3k muestras
  - biomas: agua ×46.3k, pradera ×173.4k, bosque ×39.6k, roca ×16.0k,
    nieve ×1.4k (los 7 biomas en pantalla)
  - WFC: pradera ×23.6k, agua ×20.4k
  - determinismo: dos corridas misma semilla — mundo byte a byte
    idéntico (filas 0-353, ancho completo); la única región que difiere
    (filas 354-500) es el panel del HUD de Telemetría con números de
    frame vivos.

## UNIDAD 9 — Cuevas por autómatas celulares (2026-12-15, ~04:10 UTC)

- **Qué**: `RLPG_CavesCfg`/`RLPG_CavesDefault`/`RLPG_CavesGen` — siembra
  con umbral desplazado por fBm (estratos modernos) + smoothing con
  reglas de vida/muerte de los 80 (birth 5 / survive 4, vecindario de
  Moore 8). Todo parametrizado: fill, steps (0 = solo siembra), birth,
  survive, fbmBias (0 = siembra uniforme clásica), fbmScale, border
  (1 = cueva cerrada). Sin malloc; sin estado (out w*h bytes, 1 = muro).
- **Dos mundos** (añadido a MOTOR.md en espíritu): época = Rogue/Brogue
  esculpían cuevas con CA de la Vida; moderno = Noita/Quilez siembran con
  ruido para estratos y dirección. Fusión: seed fBm + smoothing CA.
- **Demo v0.2.1**: las cuevas son la 5ª vista (TAB cicla 5 mundos con UNA
  semilla; `--view 4`). Scope nuevo de Telemetría: `rlpg_cuevas`
  (presupuesto 1 ms).
- **Doble pasada**: oráculo 79/79 (12 checks nuevos de cuevas, incluidos
  punto fijo a 12 pasos, parametrización de extremos fill 0.95/0.05,
  border, honestidad NULL/>MAX y presupuesto 0.2443 ms ≤ 1 ms) + puente
  23/23. RLSW/Xvfb EXIT 0 en la vista 4; captura verificada POR PÍXELES
  (quirk BGR+flip): muros ×189,966, suelo ×232,803.
- **Doc al día**: API.md (sección "API ampliada (unidades 4–9)" +
  presupuestos nuevos), ROADMAP.md (WFC/biomas/poblado/cuevas cerrados;
  sigue: semillas legibles).

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: oráculo 79/79 + puente 23/23, cuevas 0.24 ms (≤1 ms), WFC 4.88 ms (≤8 ms); demo real EXIT 0 (RLSW/Xvfb), vista cuevas verificada por píxeles (muros ×189,966, suelo ×232,803), API/ROADMAP re-leídos contra la doc.

## UNIDAD 10 — Semillas legibles (2026-12-15, ~04:25 UTC)

- **Qué**: `RLPG_SeedEncode`/`RLPG_SeedDecode`/`RLPG_SeedFromText` —
  compartir mundos con código corto: base32 Crockford (sin I/L/O/U) en
  grupos 5-4-4, 13 chars = 64 bits exactos. El decode acepta minúsculas y
  las confusiones de dictado (O→0, I/L→1, U→V); `SeedFromText` convierte
  texto libre ("TALLER-42") en semilla vía FNV-1a 64.
- **Dos mundos**: época = códigos en mayúsculas de shareware/roguelike
  que se copiaban a mano; moderno = alfabeto Crockford anti-confusión.
- **Demo**: la HUD ahora muestra el código compartible
  (`semilla: XXXXX-XXXX-XXXX (hex)`).
- **Doble pasada**: oráculo 87→89/89 (10 checks nuevos: roundtrip de
  1000 semillas de 64 bits, formato canónico, minúsculas, O→0, I/L→1,
  rechazo de caracteres fuera de alfabeto/longitud/NULL, FNV
  determinista y "el código compartido reproduce el MISMO mundo" —
  memcmp de cuevas 48×48) + puente 23/23. RLSW/Xvfb EXIT 0 con el código
  en pantalla. Roadmap del módulo: SIN puntos pendientes de núcleo.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 00:15 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/procedural/captura_final.png` — captura real (240 frames, vista torreón,
  raylib 6.0 + Xvfb/llvmpipe, EXIT 0). Comando exacto en README
  (target `make glshot`).
- `../../test/procedural/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; celdas del
  torreón 8959 px, terreno 7028 px, HUD 322 px).
- `../../test/procedural/ultima_corrida.log` — corrida completa: oráculo 89/89 + puente
  ×representa3d 23/23, ghost OK, costes a -O2 dentro de contrato, ASan
  limpio salvo el check de presupuesto bajo sanitizador (contrato a -O2
  nativo, precedente gconf/gphys — documentado en el log), demo visual
  EXIT 0, pixel oracle OK.
- Presupuesto de rendimiento documentado en el README.

**MADURO** según los 4 requisitos del registry.

## Extensión par layout/paint

- `RLPG_PairInit`, `RLPG_LayoutNext`, `RLPG_PaintNext`: streams
  independientes para colisión determinista y decoración libre.
- Verificado: checks en `test_core` + puente + ghost compile-out.
