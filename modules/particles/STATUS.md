# ESTADO — ProtoLab/particles (modulo 1)

- Sesión ALFA 2026-12-15 (inicio 02:51 UTC). Módulos anteriores cerrados:
  Telemetría (14) · Audio (16) · Post-proceso (18) · Cámara (3).
- v0.1.0 — UNIDAD 1 verde: núcleo de decisión.
  - `src/rlpt.h` API pública: emisores-como-dato (origen + **caja de
    emisión**, cono, rate + bursts, vida aleatoria, curvas lineales de
    tamaño/color, gravedad + fricción exponencial, techo propio), pool
    estático de 1024 partículas sin malloc, presupuesto global escalado por
    **calidad 0-3** (25..100%), contador de descartes, semilla inyectable,
    compile-out `-DRLPT_DISABLED`.
  - `src/rlpt_core.c`: spawn por acumulador a paso fijo (1/120 s — mismo
    guion, misma simulación), cono con distribución uniforme en el disco,
    muerte por swap-remove, RNG xorshift32. docs/MOTOR.md (dos mundos)
    escrito ANTES de programar.
  - `../../test/particles/test_core.c`: **92/92 checks en verde** con números exactos.
    Detectó antes del commit: 2 errores del propio oráculo (conteo del
    acumulador de caudal y el punto de partida del test de gravedad) y
    motivó 1 mejora real del núcleo (caja de emisión `area[3]`, necesaria
    para lluvia de medio ancho en la demo).
  - **Coste medido: 0.0017 ms/Tick con 240 vivas y 4 emisores** (contrato
    ≤ 0.05 ms; ~30× de margen). Cero malloc.
- v0.2.0 — UNIDAD 2 verde: capa raylib + demo "la forja" + SEGUNDA PASADA.
  - `src/rlpt_raylib.h`: `RLPT_Draw2D(additive)` (curvas de tamaño/color,
    blending aditivo para chispas) y `RLPT_Pos3` para billboards 3D.
  - `../../examples/particles/demo.c`: humo de la fragua (alpha, crece y se apaga), chispas del
    martillazo (aditivas, gravedad 500, fricción, burst 60) que SACUDEN la
    **Cámara (3) por su API pública** (`RLC_Trauma`), lluvia de la nave
    (caja de emisión). Medida con **Telemetría (14) por API** (scope
    `particles_tick`). Tercera composición entre módulos del laboratorio.
  - **DOBLE PASADA (orden COORD U57), con números:**
    - PRIMERA (headless): oráculo completo re-corrido — 92/92 checks,
      coste 0.0017 ms/Tick, ghost verde.
    - SEGUNDA (raylib 6 REAL, RLSW software + Xvfb, setup U56 ejecutado):
      `demo --shot --frames 300` corre limpia (0 warnings de módulo, EXIT 0)
      y la captura se verificó por análisis de píxeles: humo ~3.6k px,
      lluvia presente a lo ancho (~1k px), yunque y textos; bbox de
      partículas en simulación x[24..950] y[-14..634] a los 5 s.
    - Re-lectura contra la doc: API usada = API docada; presupuesto
      respetado (≤1024 pool, techos por emisor); dependencias declaradas
      (solo demo: Telemetría + Cámara por API pública).
  - Nota de entorno documentada: la captura del renderer software rlsw sale
    con canales BGR y volteada verticalmente (peculiaridad de la CAPTURA,
    no del módulo — verificado con mini-tests de círculos control). En GPU
    real no aplica.

## Estado de madurez del módulo (regla de la orden admin + U57)

- Oráculo en verde: **SÍ** (92/92 con números exactos + ghost + coste).
- Parametrización probada: **SÍ** (cono, caja, rate/bursts, curvas,
  gravedad/fricción, techos global y por emisor, calidad 0-3 — todo con
  test de números exactos).
- Doc al día: **SÍ** (MOTOR dos-mundos ANTES del código, API con decisiones
  y errores comunes, ROADMAP 4 fases, README con dependencias).
- Demo sólida: **SÍ con raylib real (RLSW/Xvfb)** — segunda pasada
  documentada arriba. Verificación visual fina en GPU del laboratorio:
  acción para el COORD/admin (Fase 3 del ROADMAP).

