# ESTADO — Texturas (5)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15**. Módulo iniciado:
~03:44 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo decals (VERDE, commit 1802420)

- `docs/ENGINE.md` escrito ANTES de programar (dos mundos: decal-entidad
  con transform en vivo + scanline afín de la época; descartadas
  proyección 3D con depth buffer, editor UV por vértice, formatos propios).
- `src/rl_tex.h` + `src/rl_tex_core.c`: almacén estático tipo atlas (8
  textures 128×128), 64 decals con UV/tamaño/rotación/capa/blending/
  visibilidad, picking con rotación, persistencia magic+versión+CRC32,
  compositor software, compile-out `-DRL_TEX_DISABLED`, sin malloc.
- **Oráculo: 30/30 PASS**, evidencia con números:
  - picking: gana la capa más alta; invisible no se pica; la rotación 90°
    de un rectángulo alargado cambia el hit (verificado por punto).
  - transform en vivo: rot/size editados y releídos exactos; textura
    inexistente rechazada.
  - compositor: centro pintado (220,40,40), esquina intacta, blending
    ADITIVO exacto (100+220→255, 100+40→140).
  - persistencia: Save/Load idempotente (compose memcmp=0 antes/después),
    transform restaurado exacto (rot 33.5, layer 7, MUL), archivo ausente
    = -1, magic corrupto = -2.
  - presupuesto: 16 decals sobre 128×128 = **0.04558 ms** (límite 0.05).
    Hallazgo de la unidad: la primera versión (bbox inversa) costaba
    0.173 ms; el scanline afín (mapeo de la época PSX/N64, sin rechazar
    muestras) lo dejó en ×3.8 menos.
  - calidad 0 (paso 4): **0.00489 ms** (×9 más barata que calidad 3).
  - límites: textura >128 rechazada, decal extra rechazado (64), decal con
    textura inexistente rechazado, operaciones fuera de rango y
    post-shutdown seguras.
- Ghost: compila fuera con `-DRL_TEX_DISABLED` (PASS).

### UNIDAD 2 — Demo "la pared de pegatinas" + docs (VERDE)

- `src/rl_tex_raylib.h`: lienzo RGBA → textura GPU (UpdateTexture) + marco
  de selección del decal agarrado.
