# ESTADO — ProtoLab/gstream (módulo 6, Carga y Descarga de 3D)

## v0.1.0 — U1+U2+U3: dos mundos + núcleo + demo + docs (2026-12-15)

**Qué**: director de escena determinista en C99 puro — el mundo se parte en
SECCIONES AABB descargables (época Build/Quake); frustum culling por 6
planos con test p-vertex (moderno); LOD discreto por umbrales de distancia
declarados por sección (hasta 4 escalones, época PS2); cola de carga FIFO
con PRESUPUESTO por tick (0 = 2 cargas, estilo World Partition + pantallas
de transición de la era PSX); descarga con HISTÉRESIS (unloadDist ≥
loadDist, cero thrashing); conteo de instancias por sección expuesto para
batching; listas del tick (visibles, recién cargadas, recién descargadas);
presupuestos parametrizables (maxSections 512, loadBudget 2, loadDist 80,
unloadDist 100 — todo 0 = defecto). La cámara es un DATO, no un objeto de
raylib. Sin malloc por tick.

**Bugs cazados por el oráculo y la demo (corregidos en el núcleo)**:
1. Plano far con signo invertido (`f·cam - far` en vez de `+ far`): nada
   resultaba visible jamás.
2. Normal de plano lateral construida con el CANTO del frustum en vez de
   `±right + sw·f`: el frustum rechazaba geometría legítima.
3. AABB degenerado (sin volumen) aceptado como sección.

**Evidencia**:
- Oráculo **912/912** checks y limpio bajo ASAN+UBSAN (fugas incluidas).
- Demo **8/8**: frustum delante/detrás, presupuesto 1/tick, histéresis sin
  thrashing, LOD 0/1/2 a 8/43/78 m, paseo de 80 ticks (pico 16 de 32
  secciones, 4 descargas, presupuesto jamás roto), instancing (40 copias →
  1 draw batcheable), determinismo de 60 frames en dos directores gemelos.
- Coste: GST_Tick de 512 secciones = 0.0023 ms (contrato ≤ 0.05 ms), cero
  malloc por tick.

**Semántica declarada**: la carga cierra el tick (encola y presupuesta en
el mismo); lo recién cargado se vuelve visible al tick siguiente.

**Estado del módulo**: MADURO para v1 (celdas + culling + LOD + streaming
presupuestado). Queda declarado para v2: PVS/portales precalculados sobre
estas mismas secciones y occlusion culling — el diseño los admite sin
cambiar la API.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 912/912; GST_Tick de 512 secciones 0.0021 ms <= 0.05. | Verificacion 2: demo 8/8 fases (0.0022 ms), determinismo misma camara = mismas listas. Relectura API-vs-doc: 12/12 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno (entrega listas, no renderiza).

## v0.2.0 — Paquete de evidencia de madurez (2026-12-17, OMEGA)

**Qué**: demo visual raylib 6 real "el director en pantalla"
(`../../examples/gstream/demo_visual.c` + `make glshot`) — las 32 secciones vistas desde
arriba con su estado real del tick (visible por LOD, cargada, en cola,
recién cargada/descargada), cámara-dato con cuña de frustum y HUD de
contadores. Trayectoria determinista: dos corridas misma `--frames` =
capturas byte a byte idénticas (cmp).

**Evidencia** (commit de este paquete):
- Oráculo 919/919 nativo y bajo ASan+UBSan limpio (`../../test/gstream/ultima_corrida.log`).
- `../../examples/gstream/captura_final.png` verificado por `../../test/gstream/pixel_oracle.py`
  (PIXEL_ORACLE_OK: 3 LODs presentes, cargadas, cámara, HUD; anti-negra).
- Presupuesto en README: GST_Tick 512 secciones = 0.0021 ms (<= 0.05).
- Referencias (docs/MOTOR.md §2): celdas presupuestadas World Partition,
  frustum p-vertex, LOD discreto, conteo de instancias.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox, TODA la evidencia REPRODUCE:
