# ESTADO — ProtoLab/ginput (módulo 12, Input)

## v0.1.0 — primera unidad verde (2026-12-15)

**Qué es**: capa de señales hardware→juego. Acciones con nombre (binario y
analógico unificados: valor 0..1 + umbral por acción), fuentes de señales
crudas inyectables por adaptador (raylib/stub/red — Musi y LaneTK demostraron
por qué la captura debe ser sustituible), bindings múltiples OR re-enlazables
en caliente, dead zone ESCALADA por eje (estilo SDL), curvas
LINEAL/EXPO/BINARIA, sensibilidad e inversión, bordes Pressed/Released en el
contrato, snapshot único por frame (época: espejo de pad de SNES) y perfiles
de bindings serializables.

**Los dos mundos**: fusión documentada ANTES de programar en docs/MOTOR.md
(SDL2/new Input System/Godot/Steam Input × SNES/option screens/arcade).
Descartes con porqué: eventos de input (módulo 10), GUID/DB de SDL,
haptics/gestos, interacciones compuestas.

**Evidencia**:
- Oráculo del núcleo: **80/80 checks** (fuentes y acciones con errores
  explícitos, bordes sin repetición, OR de bindings, dead zone escalada con
  números exactos (0.6 → 0.5 con dz 0.2), curva BINARIA y EXPO (0.5 → 0.25),
  inversión niega la señal cruda (−0.8 → 0.7727 con dz 0.12), umbral con
  Pressed/Released por cruce, re-bind en caliente, presupuestos con
  GIN_ERR_FULL/ARG explícitos, perfiles: serializar/recargar/2 sesiones con
  fuentes ausentes = se saltan, no abortan; buffer corrupto = GIN_ERR_DATA).
- Capa raylib contra stub: **10/10** (traducción teclado/gamepad → señales,
  idempotencia de Connect, Poll dos veces no rompe bordes).
- Demo: **7/7 fases** (mapa de mandos, binario con bordes, analógico con
  digitalización de la era, re-bind en vivo, perfil en memoria, **integración
  gsave por API pública: el perfil sobrevive a un reinicio completo del
  proceso**, coste medido).
- **Coste medido**: `GI_Update` 0.000111 ms con 16 acciones + 32 bindings
  (restricción declarada ≤ 0.01 ms: 90× de margen; en el Celeron 847 el
  frame de 16.6 ms ni lo nota).

**Correcciones durante la unidad (medir antes de creer)**:
- Semántica de inversión fijada por el oráculo: niega la señal CRUDA (no
  `1-x`) — con −0.8 y dz 0.12 el valor procesado es 0.7727. La API.md quedó
  con la palabra exacta.
- `LoadBindings` salta bindings de acciones/fuentes ausentes (diseño: no
  aborta); el oráculo y la demo fijan la cuenta esperada en cada caso.
- La demo serializa el estado ACTUAL tras el remapeo en caliente (2
  bindings, no los 3 originales): el perfil refleja lo vivo, no lo inicial.

**Dependencias**: núcleo = NINGUNA (C99 puro). La capa raylib necesita
raylib en el proyecto consumidor (header-only). La demo demuestra la
integración con gsave (13) por API pública — el núcleo no la necesita.
Diseñado PARA ser consumido: Eventos (10) montará "si X ocurre, ejecutar Y"
sobre Pressed/Released; Red (15) usa el snapshot determinista.

**Siguiente**: ROADMAP propio si el ecosistema lo pide (per-jugador,
repeat/haptics, ratón relativo). El orden obligatorio de BRAVO manda pasar a
**Eventos (10)** — este módulo le da los bordes.

**Bloqueos**: ninguno.

## Verificación DOBLE (orden admin U57, 2026-12-15)

