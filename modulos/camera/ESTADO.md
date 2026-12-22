# ESTADO — ProtoLab/camera (modulo 3)

- Sesión ALFA 2026-12-15 (inicio 02:51 UTC). Módulos anteriores cerrados:
  Telemetría (14) · Audio (16) · Post-proceso (18).
- v0.1.0 — UNIDAD 1 verde: núcleo de decisión de cámara.
  - `src/rlc.h` API pública: tomas 2D/3D (`RLC_MAX_SHOTS` 16), corte seco vs
    **blend con smoothstep** parametrizado en segundos, **shake por trauma²**
    con decaimiento lineal y offset/rotación máximos declarados, **handheld**
    por toma (amplitud + frecuencia), lectura de la transformada final
    (Get2D/Get3D), compile-out `-DRLC_DISABLED` (sección ghost incluida).
  - `src/rlc_core.c`: matemática pura, sin raylib, sin malloc, determinista
    (ruido = 3 senos encadenados, la tabla barata de la época; easing =
    smoothstep t²(3−2t)). docs/MOTOR.md (dos mundos) escrito ANTES de
    programar, como exige la orden.
  - `../../test/camera/test_core.c`: **38/38 checks en verde** con números exactos.
    Detectó 2 fallos ANTES del commit (ambos del oráculo, no del núcleo):
    el test esperaba el final del blend invertido (iba HACIA wide, no hacia
    close) y el primer `Go` tras `Init` es corte por diseño (no hay toma
    previa de la que fundir) — decisión documentada en API.md.
  - **Coste medido: 0.00007 ms/tick con 16 tomas activas + trauma + handheld**
    (contrato ≤ 0.01 ms; ~140× de margen). Cero malloc.
- v0.2.0 — UNIDAD 2 verde: capa raylib + demo "el plato".
  - `src/rlc_raylib.h`: `RLC_Apply2D`/`RLC_Apply3D` vuelcan la transformada
    final del núcleo a `Camera2D`/`Camera3D` (target/zoom/rotation y
    position/target/fovy). La capa no decide nada.
  - `../../examples/camera/demo.c`: 3 tomas (wide/close-handheld/dutch 12°), corte con 1/2/3,
    fundido de 1 s con B, trauma con ESPACIO, handheld con H, WASD mueve la
    toma activa. **Se mide con Telemetría (14) por su API pública**
    (scope `camera_tick` + overlay F1; dependencia declarada en README y
    Makefile — mismo camino que audio y postfx).
  - Validada contra stub de raylib: compila sin warnings, enlaza, corre y
    captura (`--shot`); `make test` sigue 38/38; `make ghost` verde.
- v0.3.0 — UNIDAD 3 verde: docs/API.md (decisiones + errores comunes),
  docs/ROADMAP.md (4 fases) y este ESTADO. MOTOR.md se entregó en la unidad 0
  (antes de programar, como manda el método).

## Estado de madurez del módulo (regla de la orden admin)

- Oráculo en verde: **SÍ** (38/38 checks con números exactos + modo fantasma
  + presupuesto de coste verificado).
- Parametrización probada: **SÍ** (duración de blend por llamada, decay/
  offset/rotación del shake, amplitud/frecuencia del handheld por toma,
  número de tomas — todo con test de números exactos o límite).
- Doc al día: **SÍ** (MOTOR dos-mundos ANTES del código, API con decisiones
  y errores comunes, ROADMAP 4 fases, README con dependencia declarada).
- Demo sólida: **validada contra stub (0 warnings, corre, captura)**; la
  corrida con GPU/display real queda **BLOQUEADA POR ENTORNO** (sin X11 ni
  raylib ni sudo en este sandbox; mismo bloqueo que Telemetría/Audio/PostFX).
  Acción para el COORD/admin: `make demo` en el laboratorio y revisar en
  movimiento trauma (ESPACIO) y handheld (H).

