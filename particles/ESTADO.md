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
  - `tests/test_core.c`: **92/92 checks en verde** con números exactos.
    Detectó antes del commit: 2 errores del propio oráculo (conteo del
    acumulador de caudal y el punto de partida del test de gravedad) y
    motivó 1 mejora real del núcleo (caja de emisión `area[3]`, necesaria
    para lluvia de medio ancho en la demo).
  - **Coste medido: 0.0017 ms/Tick con 240 vivas y 4 emisores** (contrato
    ≤ 0.05 ms; ~30× de margen). Cero malloc.
- v0.2.0 — UNIDAD 2 verde: capa raylib + demo "la forja" + SEGUNDA PASADA.
  - `src/rlpt_raylib.h`: `RLPT_Draw2D(additive)` (curvas de tamaño/color,
    blending aditivo para chispas) y `RLPT_Pos3` para billboards 3D.
  - `demo/demo.c`: humo de la fragua (alpha, crece y se apaga), chispas del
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
  superficie y suben. Oráculo nuevo `tests/test_bridge_noise.c`, target
  `make bridge`, integrado en `make test`.
- **Evidencia**: puente 7/7 PASS (4 emisores-pico, 120 partículas vivas
  tras 30 ticks, ninguna bajo el terreno, determinismo bit a bit al
  reiniciar, otra semilla → otros picos). Oráculo base 92/92 en verde.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).
