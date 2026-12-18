# ESTADO — IA (11)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15** (anotado en primer commit
de Telemetría). Módulo iniciado: ~03:15 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo agente-como-dato (VERDE, commit 8835d7c)

- `docs/MOTOR.md` escrito ANTES de programar (dos mundos: selección por
  prioridad de los BT + giro limitado/turnos de época; descartadas sumas
  de fuerzas, nodos dinámicos, A* sin módulo de mundo).
- `src/rlia.h` + `src/rlia_core.c`: API init/tick/shutdown, 128 agentes
  estáticos sin malloc, percepción pura con cono, prioridades fijas
  HUIR > PERSEGUIR > ERRAR > idle, turnRate, arrive, wander 3-senos,
  calidad 0-3, compile-out `-DRLIA_DISABLED`.
- **Oráculo: 24/24 PASS** (`make test`), evidencia con números:
  - arrive: dist final 0.498 ≤ 0.5 tras 10 s de persecución.
  - flee: distancia a la amenaza ×5.4 (2.00 → 10.75) en 2 s; transición
    FLEE→WANDER al salir del pánico (verificada).
  - prioridad: FLEE gana a SEEK con ambos en rango; vuelve a SEEK sin amenaza.
  - transiciones por rango exactas (amenaza a 4 con pánico 5 → FLEE; a 50 → WANDER).
  - turnRate: tras 1 s gira EXACTAMENTE 90° (pos (-0.000, 1.000)).
  - wander acotado: deriva máx 7.37 < 30 en 10 s.
  - determinismo: misma semilla → diff de posición 0.000000.
  - presupuesto: Tick 64 agentes = **0.00039 ms** (límite 0.05; holgura ×128).
  - calidad 0: **0.00013 ms** (3× más barata que calidad 3, 0.00039 ms).
  - límites: rechaza agente 129, consultas fuera de rango y post-shutdown seguras.
- Ghost: compila fuera con `-DRLIA_DISABLED` (PASS).

### UNIDAD 2 — Demo "la cacería" + capa de dibujo + docs (VERDE)

- `src/rlia_raylib.h`: triángulo orientado por velocidad, color por estado,
  cono de visión opcional; `RLIA_DrawCfg` parametrizable.