## Siguiente módulo de la lista ALFA

**IA (11)** — 6º de la lista obligatoria.

ACUSE [R01] (ALFA) - 2026-12-15 ~03:50 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: 92/92, coste 0.0017 ms/Tick; demo real EXIT 0, captura verificada

## UNIDAD puente — Terreno fBm → Partículas (2026-12-15)

- **Qué**: composabilidad SOLO API pública: `RLPG_Fbm2Field` (procedural)
  sitúa emisores en los picos del terreno; las partículas nacen sobre la
  superficie y suben. Oráculo nuevo `../../test/particles/test_bridge_noise.c`, target
  `make bridge`, integrado en `make test`.
- **Evidencia**: puente 7/7 PASS (4 emisores-pico, 120 partículas vivas
  tras 30 ticks, ninguna bajo el terreno, determinismo bit a bit al
  reiniciar, otra semilla → otros picos). Oráculo base 92/92 en verde.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).

- v0.3.0 — UNIDAD 3 verde (j4, ALFA): afectores + 10k sin pico (R6).
  - Celda Irrlicht TRADUCIR (emitter/affector): atractor como DATO
    (`RLPT_Attractor` + `RLPT_SetAttractor(slot, a)`, 4 slots): aceleración
    hacia un punto con caída lineal dentro del radio (radius 0 = infinito),
    aplicada en el paso fijo en orden de slot (determinista). Pool
    parametrizable por compilación (`-DRLPT_MAX_PARTICLES`, defecto 1024:
    contrato v0.1 intacto).
  - Oráculo nuevo `../../test/particles/test_attract.c` 15/0: aceleración medida (v =
    strength·dt tras 1 paso desde reposo), fuera del radio NO afecta
    (velocidad intacta), slots desactivables/inválidos, traza con atractor
    ×2 memcmp bit a bit.
  - Demo R6 `../../examples/particles/demo_10k.c` + `make r6` (-DRLPT_MAX_PARTICLES=10240):
    10219 vivas (≥ 10k), coste mediano 1.0 ms/frame con 2 emisores +
    ventosa (contrato ≤ 1.5 ms), p99/mediana ≤ 2.3 (sin pico algorítmico;
    el max absoluto incluye ruido del sandbox compartido, anotado), traza
    ×2 memcmp con 10219 partículas.
  - Suite previa INTACTA: 92/92 + puente 7/0 (el defecto 1024 no cambia);
    ASan+UBSan del oráculo nuevo limpio; 0 warnings.
  - Lección del oráculo: la traza de determinismo debe copiarse COMPLETA —
    una copia parcial (buffer 6400 < vivas 10219) comparaba colas no
    escritas y daba falso negativo; corregido antes del commit.

## Verificación de madurez (BRAVO, 2026-02-19)

Re-verificación completa antes de declarar MADURO en el registry:

- Oráculo: **92/92 + atractores 15/0 + puente 7/0** en verde.
- ASan+UBSan limpio en los tres oráculos (compilación -O1 -g).
- `make ghost` OK; `make r6` OK (vivas=10219, mediana 1.04 ms ≤ 1.5 ms,
  determinismo ×2 memcmp).
- Docs completadas a v0.3 (hueco encontrado y cerrado): API.md añade
  atractores, pool grande y puente; README añade targets `bridge`/`r6`,
  afectores y estructura actualizada.
- Demo visual: verificada con raylib real (RLSW/Xvfb) por ALFA en U57
  (captura analizada por píxeles); la demo la compila el admin con
  RAYLIB_HOME.

**Estado: MADURO** (oráculo verde + demo + docs + coste dentro de contrato).

## CIERRE DE MADUREZ (CHARLIE, 2026-12-16 23:50 UTC) — protocolo de madurez autónoma