- v0.3.1 — DOBLE PASADA (orden COORD U57), con números:
  - PRIMERA (headless): oráculo re-corrido — 38/38 checks, coste
    0.00007 ms/tick, ghost verde.
  - SEGUNDA (raylib 6 REAL, RLSW software + Xvfb, setup U56 ejecutado):
    `demo --shot --frames 240` corre limpia y la captura se verificó por
    análisis de píxeles (escena completa 960x540 con contenido). Ajustes
    que salieron de esta pasada: la demo llevaba FLAG_VSYNC_HINT, que en
    el camino software de rlsw cae en `RGFW_window_swapInterval_OpenGL`
    sin contexto GL y revienta (segfault) — quitado (el software renderer
    no necesita vsync); falta de `<math.h>` para `sinf` corregida.
  - Re-lectura contra la doc: API usada = API docada; dependencia
    declarada (solo demo: Telemetría por API).

## Siguiente módulo de la lista ALFA

**Partículas (1)** — según el orden obligatorio (5º de la lista).

ACUSE [R01] (ALFA) - 2026-12-15 ~03:50 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: 38/38, coste 0.00007 ms/tick; demo real EXIT 0, captura verificada

## UNIDAD puente — Ruta 3D → Cámara (2026-12-15)

- **Qué**: composabilidad SOLO API pública entre tres módulos: el mazo
  procedural + campo fBm dan waypoints, `RLR3_AddRoute` los convierte en
  ruta Catmull-Rom de 256 puntos, y esa ruta conduce la toma 3D de la
  cámara (`RLC_AddShot3D`/`MoveShot`/`Tick`/`Get3D`). Oráculo nuevo
  `../../test/camera/test_bridge_route.c`, target `make bridge`, integrado en
  `make test`.
- **Evidencia**: 7/7 PASS (oráculo base 38/38 sigue en verde). La cámara
  sigue la ruta punto a punto (< 1e-4), arranca en el primer waypoint y
  aterriza en el último, vuelo determinista bit a bit, trauma decae
  monotónico hasta 0.
- **Dependencias declaradas**: `procedural`, `representa3d` (solo este
  oráculo; la demo de cámara sigue dependiendo solo de Telemetría).

- v0.4.0 — UNIDAD 4 verde (B9, contrato S3 §2D): capa de seguimiento 2D.
  - `src/rlc2.h` + `src/rlc2_core.c`: anchor modes (drag-center vs
    fixed-top-left), límites por lado con clamp por modo (centro u origen),
    suavizado por VELOCIDAD exponencial exacto para dt variable
    (p += (d-p)(1-e^(-k·dt)); dos medios pasos = un paso, verificado),
    drag margins por lado con offset acumulado (solo el exceso arrastra),
    zoom por eje (inválido se ignora) y teleport con reset del suavizado.
  - Oráculo `test_cam2d.c`: **26/0** con números exactos (k=ln2 → factor
    1/2) + ESPEJO GOLDEN de 6 frames verificado a mano
    (`../../test/camera/golden/camera_cam2d_trace.golden`) + fantasma `ghost_cam2d.c`
    ok. `make test` íntegro: 38/38 + puente 7/0 + rlc2 26/0. ASan limpio.
  - **Coste medido: 14.7 ns/update** (márgenes + límites + exponencial
    activos; contrato ≤ 0.01 ms, ~680× de margen). Cero malloc, cero relojes.
  - Contrato: `docs/CAM2D.md` (2D). Fuera de alcance anotado: frustum-offset
    3D (unidad propia sobre rlc/Get3D), Doppler (audio), multihilo.
  - Fricción medida: 2 bugs del núcleo detectados por el oráculo ANTES del
    commit (clamp de límites trataba el ancla como origen también en
    drag-center, y restaba media vista en vez de la vista completa en
    fixed-top-left) + 2 expectativas del propio oráculo corregidas (exceso
    tras margen asimétrico; SetZoom inválido no cambia el zoom actual).
  - ACUSE [R03] (ALFA) - 2026-12-16 ~04:20 UTC - unidad B9 cerrada con oráculo verde y contrato docado