- `make test`: oráculo 919/919. `make asan` (address+undefined): 919/919
  limpio, GST_Tick 512 secciones = 0.0134 ms bajo ASan (≤ 0.05 nativo).
- Hallazgo y FIX de auditoría: `make glshot` no enlazaba en sandbox sin
  X11ROOT (`-lGLdispatch` incondicional). Corregido con el fallback de
  la casa (wildcard libGLdispatch.so + xvfb-run + LIBGL_ALWAYS_SOFTWARE).
- Post-fix: `make glshot` ×2 → PIXEL_ORACLE_OK (3 LODs + cargadas +
  cámara + HUD) y capturas byte a byte idénticas ENTRE SÍ (`cmp`).
  Nota honesta: el PNG re-generado difiere a nivel de bytes del
  commiteado (entorno de render distinto: compresor/llvmpipe); la
  evidencia visual se valida por el ORÁCULO (verde en ambas), no por
  igualdad de bytes con el PNG commiteado.
- Veredicto: MADURO se SOSTIENE (la evidencia era real; el bloqueador
  era solo el enlazado del target glshot, ya corregido).

## v0.3.0 — Unidad F0 (OMEGA, 2026-12-18)

**Alcance** (hueco roadmap §1.1): priorización por distancia, presupuesto
de IO, precarga predictiva. API v0.2 intacta (aditiva).

**Puertas**:
1-2. `docs/REFERENCIAS.md` (ficha cuartel gstream A/B Quake BSP: CONSERVAR
     + ABSORBER PVS-por-sección DECLARADO v2; relectura F2 bgfx B4
     getAvailTransient adoptada como GST_IoLeft; Godot World Partition;
     handmade-hero H2; idtech/doom3 descartados con razones) +
     `docs/DISENO.md` (contrato exacto de las 3 features + plan de
     verificación).
3.   `src/gstream.h` v0.3.0 (preloadDist/velBias/ioBudget + loadCost +
     GST_IoLeft/QueueCount/QueueAt) + núcleo: reordenado por tick en 2
     clases con desempate por índice, drenado con coste y anti-hambre,
     banda de precarga con histéresis extendida.
4.   `../../test/gstream/test_gstream_f0.c`: **33 checks, 0 fallos** + golden
     `f0_stream_v1.txt` (regen ×2, sha estable) + fuzz 12k modelo espejo +
     presupuesto GT_Budget. Suite 919/919 intacta.
5-6. `../../examples/gstream/demo_gstream_f0.c` headless (**13/13 fases EXIT 0**, `make
     f0demo`). Visual: evidencia v0.2 vigente (pixel_oracle re-verificado
     hoy); el HUD de recién cargadas refleja el nuevo orden.
7.   `../../test/gstream/ultima_corrida.log` regenerado (2026-12-18).

**Presupuesto (GT_Budget, gcc -O2)**: GST_Tick 512 secciones + cola llena
= **0.00265 ms** ≤ 0.05 ms (franja §5 gstream+gassets: 0.20 ms).

**Decisiones**: (a) dos CLASES en la cola (real > precarga) — la
predictiva jamás roba presupuesto a la banda real; (b) anti-hambre:
overshoot de a lo sumo UN coste cuando nada cargó en el tick; (c) el que
no cabe vuelve a la cola y se sigue con el siguiente (una carga menor
puede caber); (d) velocidad DERIVADA de cámaras inyectadas (delta de
posiciones): cero reloj de pared, replay bit-exacto con gnet; (e) coste =
PESO declarado por sección, no bytes: el núcleo jamás toca archivos.

**Fuzz honesto**: la primera versión del MODELO espejo olvidaba la regla
de descarga de v0.2 (453/12000 casos rojos); el defecto era del test, no
del núcleo — corregido el espejo, 0 anomalías.

**Fix de auditoría**: glshot en máquina fresca ahora añade
`-L$(X11ROOT)/usr/lib/x86_64-linux-gnu` (hallazgo CHARLIE).

**Estado**: F0 7/8 puertas; auditoría (puerta 8) abierta.