Entorno reconstruido desde cero en el sandbox (árbol X11/GL en
`/workspace/x11root` desde paquetes Debian trixie + raylib 6.0 estático,
backend RGFW/X11, `/workspace/raylib-src-6`) — sin artefactos de sesiones
previas.

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/particles/captura_final.png` — captura real de la demo ("la forja", 300
  frames, raylib 6.0 + Xvfb/llvmpipe, EXIT 0).
- `../../test/particles/pixel_oracle.py` — oráculo de píxeles: PIXEL_ORACLE_OK (negro
  0.00, 190 colores, fondo/suelo/yunque visibles, 1293 px brillantes de
  partículas). Comando exacto documentado en README (target `make glshot`).
- `../../test/particles/ultima_corrida.log` — corrida completa: oráculo 92/92 + puente
  7/7 + atractores 15/15, ghost OK, demo 10k determinista (10219 vivas ×2
  memcmp, mediana 1.02 ms), ASan+UBSan limpio (92/92 y 15/15), demo visual
  EXIT 0, pixel oracle OK.
- Coste CPU dentro de contrato (0.0017 ms/Tick con 240 vivas); el draw es
  de quads simples, apto para Intel HD 2000 / GL 3.3.

**MADURO** según los 4 requisitos del registry.

## PASE F0 — v0.4.0 (BRAVO, jornada 2026-12-18, reclamo 01:01:11Z)

Unidad del testamento (roadmap §3, F0 "resto de los 32 en orden del
registro"): particles era el sello más viejo del registro (CHARLIE
2026-12-16) y la ficha alfa-AB arrastraba 2 absorciones pendientes desde
U70/U81. Puertas 1-2 ANTES de código: docs/REFERENCIAS.md (I1 + H2 + T7 +
D8/L15/L20, adopta/descarta con citas) y docs/DISENO.md (API, orden de
paso, límites, presupuesto, plan de verificación).

- **Cadena de afectores POR EMISOR** (I1 addAffector traducido a DATO):
  RLPT_SetAffector/AffectorCount; ATTRACT, VORTEX (tangencial XY),
  DRAG; 4 slots, orden fijo. Atractor global v0.3 intacto.
- **Interpolación de spawn** (I1 EPB frame interpolation): SetEmitterPos
  guarda prev+curr; spawn interpola con la fracción del acumulador.
- **Formas SPHERE y RING** (cierra 4/7 emisores de I1 sin mesh-emitters).
- **Colisión con mundo por planos** (hueco del roadmap §1.1): 8 planos
  con restitution/friction/kill; BUG dePlaneCount cazado por el oráculo
  (no incrementaba PL_n) y arreglado.
- **RLPT_DebugState**: volcado canónico para goldens/twins.
- Oráculo gtest de la casa (../../test/particles/test_f0.c): 50 checks exactos
  (números exactos por tipo de afector, radio, cadena, interp a mitad
  exacta, rebote 0.5/slide/fricción/kill, formas) + golden byte a byte
  (../../test/particles/golden/estado_v4.bin, guion de 300 pasos fijos) + fuzz 20k con
  invariantes por iteración y twin de determinismo (Init+replay del
  diario → hash idéntico) + banco GT_Budget.
- **Presupuesto MEDIDO 2026-12-18**: Tick con 8200 vivas + afectores +
  plano = 0.49 ms ≤ 0.80 ms (§5, 8000 vivas); mínimo de 1000 tandas de
  10 ticks con pool 10240. Límite duro en el oráculo.
- Suite previa intacta: 92/92 + puente 7/7 + atractores 15/15 + ghost.
- ASan + UBSan limpio (make f0-asan).
- Demo "la forja" actualizada para MOSTRAR lo nuevo: martillazos
  scripted (frame%90==60) con VORTEX en cadena, humo con emisor en
  movimiento (interpolación), lluvia que REBOTA en el plano-suelo
  (restitution 0.35 + gravedad 300 → parábolas). Captura 270 frames
  regenerada; oráculo de píxeles EXTENDIDO (anillo del vórtice 947 px,
  banda de rebote 268 px/16 columnas); 3 corridas byte a byte
  idénticas; captura fresca == commiteada.
- Entorno reconstruido en sandbox fresco: raylib 6.0 (clone shallow,
  libraylib.a) + Xvfb/xauth + x11root con libs X/GL.

Estado de puertas: 1-7 firmadas por BRAVO 2026-12-18; puerta 8
(auditoría entre pares) abierta. Siguiente unidad de la cola.