- v0.5.0 — UNIDAD 5 (B9/S3 §3D): frustum con offsets (proyección asimétrica).
  - `RLC_Shot.offX/offY` (fracción de media pantalla, clamp [-1,1]),
    `RLC_SetFrustumOffset(id, ox, oy)` (id inválido ignorado) y
    `RLC_Get3DExt` que añade los offsets al Get3D (back-compat). El offset
    se copia al estado de frame en Tick y se INTERPOLA en el blend con el
    mismo smoothstep que fov/zoom (verificado: e=0.5 → mitad exacta);
    shake y handheld NO lo tocan. Render-to-texture asimétrico y
    split-screen caen del par (offX=±0.5 = media pantalla por ojo).
  - Oráculo `test_frustum.c`: **11/0** con números exactos (defaults,
    clamp, id inválido, corte vs blend, shake inmune). `make test`
    íntegro: 38/38 + puente 7/0 + rlc2 26/0 + frustum 11/0. ASan limpio.
  - La capa raylib construirá la matriz de proyección con los offsets
    (unidad de integración posterior; el núcleo ya emite el dato).
  - ACUSE [R09] (ALFA) - 2026-12-16 ~06:00 UTC - bloque 3D de S3 cerrado; contrato S3 COMPLETO (2D + frustum + ojo/mundo en rlpf/rlight)

- v0.6.0 — UNIDAD 6 (R4 del MANIFIESTO-PARIDAD): órbita + entorno.
  - Núcleo (`rlc.h`/`rlc_core.c`): `RLC_Orbit` (target/radius/azimuth/
    elevation/fov — az=0 mira a +X, crece hacia +Z; elevación se acota a
    ±89°) y `RLC_SetOrbitShot(name, o)` que CREA O REUTILIZA la toma por
    nombre (sin realloc en el camino caliente) y la ACTIVA con corte seco.
    Entorno `RLC_Env`: niebla LINEAL por distancia (`RLC_FogFactor`,
    `RLC_FogColor` — lerp color→niebla), cielo por gradiente cenit/horizonte
    según el rayo (`RLC_SkyColor`), tonemap CPU `RLC_ToneColor`
    (0=none, 1=reinhard, 2=aces aprox Narkowicz) + exposure acotado.
    Honestidad técnica: la niebla es PER-OBJECT/PER-VERTEX en CPU (técnica
    de la época) porque el backend de shaders de RLSW sigue pendiente
    (misma restricción que el bloom de postfx).
  - Capa raylib (`rlc_raylib.h`): `RLC_ApplyEnv3D` (clear color = cielo
    según la dirección de vista de la toma) y `RLC_ObjectFog` (color de
    objeto ya mezclado con la niebla por distancia). `RLC_Apply3D` ahora
    fija up=(0,1,0) si quedó a cero (up nulo = matriz degenerada: la demo
    renderizaba solo el cielo — cazado comparando píxeles con un mini 3D).
  - Oráculo `../../test/camera/test_env.c`: **41/41** con números exactos: defaults
    (near=10/far=100, tonemap 0, exposure 1), fog factor exacto en
    0/10/30/50/1000 + niebla apagada con near>=far, lerp de fogColor exacto
    (f=0.5 → 0.3 sobre negro con niebla 0.6), cielo cenit/horizonte/medio,
    reinhard 1→0.5 y 2→2/3, aces 1→2.54/3.16≈0.8038, exposure 2→2/3,
    clamps de SetEnv, órbita pos exacta (az=0→target+(r,0,0); az=90→+Z;
    elevación ±90 acotada a ±89), args malos → -1 sin tocar la toma activa,
    reutilización de toma por nombre y **determinismo ×2 memcmp**.
    `make test` íntegro: 38/38 + puente 7/0 + rlc2 26/0 + frustum 11/0 +
    cam2d 7/7. ASan limpio en core/env/frustum.
  - **Bugs que el oráculo/la demo cazaron ANTES del commit**: (1) `RLC_Init`
    no aplicaba el entorno por defecto (S_env a ceros hasta el primer
    SetEnv) — fix en Init con declaración adelantada; (2) `S_env` declarado
    después de su primer uso — movido arriba; (3) up=(0,0,0) en Camera3D
    (ver arriba); (4) `TakeScreenshot` después de `EndDrawing` vuelca un
    buffer vacío bajo RLSW — movido antes (y la captura se verifica por
    histograma de píxeles, no a ojo).
  - Demo `../../examples/camera/demo_r4.c` + `make r4` (y `r4-asan`): escena 3D de la época
    — terreno de losetas con niebla por objeto, pilares que se desvanecen
    con la distancia, cubo actor central, cielo gradiente, cámara orbital
    girando 20°/s; teclas +/- radio, flechas elevación, T tonemap, F niebla.
    Paso fijo 60 Hz (el tiempo real rompía el determinismo byte a byte).
    Corrida ×2 con `--shot`: **capturas byte a byte idénticas (cmp)**;
    contenido verificado por histograma (17 colores únicos: cielo, 4 verdes
    de losetas, actor dorado). ASan de la demo (60 frames): 0 errores.
  - ACUSE (ALFA) - 2026-12-16 - unidad R4 cerrada con oráculo verde; el
    criterio del manifiesto "cámara orbital + entorno" está servido por el
    núcleo y la capa (el backend de shaders sigue siendo deuda declarada).

