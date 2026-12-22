# ESTADO — Deformación (19)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15**. Módulo iniciado:
~03:40 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo material + impacto (VERDE, commit 9f62d0c)

- `docs/MOTOR.md` escrito ANTES de programar (dos mundos: surface types
  declarados + tablas de vértices/kernel barato de época; descartados
  solver PBD completo, skinning, GPU — RLSW sin GLSL).
- `src/rldf.h` + `src/rldf_core.c`: materiales por 4 parámetros
  (stiffness/recovery/plasticity/damping), Metal/Rubber/Clay, impacto como
  dato con kernel 1-t², elastico vuelve + plástico queda, squash con
  volumen, calidad 0-3, compile-out `-DRLDF_DISABLED`, sin malloc
  (8 mallas × 4096 vértices estáticos).
- **Oráculo: 18/18 PASS**, evidencia con números:
  - metal: hunde 0.350 con fuerza 1 (stiffness 0.35) y la abolladura
    QUEDA: 0.350 → 0.298 tras 10 s (plasticidad 0.85).
  - goma: se hunde 0.800 (×2.3 el metal) y VUELVE: 0.800 → 0.0400 (×0.05).
  - falloff exacto: vértice a 2.26 del impacto intacto (z=0.000000);
    cercano hundido.
  - stiffness escala: goma/metal = 2.29 ≈ 0.80/0.35.
  - squash Y 0.5: y×0.5 exacto, x×√2 exacto (0.1414).
  - determinismo: mismo impacto → memcmp = 0.
  - presupuesto: impacto+Tick 1024 vértices = **0.00284 ms** (límite 0.05).
  - calidad 0: **0.00161 ms** (no cuesta más, ×1.8 más barata).
  - recuperación independiente del framerate (60×dt=1/60 ≡ 6×dt=10/60).
  - límites: malla >4096 rechazada, malla extra rechazada, consultas
    fuera de rango y post-shutdown seguras.
- Ghost: compila fuera con `-DRLDF_DISABLED` (PASS).

### UNIDAD 2 — Demo "la chapa" + docs (VERDE)