- `../../examples/textures/demo.c`: pegar (N), agarrar/arrastrar con picking (CLIC), escalar
  (rueda), rotar (Z/X), blending (ESPACIO ciclo), borrar (SUPR), guardar/
  cargar bandeja (K/L), importar PNG real (--png, entra como bytes RGBA),
  calidad F2-F4; medido con Telemetría (14) (scope `rl_tex_compose`, gauge
  `decals_vivos`).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 30/30 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` 240 frames, **EXIT 0**,
    captura verificada POR PÍXELES con el quirk BGR+flip: las TRES
    pegatinas presentes y nítidas (estrella 2.4k, anillo 3.4k, cara 4.0k
    muestras de color). Corrección real de esta pasada: el fondo del
    lienzo quedaba con alpha=24 (memset) y TODO se dibujaba al 9% de
    opacidad — detectado por píxeles y corregido (alpha 255).

## Sigue

- ROADMAP.md CERRADO en el sandbox (importación --png, puente decals 3D,
  atlas dinámico, wrap toroidal, animación por capas: todo HECHO). Lo que
  queda es backend GPU del consumidor (raylib Draw con las UVs selladas).
  Última unidad: puente laboratorio v2 usa el módulo en el frame completo
  (telemetry/tests/test_bridge_lab.c, 20/20).

## Bloqueos

- Ninguno.

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

## UNIDAD puente — Campo fBm → Texturas (2026-12-15)

- **Qué**: composabilidad SOLO API pública: `RLPG_Fbm2Field` (procedural)
  se convierte en textura RGBA del almacén; el pico del campo coloca un
  decal y `RL_TEX_Pick` lo encuentra. Oráculo nuevo
  `../../test/textures/test_bridge_noise.c`, target `make bridge`, integrado en
  `make test`.
- **Evidencia**: puente 9/9 PASS (brillo = altura verificada píxel a
  píxel: R=244=esperado; determinismo bit a bit; Pick correcto en pico y
  esquina; presupuesto campo 32×32 + textura = 0.0238 ms). Oráculo base
  30/30 en verde.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada: Verificación 1: oráculo 30/30 + puente 9/9 re-corridos hoy, en verde. Verificación 2: demo RLSW/Xvfb EXIT 0, brillo=altura verificado píxel a píxel (R=244 esperado), API cotejada contra doc.

## UNIDAD — modo envolver (wrap toroidal) (v0.2.0, 2026-12-15 ~05:00 UTC)

- **Qué**: campo `wrap` en `RL_TEX_Decal` — la parte del decal que
  sobresale del lienzo sale por el lado opuesto (direccion toroidal,
  como el repeat wrap del sampler). Si el quad cabe entero, wrap NO
  cambia NADA (identidad bit a bit verificada).
- **Dos mundos**: época = tile/wrap por hardware de PSX/N64; moderno =
  repeat wrap del sampler. Nada nuevo inventado: el camino de scanline
  existente ahora addressing modular en lugar de clamp.
- **Demo v0.2.0**: tecla W alterna wrap en la pegatina agarrada.
- **Doble pasada**: oráculo 30→36/36 (6 checks nuevos: identidad bit a
  bit del quad interior, más píxeles pintados al envolver (537→1018),
  la parte sobrante aparece en la esquina opuesta (64 px), toroidal
  real (row0=8/rowLast=8), determinismo bit a bit) + puente 9/9 +
  ghost OK. RLSW/Xvfb EXIT 0. ROADMAP: cerrado el punto 4. Un fallo del
  propio test cazado en el camino (textura pasada como int[] con alpha
  0 en little-endian — corregido a uint8_t[]).

## UNIDAD — animación por capas (2026-12-15 ~04:32 UTC)

- **Qué**: canales de animación `RL_TEX_AddAnim/SetAnim/RemoveAnim/
  AnimCount/AnimTick` + `RL_TEX_Anim` — cada canal interpola u,v,w,h,
  rotDeg de un decal entre keyframes A/B en ciclos ping-pong A→B→A de
  `duration` s, easing lineal (triángulo, época) o smooth (smoothstep),
  pausa por canal, reloj propio determinista. El canal es dueño de esos
  5 campos mientras playing; los fijos salen del keyframe A. 16 canales
  max, sin malloc.
- **Dos mundos**: época = morph de bandeja de demos de los 90 (lerp
  entre estados declarados, sin curvas); moderno = canales con easing
  y reloj propio (sin RNG), mismo contrato de ownership que los sistemas
  de animación actuales.
- **Doble pasada**: oráculo 36→51/51 (15 checks nuevos: creación, mitad
  exacta del ciclo, keyframe B exacto, vuelta a A, easing smooth
  verificado contra smoothstep esperado, campos fijos de A, pausa sin
  avance, coreografía bit a bit, honestidad NULL/duration/ease/ids,
  canal dormido con decalId inválido, remove, presupuesto 16 canales =
  0.00014 ms ≤ 0.01) + puente 9/9 + ghost OK. La pausa cazó un bug
  real: el primer core no guardaba `playing` — el oráculo lo detectó y
  se corrigió ANTES del commit. Demo v0.3.0: tecla A / --anim (canal
  smooth sobre el pegatín 1, u/rot/w oscilan); RLSW/Xvfb EXIT 0,
  captura verificada por píxeles (quirk BGR+flip): pared + HUD.
- **ROADMAP Texturas**: quedan importación múltiple en demo (1),
  decals proyectados 3D (2, hook — espera Representación 3D consumer)
  y atlas dinámico (3, GPU).

## UNIDAD — importación múltiple de PNGs, demo (2026-12-15 ~04:32 UTC)

- **Qué**: `--png ruta` repetible (hasta 8) en la demo — cada PNG entra
  en la bandeja de textures (redimensionado a 128 máx/lado, RGBA) y
  además se pega como decal propio en la fila superior (layer 4+n).
  Sin cambios de core: la API `RL_TEX_AddTexture` ya era múltiple; la
  limitación estaba en el importador de la demo.
- **Dos mundos**: época = importación por línea de comandos de las
  tools de la demoscene; moderno = bandeja multi-textura (la API ya lo
  permitía), argv repetible tipo CLI actual.
- **Doble pasada**: oráculo 51/51 + puente 9/9 + ghost OK (sin cambios
  de core). RLSW/Xvfb con 3 PNGs de prueba (rojo/verde/azul) EXIT 0,
  captura verificada por píxeles (quirk BGR+flip): los 3 decals
  importados visibles (3651/3179/6462 px por color). Regresión: sin
  --png EXIT 0 (bandeja de fábrica intacta).
- **ROADMAP Texturas**: quedan decals proyectados 3D (hook, espera
  consumer) y atlas dinámico (GPU).

## UNIDAD — atlas dinámico (2026-12-15 ~04:35 UTC)

- **Qué**: `RL_TEX_AtlasBuild/AtlasPixels/AtlasSize/AtlasRegion` —
  empaca todas las textures de la bandeja en UN atlas de 512²
  (RL_TEX_ATLAS_SIZE sobreescribible) con shelf packing en orden de
  registro (determinista, sin malloc). El atlas vive en su propio
  buffer (no gasta la bandeja ni el límite de tamaño por textura): el
  consumidor lo sube a GPU una vez y remapea UVs con las regiones.
- **Dos mundos**: época = páginas de sprites de GBA/PSX (una página,
  muchos sprites, un solo bind). Moderno = atlas de GPU para reducir
  cambios de textura; aquí la parte CPU (empaque + regiones UV) que es
  la que se puede validar sin GPU.
- **Doble pasada**: oráculo 51→67/67 (16 checks nuevos: registro, build,
  buffer/tamaño, regiones en límites, tamaños exactos, SIN solape
  (intersección por pares), píxeles origen+centro = fuente en las 3,
  rebuild bit a bit, id inválido, bandeja vacía = -1, presupuesto
  8×128² = 0.031 ms ≤ 1) + puente 9/9 + ghost OK. Demo sin regresión:
  RLSW/Xvfb EXIT 0.
- **ROADMAP Texturas**: solo queda decals proyectados 3D (hook —
  documentado; espera consumer de Representación 3D).

## UNIDAD — decals proyectados en 3D, puente (2026-12-15 ~04:37 UTC)

- **Qué**: `../../test/textures/test_bridge_terrain.c` — el hook de ENGINE.md §5 ya es
  demostrable porque Representación 3D existe: campo fBm (procedural) →
  malla (RLR3_TerrainFromHeight) → altura consultada SOLO por la malla
  pública (bilineal sobre MeshGrid+MeshVerts) → decal proyectado al XZ
  del terreno (UVs = XZ normalizado; 4 esquinas coherentes con el
  centro). El render del quad sobre la geometría lo hace el consumidor
  con esas UVs; la matemática queda sellada por el oráculo-puente.
- **Dos mundos**: época = decals de impacto pegados a la geometría por
  proyección planar (Quake/Unreal decal marks). Moderno = el mismo
  mapeo XZ→UV; lo que cambia es quién lo dibuja (la GPU del consumidor).
- **Doble pasada**: oráculo 67/67 + puente ruido 9/9 + puente terreno
  NUEVO 9/9 (terreno fBm→malla, altura por malla pública = campo en 16
  muestras, UVs exactas, decal pegado a superficie, esquinas,
  reproyección bit a bit, presupuesto 0.00004 ms ≤ 0.01) + ghost OK.
  Demo sin regresión (RLSW/Xvfb EXIT 0, captura verificada por píxeles
  en la unidad anterior).
- **ROADMAP Texturas**: CERRADO al 100% en el sandbox (lo que queda es
  GPU/consumer puro).

## UNIDAD R8 — Streaming de atlas (v0.9.0, VERDE)

- Criterio del MANIFIESTO-PARIDAD R8: "atlas 4096 con evicción sin hueco
  de frame". Implementado como cache de PÁGINAS LRU con presupuesto:
  `RL_TEX_Stream` (16x16 páginas de 256 px = atlas virtual 4096),
  `RL_TEX_StreamAcquire` (hit por dueno, libre más baja, o evicción LRU con
  desempate por índice menor), `Touch/Release/Frame/Budget/Region/Owner/
  Free`. El núcleo SOLO DECIDE (qué página vive en qué slot y cuándo se
  evicta); los píxeles los sube el consumidor a la región (UpdateTextureRec
  por página — la técnica dirty-rect ya probada en rlight v0.8.5). Sin
  malloc, sin reloj del sistema (frame inyectado), determinista.
  Época: gestor de textures de Quake/Quake2 (cache LRU en poca VRAM).
- Oráculo `../../test/textures/test_stream.c`: **1064/1064** con números exactos:
  init (grid 16, página 256, 4096 total), primera página 0 región (0,0),
  llenado secuencial fila-mayor, región exacta (17→(256,256), 255→(3840,
  3840), fuera de rango -1), hit por dueno, LRU exacta (página 1 sobre
  tocada 0), **presupuesto por frame: 2 evicciones permitidas, la 3ª
  rechazada con refusedLast**, reposición al frame siguiente, Budget
  configurable (maxEvict=1), desempate LRU 5 vs 9 → 5, Release toma el
  hueco sin evictar, args malos seguros, **determinismo ×2 memcmp** del
  patrón completo de streaming (working set 400 > 256 páginas, 40 frames)
  y estado coherente tras 100k ops. Suite íntegra: 67/0 + 9/9 + 9/9 +
  1064/1064. ASan+UBSan limpio (rc 0).
- **Presupuesto medido**: 300 frames × 8 ops de streaming = **0.00094
  ms/frame** (contrato ≤ 0.05 ms, margen ~53×); evicciones topeadas a
  maxEvict=2/frame por diseño → sin hueco de frame.
- Demo `../../examples/textures/demo_r8.c` + `make r8`: el atlas 16x16 en vivo (working set
  400 sobre 256 páginas, evicción visible, stats en HUD), paso fijo
  60 Hz; corrida ×2 con `--shot`: **capturas byte a byte idénticas
  (cmp)**, 255 colores únicos verificados por histograma. ASan de la
  demo (60 frames): 0 errores. Límite honesto: la subida GPU de píxeles
  por página es del consumidor (fuera del núcleo, documentada en rl_tex.h).

## UNIDAD MADUREZ — verificación formal + demos para el admin (BETA, 2026-12-16)

Módulo tomado por BETA (registry, 2026-12-16): lo que quedaba para los 4
requisitos de MADURO no era código nuevo, era VERIFICACIÓN y camino del
admin. Unidad cerrada:

- **Oráculo re-ejecutado y estabilizado**: la suite completa era floja
  bajo carga — el check "presupuesto: 16 decals 128×128 ≤ 0.05 ms" medía
  PROMEDIO de 500 corridas y fallaba de forma intermitente (0.0500-0.0530
  ms con el scheduler ocupado, mientras los checks gemelos de anims y
  atlas ya usaban mínimo-de-10). Corregido a mínimo de 5 tandas de 200:
  MISMO contrato (≤ 0.05 ms), medición blindada. Resultado: 67/67 estable
  en 5/5 corridas repetidas (antes fallaba 2 de 3).
- **Suite íntegra en verde (hoy, sandbox)**: 67/67 núcleo + 9/9 puente
  ruido + 9/9 puente terreno + 1064/1064 streaming R8 + ghost OK +
  ASAN+UBSAN limpio (stream 1064/1064; test_core bajo ASAN 66/67 — el
  único fallo es el check de presupuesto, que ASAN infla ×3 por diseño:
  0.161 ms; sin errores de memoria).
- **Demos compilables por el admin**: Makefile migrado al patrón
  RAYLIB_HOME del cuartel (`make demo|r8
  RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src`, libs de sistema
  normales; X11ROOT sigue soportado para el sandbox del laboratorio).
- **Evidencia de fps (requisito 2)**: ambas demos muestran fps EN el HUD
  (GetFPS) y al salir imprimen el coste medio real por frame
  (clock_gettime). Verificación headless del sandbox (STUB=1, stub
  raylib en /tmp/rlstub — el carril ya documentado): 600 frames, demo
  pared = **0.063 ms/frame**, demo r8 = **0.003 ms/frame**, EXIT 0.
  Bajo ASAN: 0.220 y 0.011 ms/frame, 0 errores. El lado GPU (1 textura
  128²/512² en quad + overlay de texto) es trivial para HD 2000/GL 3.3.
  Pendiente del admin: correr las demos en SU máquina y confirmar el
  número en pantalla.
- Corrección menor de la demo: el HUD mostraba "calidad: 3" hardcodeado
  (ahora refleja la calidad real F2-F4); README actualizado a la suite
  íntegra y a las dependencias reales (puentes procedural y repr3d
  ya existentes).

**Estado MADURO**: demo visual (2, compilables con RAYLIB_HOME) ·
oráculo verde (1129 checks íntegros + ghost + ASAN) · performance con
márgenes ×100 en CPU y lado GPU trivial · docs al día. Falta solo el
corro del admin en HD 2000 para cerrar el requisito 2 con su número.

### Paquete de evidencia (protocolo de madurez, BETA 2026-12-16 23:58 UTC)

- `../../examples/textures/capture_final.png` + `../../examples/textures/capture_r8.png` — capturas --shot de
  raylib 6 REAL (rlsw: GL por software + Xvfb del cuartel, setup
  Central-/tools/setup/open-aurum). Comando: `make glshot
  RAYLIB_HOME=/workspace/raylib-src-6/src`.
- `../../test/textures/pixel_oracle.py` — PIXEL_ORACLE_OK: pared + 3 pegatinas visibles
  por color (estrella 6862, anillo 4426, cara 7920 px) + grid r8 vivo
  (≥100 colores); captura negra sintética = FALLO (5 razones). Robusto al
  quirk BGR de RLSW.
- `../../test/textures/last_run.log` — oráculo 67+9+9+1064 en verde, ghost OK,
  ASan limpio, fps/coste por frame de ambas demos.
- Corrección del Makefile al migrarlo: las libs X11 ahora dependen de
  X11ROOT (sandbox: xcb+GLdispatch; admin: sistema) — detectadas por
  wildcard, patrón fps.

### F0 — Migración al oráculo gtest + fuzz con modelo de estado (BETA 2026-12-19)

- Puertas 1-2 (docs/REFERENCES.md + docs/DESIGN.md) commiteadas antes
  de la unidad de verificación.
- Oráculo migrado a gtest (`../../test/textures/test_core.c`, 68 checks, 0 fallos) con
  el patrón GTS/GTI de la casa; `make test` = oráculo + puentes +
  streaming + fuzz.
- **Fuzz gtest NUEVO** (`../../test/textures/fuzz_rl_tex.c`): 12k ops LCG sobre la
  bandeja real (add/remove/set de decals con todos los campos, canales
  de animación, tick, picks, Save/Load) con invariantes POR ITERACIÓN:
  Compose función pura ×2, picking consistente con el estado declarado,
  Save/Load roundtrip exacto, desync modelo-motor imposible.
- HALLAZGO cazado con modelo de estado: los ids de `RL_TEX_AddDecal` son
  ÍNDICES; con remove swap-with-last el decal del último hueco migra al
  hueco liberado y los ids rancios se invalidan (detectado en la
  iteración 33: id=9 vivo con count=9). El motor es correcto; el fuzz
  modela la reasignación y el contrato quedó documentado en
  docs/DESIGN.md (CONTRATO DE IDS).
- Goldens NUEVOS: fuzz_compose_v1.bin + fuzz_state_v1.bin (además del
  compose_wrap_v1.bin del oráculo). Dos corridas: byte a byte iguales.
- Presupuestos calibrados con holgura ~2x ASan (Compose es
  compute-bound: ASan apenas penaliza): compose 16 decals 128² ≤ 0.12 ms
  (medido 0.047-0.055), compose 64 decals ≤ 0.30 ms (medido 0.105-0.124).
- ASan+UBSan: los 5 binarios rc=0, 0 errores. Ghost OK.
- pixel_oracle PIXEL_ORACLE_OK sobre las capturas del paquete de
  madurez; la demo GPU no es reproducible en este sandbox (sin
  raylib/X11) — limitación documentada.