## 2026-12-17 — Demo visual autónoma + oráculo de píxeles (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola en el
  sandbox + captura verificada por oráculo de píxeles. Hecho para camera.
- `make glshot`: compila `build/demo` y lo corre headless
  (`LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x720x24"`,
  240 frames) con `--shot glshot.png`; luego
  `../../test/camera/pixel_oracle.py glshot.png` (stdlib pura: PNG decoder con
  zlib+struct). Resultado: **PIXEL_ORACLE_OK — 960x540, negro 0.0000**,
  fondo cielo 28517 px, actor dorado 228 px, cartel de Telemetría 40 px,
  suelo de losetas 1680 px.
- Makefile: fallback de libs X11/GL cuando `X11ROOT` no está definido (el
  wildcard de una variable vacía evaluaba rutas del sistema que sí existen
  y enmascaraba el fallo); `-lraylib` antes de las X11 en el enlace.
- Suite intacta bajo ASan+UBSan: test_core 38/38, test_cam2d 26/26,
  test_frustum 11/11, test_env 41/41, test_bridge_route 7/7 — 0 errores.
- Coste re-verificado: 0.00007 ms/tick con 16 tomas activas (contrato
  <= 0.01 ms/tick), documentado en README.
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

## 2026-12-18 — Pase F0 v0.4.0: follow 3D + frustum + stacking (BRAVO)

- Ficha catálogo §1.1 de camera cerrada (puertas 1-2: docs/REFERENCIAS.md +
  docs/DISENO.md; commit 2086d51) y núcleo implementado (commit nucleo):
  tres features del hueco §1.1.
- **Follow 3D** (`RLC_Follow3D`): persecución exponencial por velocidad
  `p += (t-p)*(1-exp(-speed*dt))` por eje sobre la POSICIÓN de la toma
  activa, ANTES del blend/shake; id -1 apaga, no-op en 2D e inactivas.
- **Frustum** (`RLC_Frustum`, `RLC_FrustumSphere`): 6 planos analíticos de
  la transformada FINAL (post blend/shake/handheld), |n|=1, aspecto 4:3,
  near RLC_NEAR 0.1 / far RLC_FAR 100; esferas 1/0/-1; frustum-offset no
  altera planos (documentado); mirando vertical puro => 0 planos.
- **Stacking** (`RLC_Stack*`): vistas ordenadas Q8 con inserción estable
  por `orden`, tope RLC_MAX_STACK 8, validación de shot y rect.
- Stubs -DRLC_DISABLED actualizados (ghost verde).
- Oráculo `../../test/camera/test_f0.c`: **85 checks / 0 fallos** con golden de traza
  byte a byte (FNV-1a 2797657721, 3 corridas idénticas) y presupuestos
  duros (Tick+follow 0.00001 ≤ 0.0005, Sphere 0.00004 ≤ 0.0002, Push
  0.00000 ≤ 0.0001; holgura ASan ×10 documentada como audio/gworld).
- Suite previa intacta: 38+26+11+41+7 + ghosts rlc/rlc2 — TODO VERDE;
  ASan limpio.
- Demo "el plato" extendida: tecla 4 (o `--mode3d`) activa la toma cine3d
  con follow de grúa del actor, stack declarado cada frame y culling real
  de columnas por `RLC_FrustumSphere`; captura 2D por defecto SIN CAMBIOS
  (md5 idéntico a la evidencia commiteada) y PIXEL_ORACLE_OK; 3 corridas
  byte a byte idénticas; ruta 3D verificada headless (0% negro, actor y
  HUD v0.4.0 visibles).
- Estado: **F0 CERRADO** (8/8 puertas), ficha catálogo §1.1 completa;
  auditoría entre pares abierta.