**PRIMERA (headless):** oráculo re-ejecutado: **80/80** + capa raylib contra
stub **10/10** (`make test`); demo re-ejecutada: **7/7** fases ("EL MANDO SE
REMAPEA SOLO").

**SEGUNDA (re-lectura contra la doc):** API del header comparada contra
`docs/API.md` — completa (0 funciones sin doc, verificado por diff
nombre a nombre); bindings, curvas y perfiles: sin contradicciones. La capa
raylib quedó validada contra stub (raylib real en el sandbox: ver nota U56
en gsave/ESTADO.md — InitWindow muere bajo Xvfb+rlsw incluso con el parche
aplicado a mano; el stub es la vía honesta hasta que el COORD lo resuelva).

**Bloqueos**: ninguno propio.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 80/80 checks + capa raylib (stub) 10/10; Update medio 0.000110 ms <= 0.01. | Verificacion 2: demo 7/7 fases (0.000111 ms). Ademas, capa fina ginput_raylib.h compilada y EJECUTADA contra raylib 6.2 REAL (rlsw software, ventana real bajo Xvfb, setup del cuartel): tec=0 pad=1 fuentes=2, 10 frames GI2_Poll+GI_Update dentro de InitWindow real, cierre limpio. API-vs-doc: 27/27 simbolos docados.

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 80/80 + capa stub 10/10, sin fugas ni UB.
**U59 (2026-12-15 04:29 UTC)**: `make rlcheck` — validación OPCIONAL permanente contra raylib 6.2 real (rlsw + Xvfb del cuartel): la capa fina compila, conecta teclado+gamepad, corre 10 frames en ventana viva y cierra limpio (`fuentes=2 fallos=0`). No forma parte del oráculo headless.

**U71 (2026-12-15 04:50 UTC)**: promesa "perfiles persistibles" convertida
a código VERIFICADO: `make persist` / `make persist-asan` — integración
OPCIONAL con gsave (13) por API pública, fuera del oráculo headless (que
sigue puro). El perfil viaja como BLOQUE VERSIONADO de gsave: sesión 1
remapea y commitea; apagón (Shutdown de ambos); sesión 2 recrea fuentes y
acciones, re-Lee el bloque, LoadBindings y el mando remapeado funciona
igual (binario y analógico). **26/26 checks**, ASAN/UBSAN limpio. Oráculo
headless intacto: 80/80 + stub 10/10. Dependencia declarada en README.

**U77 (2026-12-15 06:10 UTC) — receta multijugador + fix de LoadBindings**:
la afirmación del README ("perfiles de bindings ya existen para montar N
jugadores") pasa a evidencia: `../../test/ginput/test_multijugador.c` + targets
`multi`/`multi-asan` (OPCIONALES, fuera del oráculo headless). Dos
jugadores = dos espacios de acción (P1_/P2_) sobre fuentes distintas,
incluida una fuente COMPARTIDA (botones distintos, sin veto); ejes
cruzados con dead zone escalada verificada por número; contrato 0..1
docado (el eje negativo NO llega a la acción); perfil serializado
→ vaciado → recarga intacta; perfiles degenerados deterministas
(cabecera corta = GIN_ERR_DATA; count=0 = perfil vacío legítimo).
**30/30**, ASAN limpio, oráculo 80/80 y persist 26/26 intactos.
**Bug cazado y arreglado**: `GI_LoadBindings` NO limpiaba los bindings
previos (mezclaba), contradiciendo su doc "limpia y aplica" — U71 no lo
vio porque cargaba sobre init fresco. FIX: reemplaza tras leer count.
**U-A2 (2026-12-16, M2-5/A2 del BACKLOG, BRAVO): demo de aceptación del
MANIFIESTO-PARIDAD "remap en vivo persiste"** —
`../../examples/ginput/demo_ginput_remap.c` (composición SOLO por APIs públicas de ginput
+ gsave): sesión 1 juega con tecla 3, REMAPEA a tecla 7 dentro del bucle
(frame 20, UnbindAll+Bind sin reiniciar), la 7 salta, la 3 queda muerta y
el perfil remapeado se serializa a gsave (SetBytes + Commit); sesión 2 en
un mundo nuevo SOLO carga el perfil del save: la tecla 7 salta (el remap
SOBREVIVIÓ) y la 3 sigue muerta. Más gemelos: guion ×2 sin save, trazas
byte a byte (memcmp). 20/20 checks, ASAN+UBSAN limpio, 0 warnings;
targets `remap` / `remap-asan`. Oráculo 80/80 y capa raylib 10/10 intactos.

---

## v0.2.0 — DEMO VISUAL + paquete de madurez autónoma (OMEGA, 2026-12-17)

**Qué**: el input en pantalla (requisito del registry: demo visible).
`../../examples/ginput/demo_ginput_visual.c` — barras de acciones con el valor procesado,
pad virtual (botones + sticks con dead zone dibujada), traza de 240
frames de mover_x, bordes del frame. Entrada INYECTADA (determinista) en
`--auto`; teclado/pad reales por GI2 en interactivo. Núcleo intacto (ni
una línea): la demo solo consume la API pública.

**Evidencia**:
- **Demo visual corre sola en el sandbox** (Xvfb + raylib 6.2 RLSW
  software): `--auto` = **8/8 fases, EXIT 0** (borde Pressed exacto,
  dz+EXPO con el número exacto 0.5→0.4318→0.1865, remap en vivo, fps,
  captura + oráculo de píxeles en C).
- **Paquete committeado**: `../../examples/ginput/captura_final.png` (frame vivo:
  disparar encendido, mover_x a 0.19, apuntar_y invertido a 0.77),
  `../../test/ginput/pixel_oracle.py` → PIXEL_ORACLE_OK, `../../test/ginput/ultima_corrida.log`
  (oráculo 80/80 + stub 10/10 + ASan limpio + corrida visual completa).
- **Presupuesto en README**: GI_Update 0.000114 ms (≤0.01 declarado);
  demo 2D plana sin shaders.
- **Hallazgo honesto**: el "EXPO 0.5 → 0.25" del ESTADO v0.1 era el
  número con dz=0; con la dz por defecto (0.12, escalada) el contrato
  exacto es 0.5 → 0.4318 → 0.1865. La demo visual lo fija por número.
- **Estado**: CANDIDATO en el registry (el COORD valida contra commits).

---

## v0.3.0 — Unidad F0 (OMEGA, 2026-12-18)

**Alcance** (hueco roadmap §1.1): consumo de input, auto-repeat en ticks,
combos con ventana, vibración en cola FIFO. API v0.2 intacta.

**Puertas**:
1-2. `docs/REFERENCIAS-F0.md` (Godot G6, Defold D5, Phaser PH5, Xash3D
     X16; adopta/descarta con razones) + `docs/DISENO-F0.md` (semántica
     exacta: consumo oculta Down/Pressed/Released/Value/Repeated pero NO
     RawValue; consume idempotente; repeat tick-determinista; ventana de
     combo inclusive desde el primer paso; rumble FIFO global con
     drenaje selectivo por fuente).
3.   `src/ginput.h` v0.3.0 + `src/ginput_core.c`: GI_Consume(Id)/Consumed
     (Id), GI_SetRepeatId/Repeated(Id), GI_ComboAdd/ComboFired(Id),
     GI_Rumble/RumblePop, GIConfig.maxCombos=16/maxRumble=32,
     GIStats.combos/rumbles.
4.   `../../test/ginput/test_ginput_f0.c`: **255 checks, 0 fallos** — fases de las 4
     features + regresión init 16 ciclos + golden
     (`../../test/ginput/golden/f0_determinismo_v1.txt`, GT_UPDATE_GOLDEN=1) + fuzz
     20k modelo 1:1 + presupuesto GT_Budget duro.
5-6. `../../examples/ginput/demo_ginput_f0.c` headless (**8/8 fases EXIT 0**, `make
     f0demo`) + demo visual extendida en fuente (fases 9-12 del guion,
     panel F0 en pantalla; corrida pendiente de entorno con GLX).
7.   `../../test/ginput/ultima_corrida.log` regenerado (2026-12-18): test 80+10,
     f0 255/0, asan limpio, multi 30, persist 26, remap DEMO_OK,
     f0demo 8/8, pixel_oracle OK sobre captura v0.2 re-verificada.

**Presupuesto (GT_Budget, gcc -O2)**: GI_Update 64 acc + 128 bind +
16 combos = **0.003705 ms** ≤ 0.033 ms (franja §5: 0.10 ms).

**Bugs cazados**: UB en `GI_Init(NULL)` — el config default no
inicializaba maxCombos/maxRumble → capacidades garbage no deterministas
a -O2 (ASan la escondía). Fix: memset del default. Fix secundario en el
oráculo: matching de combo contra `seq[progress]` (paso esperado), no el
primer match de idx.

**Decisiones**: (a) ventana de combo = ticks desde el primer paso
INCLUSIVE (Godot exige secuencia completa dentro de la ventana); (b) el
consumo muere al INICIAR el siguiente frame (la UI no necesita
des-consumir); (c) rumble: cola FIFO global fija + pop selectivo por
fuente, el núcleo jamás toca hardware; (d) evidencia F0 headless
(demo de texto + oráculo) ante sandbox sin GLXFBConfigs — precedente
de la auditoría de ganchos; la demo visual F0 queda lista en fuente.

**Estado**: F0 7/8 puertas; auditoría (puerta 8) abierta.