- `demo/demo.c`: 9 presas (cobarde: panico 130, errar) + 1 cazador
  (persigue punto WASD); ESPACIO amenaza ON/OFF; F2/F3/F4 calidad; medido
  con Telemetría (14) por API (scope `ia_tick`, gauge `ia_agentes`,
  presupuesto 0.05 ms).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 24/24 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` con 240 y 500 frames,
    **EXIT 0**, captura verificada POR PÍXELES con el quirk conocido
    BGR+flip: presas errando (azul→amarillo BGR: 240/218 muestras),
    cazador (amarillo→azul BGR: 11/9), presas huyendo (rojo→azul profundo
    BGR: 507/523 en zona del rebaño (180,260)), fondo oscuro dominante.
  - Corrección de sesión aplicada de fábrica: sin `FLAG_VSYNC_HINT`,
    `<stdlib.h>`/`<math.h>` presentes.

## Sigue

- ROADMAP.md CERRADO: percepción multi-objetivo, separación local,
  alarma propagada y roles de manada HECHOS (oráculo 51/51). El hook de
  pathfinding está CUBIERTO POR EL PUENTE (tests/test_bridge_route.c:
  ruta RLR3 → agentes IA); falta solo el módulo Físicas para mundo
  dinámico (ver Bloqueos).

## Bloqueos

- Ninguno. (Físicas/mundo no existe: diseñado sin él, hook documentado.)

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

## UNIDAD puente + BUG GRAVE cazado — Ruta 3D → IA (2026-12-15)

- **BUG GRAVE corregido en el núcleo**: en modo `RLIA_PLANE_3D` el eje Z
  NUNCA se movía (`vel[2] = 0` fijo en el steering) y la llegada ignoraba
  Z: un objetivo desplazado solo en Z hacía que el agente se detuviera
  CREYENDO haber llegado (a 9 unidades reales). Cazado por el puente
  ruta→IA; ningún chequeo anterior probaba 3D (el oráculo base era todo
  2D).
- **Fix**: convención raylib Y-arriba — heading mueve el suelo X,Z; la
  altura Y persigue al objetivo con deriva amortiguada (±60% maxSpeed);
  distancias de decisión, arrive y CanSee en 3D completo. Documentado en
  docs/API.md.
- **Regresión sellada**: 4 chequeos 3D nuevos en el oráculo base
  (24 → **28/28 PASS**): Z se mueve, llega a objetivo solo-Z, deriva
  vertical, CanSee respeta distancia 3D.
- **Puente** `tests/test_bridge_route.c` (`make bridge`, en `make test`):
  **7/7 PASS** — agentes patrullan 16 waypoints de la ruta
  procedural→RLR3, percepción sobre la ruta, determinismo bit a bit,
  presupuesto 64 agentes = 0.00015 ms/tick (contrato ≤ 0.05).
- **Dependencias declaradas**: `procedural`, `representa3d` (solo este
  oráculo).

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada: Verificación 1: oráculo 28/28 + puente 7/7 re-corridos hoy, en verde (incluye la regresión 3D del fix PLANE_3D). Verificación 2: demo RLSW/Xvfb EXIT 0, captura verificada por píxeles (quirk BGR+flip), API cotejada contra doc.

## UNIDAD — percepción multi-objetivo (2026-12-15 ~05:30 UTC)

- **Qué**: `RLIA_NearestVisible(id, positions, n)` — de una lista de
  posiciones candidatas devuelve el ÍNDICE de la MÁS CERCANA que el
  agente ve (usa su seeRange y su seeFovDeg vía CanSee); -1 si ninguna,
  si la lista es NULL o n<=0. Escaneo lineal O(n) honesto, sin malloc.
- **Dos mundos**: época = el target-más-cercano de los shooters de los
  90 (linear scan); moderno = igual — para n pequeño el escaneo lineal
  gana a cualquier estructura espacial.
- **Doble pasada**: oráculo 28→33/33 (5 checks nuevos: elige la más
  cercana de las visibles, ninguna visible = -1, el cono FOV filtra a
  la de atrás, honestidad NULL/n=0/id, presupuesto 32 candidatas =
  0.001 ms ≤ 0.02 ms) + puente 7/7 + ghost OK. RLSW/Xvfb EXIT 0 (demo
  sin regresión). ROADMAP: cerrado el punto 1.

## UNIDAD — separación local (2026-12-15 ~04:15 UTC)

- **Qué**: `RLIA_Separate(id, otherIds, n, radius, strength)` — los
  agentes del propio módulo dejan de amontonarse sin necesidad del módulo
  de Físicas (que no existe): repulsión con kernel 1-d/radius, solapamiento
  exacto resuelto con dirección determinista (`rlia_noise3`), empuje
  aplicado en el Tick como velocidad extra acotada a
  `strength·maxSpeed` y limpiado después. O(n) por agente, sin malloc.
- **Dos mundos**: época = separación de flocking de Reynolds (boids 1987,
  empuje local barato por vecinos); moderno = mismo principio, pero sin
  grafo de vecinos (n pequeño: la lista la da el juego), push acotado al
  presupuesto de velocidad del agente y determinismo total (semilla, no
  aleatorio por frame).
- **Doble pasada**: oráculo 33→39/39 (6 checks nuevos: dos cercanos se
  APARTAN d 0→85 en 2 s, coreografía repetida bit a bit, vecino fuera de
  radius = sin empuje con seek desactivado, honestidad radius 0/id
  inválido/NULL sin crashear, presupuesto 31 vecinos = 0.006 ms ≤ 0.02)
  + puente 7/7 + ghost OK. Demo v0.2.0: tecla E activa la separación
  entre las 9 presas (radius 42, strength 0.6); RLSW/Xvfb EXIT 0, captura
  verificada por píxeles (quirk BGR+flip): escena + HUD con el toggle.
- **Sigue**: punto 3 del ROADMAP — alarma propagada (pánico contagioso).

## UNIDAD — alarma propagada (2026-12-15 ~04:26 UTC)

- **Qué**: `RLIA_SetAlarm(originId, hearerIds, n, radius, seconds)` — un
  agente que huye de verdad "grita" y contagia pánico a los que lo ven:
  hearers a < radius que CanSee al origin (rango/FOV propios) huyen de la
  amenaza del origin durante `seconds`, bypassando su panicRange (el
  pánico se contagia aunque el depredador quede fuera del alcance
  personal). Timer por agente decrementado en Tick; al expirar, decisión
  normal. O(n), sin malloc. El juego encadena (contagiado → origin del
  siguiente frame) para propagación en onda.
- **Dos mundos**: época = guardias de Commandos/Desperados y alarmas RTS
  (percepción por vista + contagio local); moderno = grafo de percepción
  explícito que el juego controla (lista de hearers), presupuesto
  acotado, determinismo total (sin aleatorio).
- **Doble pasada**: oráculo 39→51/51 (12 checks nuevos: origin huye de
  verdad, B sin alarma no huye, contagiado huye sin ver al depredador y
  se aleja de la amenaza heredada, coreografía bit a bit, expiración,
  no-ve-no-contagia (FOV 60), fuera de radius, origin sin amenaza real,
  honestidad, presupuesto origin+31 hearers = 0.00016 ms ≤ 0.02) +
  puente 7/7 + ghost OK. Demo v0.3.0: tecla R — cada presa en FLEE grita
  (radius 160, 1.5 s) y el pánico se propaga en onda; RLSW/Xvfb EXIT 0,
  captura verificada por píxeles (quirk BGR+flip): escena + HUD con los
  tres toggles (amenaza/separación/alarma).
- **Sigue**: punto 5 del ROADMAP — roles de manada (demo). El punto 4
  (hook pathfinding) queda bloqueado por dependencia: no existe módulo
  de mundo/rejilla que consultar.

## UNIDAD — roles de manada, demo (2026-12-15 ~04:40 UTC)

- **Qué**: demo v0.4.0 (tecla G / flag `--pack`): la presa 0 es LÍDER
  (persigue un punto itinerante en círculo) y las otras 8 son
  SEGUIDORAS (persiguen la posición del líder). Cero código nuevo en el
  core: los roles son composición de instintos sobre el MISMO núcleo
  (RLIA_SetParams con seekEnabled + RLIA_SetTarget por frame). La
  prioridad FLEE > SEEK del núcleo da gratis la ruptura de formación
  ante amenaza; la separación (E) y la alarma (R) componen encima.
- **Dos mundos**: época = colonias RTS y bandas de RPG (roles por
  tabla de parámetros sobre una IA única); moderno = mismo principio —
  rol = configuración, no subclase. El líder se marca con anillo.
- **Doble pasada**: oráculo 51/51 + puente 7/7 + ghost OK (sin cambios
  de core — la unidad es demostrativa). RLSW/Xvfb `--pack` EXIT 0,
  captura verificada por píxeles (quirk BGR+flip): anillo del líder
  presente (124 px), manada en SEEK agrupada, HUD con los 4 toggles.
- **ROADMAP IA**: los 5 puntos cerrados (4 = cubierto por el puente
  procedural→RLR3, sin reimplementar A*). Sin pendientes de código.

## 2026-12-17 — Paquete de evidencia del protocolo de madurez (BRAVO)

- Protocolo (commit 410eb70): demo visual que corre sola + captura
  verificada por oráculo de píxeles + presupuesto en README + oráculo y
  ASan verdes + log de corrida. Hecho para ia.
- `make glshot` (nuevo): compila la demo contra raylib 6 real (GL 3.3
  software, llvmpipe) y la corre headless bajo Xvfb 240 frames con
  `--shot`; luego `tests/pixel_oracle.py` (stdlib pura: PNG decoder con
  zlib+struct) verifica 960x540, **negro 0.0000**, presas errando en
  azul (14 px), cazador dorado (2 px), huida roja (12 px) y overlay de
  Telemetría (359 px). Dos corridas consecutivas: conteos idénticos.
- Makefile: fallback de libs X11/GL cuando `X11ROOT` no existe (antes
  enlazaba `-L/workspace/x11root/...` fijo, que rompía fuera del
  laboratorio); target `glshot` añadido.
- Suite intacta: oráculo 51/51 + puente 7/7, ghost OK, **ASan+UBSan
  limpio** en ambos binarios. Coste en README: Tick 64 agentes
  0.00039 ms (contrato <= 0.05).
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

## 2026-12-18 — Pase F0 v0.5.0: GOAP + pathfinding + oído + spawns (BRAVO)

- Reclamo en REGISTRO (2026-12-18T01:36:00Z) y puertas 1-2: docs/
  REFERENCIAS.md (ficha AB + D11 factory + D13 mensaje + contrato gnav,
  adopta/descarta con citas) + docs/DISENO.md (API exacta, límites,
  invariants del oráculo, presupuestos) — commiteados ANTES del código.
- Núcleo v0.5.0 (solo aditivo; campos nuevos al final de RLIA_Agent;
  stubs -DRLIA_DISABLED actualizados):
  - GOAP consulta pura: A* sobre máscaras uint32 con dominancia
    (open addressing 512), costes enteros, profundidad ≤ 6, ≤ 256 nodos,
    empate por slot ascendente, goal al expandir el nodo de coste mínimo
    (plan ÓPTIMO), cero malloc.
  - Seguimiento de waypoints: contrato GNAV_Path exacto (int16 pares),
    arrive propio por camino, HUIR cancela (prioridad), 3D = XZ con Y
    del target externo.
  - Oído radial: RLIA_CanHear sin cono/oclusión (3D incluye Y).
  - Spawns D11: cola FIFO deferida al Tick, free-list de índices (ids
    estables, sin swap-with-last), dropped tipado; AgentCount = vivos.
- Oráculo tests/test_f0.c: 203 checks / 0 fallos; golden de traza byte a
  byte (FNV-1a 3145315433, 3 corridas idénticas, idéntico bajo ASan);
  presupuestos duros (GoapPlan 0.00010 ≤ 0.05, Tick 64/32-path 0.00247
  ≤ 0.05, CanHear 0.000002 ≤ 0.0002, flush 0.00042 ≤ 0.01; holgura ASan
  ×10 documentada).
- Suite intacta: 58 + puente 7 + ghosts — TODO VERDE; ASan+UBSan limpio.
- Demo --goap: cazador que PLANIFICA (BUSCAR→PERSEGUIR sobre hechos) y
  sigue rutas de A* real de gnav (enlace declarado); captura por defecto
  SIN CAMBIOS (md5 = captura_final.png commiteada) + PIXEL_ORACLE_OK;
  modo goap verificado (0% negro, ruta verde + HUD, pixel_oracle --goap
  OK, evidencia demo/captura_goap.png).
- Estado: **F0 CERRADO** (8/8 puertas), ficha catálogo §1.1 completa;
  auditoría entre pares abierta.