- `src/rldf_raylib.h`: wireframe vivo de la rejilla deformada + anillo de
  impacto. `../../examples/deform/demo.c`: clic = abolladura (rayo→plano, GetMouseRay no
  expuesto en esta build: réplica de su matemática con raymath),
  materiales 1/2/3 en caliente, ESPACIO aplasta, R restaura, F2-F4 calidad;
  trauma de Cámara (3) por API en cada golpe; medido con Telemetría (14)
  (scope `rldf_impact`, gauge `hundimiento_max`).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 18/18 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` 240/80/40 frames,
    **EXIT 0** en todas; chapa renderizada (507-519 muestras de malla);
    **diff por píxeles impactada(frame 80) vs plana(frame 40) = 7.505 px
    (1.45%)** — la abolladura llega al render; fondo oscuro dominante.
  - Correcciones de sesión aplicadas: sin `FLAG_VSYNC_HINT`, `<stdlib.h>`/
    `<math.h>`, `GetMouseRay` re-implementado con raymath, núcleo de
    Cámara enlazado (rlc_core.c) por API pública.

## Sigue

- ROADMAP.md CERRADO salvo hook de Físicas (el módulo 8 no existe: sin
  él, colisiones del mundo→deform no tienen productor; ver Bloqueos).
  Todo lo demás HECHO: operadores, viento, morph, PBD. Última unidad:
  puente laboratorio v2 (impacto de goma medido por Telemetría).

## Bloqueos

- Ninguno. (Físicas no existe: impacto como dato, hook documentado.)

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

## UNIDAD puente — Terreno fBm → Deformación (2026-12-15)

- **Qué**: composabilidad SOLO API pública: `RLPG_Fbm2Field` (procedural)
  genera la chapa de terreno y elige dónde caen los impactos; la chapa
  de metal se abolla con cráter local. Oráculo nuevo
  `../../test/deform/test_bridge_noise.c`, target `make bridge`, integrado en
  `make test`.
- **Evidencia**: puente 6/6 PASS (abolladura máx 0.2409; cráter local:
  cerca 0.0268 vs lejos 0.0029 por vértice; determinismo bit a bit;
  parametrización de materiales verificada: goma 0.0320 vs plastilina
  0.4800 tras 2 s). Oráculo base 18/18 en verde.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada: Verificación 1: oráculo 18/18 + puente 6/6 re-corridos hoy, en verde. Verificación 2: demo RLSW/Xvfb EXIT 0 (chapa renderizada, 507-519 muestras de malla; diff por píxeles abollada vs plana = 7,505 px), API cotejada contra doc.

## UNIDAD — operadores estilizados: doblar/torcer/colmear (v0.2.0, 2026-12-15 ~04:30 UTC)

- **Qué**: `RLDF_Op`/`RLDF_OpCfg`/`RLDF_SetOperator` — bend circular
  (radio 1/amp, estándar de DCC/demoscene), twist (rotación pura, la
  distancia al eje es INVARIANTE) y wave viajera (bandera/vegetación).
  Todo parametrizado (eje, amp, freq, phase); amp=0 = identidad
  garantizada; NULL = quitar; el operador RE-COCHA pos desde base y los
  impactos posteriores componen sobre la forma doblada.
- **Dos mundos**: época = warp de espacio de la demoscene (funciones del
  espacio baratas y estables en tiempo real); moderno = deformers de
  DCC (Maya/Blender bend-twist) con la misma matemática parametrizada.
- **Demo v0.2.0**: tecla C cicla NINGUNO→BEND→TWIST→WAVE; la WAVE anima
  (fase por frame); flag `--op N` para capturas. HUD muestra el op activo.
- **Doble pasada**: oráculo 18→31/31 (13 checks nuevos: identidad amp=0
  en los 3 ops, monotonía del bend, arranque del arco clavado, invariante
  de rotación del twist err=0.00e+00, periodicidad exacta 2π/freq, fase
  anima, NULL restaura, determinismo, composición con impacto 1.1958,
  presupuesto 0.0247 ms ≤ 0.1 ms) + puente 6/6 + ghost OK. RLSW/Xvfb
  EXIT 0 en NONE/BEND/TWIST/WAVE; capturas verificadas por píxeles
  (diferencias por par de ops 16.277–19.253 muestras — cada operador se
  distingue a la vista). ROADMAP: cerrado el punto 1.

## UNIDAD — viento (fuerza ambiental continua) (v0.3.0, 2026-12-15 ~04:40 UTC)

- **Qué**: `RLDF_SetWind(dir, strength, gustFreq)` — brisa global con
  rafaga senoidal (0.7+0.3·sin(t·gustFreq), fase determinista del tiempo
  acumulado por Tick). El empuje entra por el buffer elastico: la goma
  forma sag de equilibrio (0.104 con strength 200) y al cortar el
  viento VUELVE (rec=0.0000 tras 600 ticks). dir NULL/strength 0 =
  calma; Init resetea calma y fase.
- **Dos mundos**: época = banderas/hierba de los 90 (fuerza senoidal
  barata por frame); moderno = rafaga como onda simple sin ruido caro.
- **Demo v0.3.0**: tecla V alterna calma/brisa; HUD lo muestra.
- **Doble pasada**: oráculo 31→40/40 (9 checks nuevos: calma 0.00e+00,
  sag 100x la calma, equilibrio acotado (d300=d600=0.104), vuelta al
  cortar, monotonía de fuerza x4 (0.052→0.207), rafaga sin NaN,
  honestidad NULL/0, determinismo bit a bit, presupuesto Tick con
  viento 4096 verts = 0.0080 ms ≤ 0.1 ms) + puente 6/6 + ghost OK.
  RLSW/Xvfb EXIT 0. ROADMAP: cerrado el punto 2. Nota de afinación del
  oráculo: el equilibrio del modelo es w·k/(1−k) con k=rec·damp — las
  fuerzas del test se calibraron a esa dinámica (no se tocó el modelo
  de impactos existente).

## UNIDAD — morph targets (v0.4.0, 2026-12-15 ~04:50 UTC)

- **Qué**: `RLDF_SetMorph`/`RLDF_MorphWeight` — mezclar dos buffers
  declarados: pos = base + (target−base)·w, peso recortado a [0,1].
  Misma filosofía que los operadores (transform de autor sobre base,
  antes de golpear): los impactos posteriores componen encima.
- **Dos mundos**: época = morph targets de los FPS de los 90 (Quake,
  frames alias); moderno = re-cooking determinista por peso.
- **Demo v0.4.0**: tecla M alterna target (ola congelada) con peso
  oscilante sin(t·2); HUD lo muestra. RLSW/Xvfb EXIT 0.
- **Doble pasada**: oráculo 40→51/51 (11 checks nuevos de morph: w=0
  base exacta, w=1 target exacto, w=0.5 punto medio exacto, clamp de
  w=5/w=-3 sin overshoot, NULL quita, composición con impacto 1.4847,
  id/count inválidos rechazados, presupuesto < 0.01 ms) + puente 6/6 +
  ghost OK. ROADMAP: cerrado el punto 3.

## UNIDAD — solver PBD suave (2026-12-15 ~04:29 UTC)

- **Qué**: `RLDF_SetPBD(meshId, stiffness, iterations)` +
  `RLDF_PBDConstraints(meshId)` — cohesion tipo soft body: restricciones
  de distancia sobre los 4 vecinos-K de cada vertice EN EL REPOSO
  (topologia O(n^2) construida UNA vez, sin malloc, 16384 restr max),
  proyectadas en el Tick tras la recuperacion elastica con
  Gauss-Seidel de orden fijo (determinista), correccion a mitades
  escalada por stiffness ∈ [0,1] (tope 16 iteraciones). NO integra: es
  una capa de cohesion — impactos/viento/operadores/morph componen
  antes, PBD suaviza despues. Apagable (stiffness/iterations <= 0) y
  reactivable (reconstruye topologia).
- **Dos mundos**: epoca = Jakobsen 2001 ("Advanced Character Physics",
  Hitman): Verlet + relajacion de restricciones con 1-3 pasadas, el
  estandar de telas en juegos de hardware limitado. Moderno = PBD/XPBD
  (Muller 2007, Macklin 2016): separacion proyeccion/integracion,
  correccion repartida y escalada por stiffness. Fusion: la proyeccion
  barata de la epoca + la formulacion parametrizada moderna; sin
  integracion (este modulo es cinematico, no motor de fisicas).
- **Doble pasada**: oraculo 51→63/63 (12 checks nuevos: activacion y
  conteo de restricciones, hoja en reposo = identidad exacta 0.00e0,
  cohesion real — desviacion de aristas tras impacto 0.02 sin PBD →
  0.00 con PBD —, coreografia bit a bit, apagado por stiffness 0 y
  iterations 0, reactivacion, honestidad de ids, malla 4096 verts con
  8129 restricciones, presupuesto Tick+PBD = 0.27 ms ≤ 0.5) + puente
  6/6 + ghost OK. Demo v0.5.0: tecla B / flag --pbd (stiffness 0.6,
  4 iters); RLSW/Xvfb EXIT 0, captura verificada por pixeles (quirk
  BGR+flip): escena + HUD con B pbd en la barra de teclas.
- **ROADMAP Deform**: solo queda el hook de Fisicas (8), bloqueado por
  dependencia (el modulo no existe; el consumidor hace de puente ya hoy).

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 00:10 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/deform/captura_antes.png` (frame 40, pre-impacto) y
  `../../examples/deform/captura_final.png` (frame 240, abolladura presente) — raylib 6.0
  + Xvfb/llvmpipe, EXIT 0. Comando exacto en README (target `make glshot`).
- `../../test/deform/pixel_oracle.py` — dos modos: estructura (fondo 3D + wireframe +
  HUD) y par de capturas con exigencia de diff ≥ 0.3% muestreado (medido:
  0.62% = 357/57600 px, la abolladura llega al render). PIXEL_ORACLE_OK.
- `../../test/deform/ultima_corrida.log` — corrida completa: oráculo 63/63 + puente
  6/6, ghost OK, sonda R9 OK, costes a -O2 dentro de contrato, ASan
  limpio salvo los checks de presupuesto bajo sanitizador (contrato a
  -O2 nativo, precedente gconf/gphys — documentado en el log), demo
  visual EXIT 0, pixel oracle OK.
- Presupuesto de rendimiento documentado en el README.

**MADURO** según los 4 requisitos del registry.
