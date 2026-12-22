# ProtoLab — ginput (módulo 12: Motor de Input)

Capa de señales entre el hardware y el juego para raylib y para cualquier
proyecto del ecosistema: el juego pregunta por **acciones con nombre**
(`saltar`, `mover_x`), nunca por teclas. Binario y analógico son la misma
mónada (valor 0..1 + umbral); dead zone escalada, curvas y remapeo en datos;
**snapshot único por frame** con bordes `Pressed`/`Released` en el contrato.

C99 puro, **sin dependencias**: el núcleo no conoce raylib — los
ADAPTADORES entregan señales crudas (teclado/gamepad de raylib, stub de
tests, una red). La persistencia de perfiles con gsave (13) es OPCIONAL:
`make persist` la compila y verifica por API pública, fuera del oráculo
headless. Reciclable = extraíble: copia la carpeta y usa
`src/ginput.h`.

```
src/ginput.h            API pública (fuentes, acciones, bindings, consultas)
src/ginput_core.c       núcleo headless: snapshot, dead zone escalada, curvas
src/ginput_raylib.h     capa fina raylib (header-only: raylib.h ANTES)
../../examples/ginput/demo_input.c       demo "el mando que se remapea solo" (7 fases, con
                        integración gsave por API pública)
../../test/ginput/test_ginput.c     ORÁCULO del núcleo: 80 checks (stub de fuentes)
../../test/ginput/test_raylib_layer.c  validación de la capa raylib contra stub: 10 checks
../../test/ginput/test_persistencia.c  integración de perfiles con gsave (opcional, make persist)
../../test/ginput/stub_raylib.h     doble mínimo de raylib (sin ventana, sin GPU)
docs/MOTOR.md           qué ES el input aquí: fusión de los dos mundos
docs/API.md             referencia completa + receta + errores comunes
ESTADO.md               log por versión (qué / por qué / evidencia)
```

## En 12 líneas

```c
GI_Init(NULL);
int tec = GI2_ConnectKeyboard();          // capa raylib (o stub en tests)
int pad = GI2_ConnectGamepad(0, "gamepad1");
GI_Bind(GI_AddAction("saltar"), tec, KEY_SPACE, false);
GI_Bind(GI_FindAction("saltar"), pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN, false);
GI_SetDeadZone(pad, GAMEPAD_AXIS_LEFT_X, 0.15f);

// por frame:
GI2_Poll();                               // raylib -> señales crudas
GI_Update();                              // snapshot: UNA evaluación
if (GI_Pressed("saltar")) jugador_salta();
jugador.vx = GI_Value("mover_x") * VELOCIDAD;
```

Referencia completa: [docs/API.md](docs/API.md). Diseño y fusión:
[docs/MOTOR.md](docs/MOTOR.md).

## Compilar y verificar

```sh
make test      # oráculo: 80 + 10 checks (debe estar verde)
make f0        # oráculo F0: 255 checks (consumo/repeat/combos/rumble + golden + fuzz)
make demo      # demo de 7 fases; exit 0 solo si TODO pasó
make f0demo    # demo headless de las 4 features F0 (8 fases, sin raylib)
```

## Garantías (verificadas por el oráculo)

- **Snapshot determinista**: mismos inputs → mismos valores; el coste es
  O(acciones + bindings) UNA vez por frame (medido: 0.000111 ms con
  16 acciones + 32 bindings; contrato ≤ 0.01 ms). Consultas O(1).
- **Dead zone ESCALADA** (estilo SDL): fuera de la zona muerta el valor
  reaparece suave, sin el salto del recorte duro.
- **Curvas por acción**: LINEAL, EXPO (control fino al centro), BINARIA
  (analógico a digital de la era).
- **Re-bind en caliente** y perfiles de bindings serializables —
  persistibles con el módulo 13 (gsave) por API pública; la demo lo
  demuestra sobreviviendo a un reinicio completo.
- **F0 — consumo de input**: la UI (pausa, menús) roba una acción al juego
  con `GI_Consume`; consultas ocultas 1 frame, `RawValue` honesto.
- **F0 — auto-repeat** estilo SO en ticks (`SetRepeatId`): delay + rate,
  franja de 1 tick, determinista sin reloj de pared.
- **F0 — combos**: secuencia de acciones dentro de una ventana de ticks
  (`ComboAdd`/`ComboFired`), reinicio por paso equivocado, re-arma solo.
- **F0 — vibración**: el juego encola (`GI_Rumble`), el adaptador drena
  FIFO selectivo por fuente (`GI_RumblePop`); el núcleo no toca hardware.

## API pública completa

El flujo principal (Init → AddSource/AddAction/Bind → Update → Down/
Pressed/Released/ValueId → Shutdown) está en "En 12 líneas". Resto de la
superficie (referencia canónica: `src/ginput.h`):

| Símbolo | Papel |
| --- | --- |
| `GI_FindSource` / `GI_FindAction` | ids por nombre (-1 si no existen) |
| `GI_SetButton` / `GI_SetAxis` | alimentación cruda de una fuente (la capa raylib la llama por ti) |
| `GI_SetDeadZone` | zona muerta por eje |
| `GI_UnbindAll` | desliga todos los bindings de una acción |
| `GI_SetCurve` / `GI_SetSensitivity` / `GI_SetInvert` / `GI_SetThreshold` | curva, sensibilidad, inversión y umbral por acción |
| `GI_DownId` / `GI_ValueId` / `GI_PressedId` / `GI_ReleasedId` | consultas por id (equivalentes a las por nombre) |
| `GI_SerializeBindings` / `GI_LoadBindings` | bindings ↔ bytes compactos (persistidos con gsave) |
| `GI_Consume` / `GI_ConsumeId` / `GI_Consumed(Id)` | F0: la UI roba una acción al juego (1 frame, RawValue honesto) |
| `GI_SetRepeatId` / `GI_Repeated(Id)` | F0: auto-repeat en ticks (delay + rate, determinista) |
| `GI_ComboAdd` / `GI_ComboFired(Id)` | F0: secuencia de acciones con ventana de ticks |
| `GI_Rumble` / `GI_RumblePop` | F0: vibración — cola FIFO que drena el adaptador |
| `GI_GetStats` | contadores del motor (incluye `combos` y `rumbles` F0) |

## Límites honestos (v0.1)

Sin captura propia de dispositivos (los adaptadores entregan señales); sin
gestos, haptics, ratón relativo ni interacciones compuestas (tap/hold: son
del módulo 10 sobre estos bordes); un snapshot global (perfiles de bindings
ya existen para montar N jugadores); serialización de bindings sin
curvas/sensibilidad (tuning del proyecto, no del jugador). Detalles:
docs/MOTOR.md §6.
- Multijugador: `make multi` / `make multi-asan` (OPCIONAL, fuera del
  oráculo) — 2 jugadores con espacios de acción P1_/P2_, fuente física
  compartida sin veto, y perfil serializado que reemplaza (no mezcla).

## Demo visual (protocolo de madurez autónoma, v0.2 — OMEGA)

`../../examples/ginput/demo_ginput_visual.c` (raylib 6): el input EN PANTALLA — barras de
acciones con el valor PROCESADO (dead zone + EXPO visibles), pad virtual
con botones que se encienden y sticks con su zona muerta dibujada, traza
de los últimos 240 frames de `mover_x` y bordes Pressed/Released del
frame. El núcleo no depende de raylib: en `--auto` las señales se
INYECTAN a mano (GI_SetButton/GI_SetAxis, guion determinista) y en
interactivo entra por la capa fina `ginput_raylib.h`.

    make visual RAYLIB_HOME=/workspace/raylib-src-6   # compila + corre --auto
    ./build/demo_ginput_visual                        # interactivo
    ./build/demo_ginput_visual --auto                 # 8 fases + captura

- **Corre solo en el sandbox** (Xvfb + raylib software RLSW): **8/8
  fases EXIT 0** — borde Pressed exacto y sin repetición, dead zone
  (0.06 → 0), dz ESCALADA + EXPO por número exacto (0.5 crudo → 0.4318
  escalado → 0.1865 procesado), remap EN VIVO (tecla vieja muerta, nueva
  dispara), fps (millones en software 2D), captura en frame vivo +
  oráculo de píxeles en C.
- **Paquete de evidencia committeado**: `../../examples/ginput/captura_final.png` +
  `../../test/ginput/pixel_oracle.py` (stdlib, PIXEL_ORACLE_OK) +
  `../../test/ginput/ultima_corrida.log`.
- **Presupuesto de rendimiento (medido en sandbox, RLSW software
  1280x720)**: `GI_Update` = **0.000114 ms** con 16 acciones + 32
  bindings (restricción declarada ≤ 0.01 ms: ~90× de margen); la demo
  visual es 2D puro (rectángulos + círculos, cero shaders) — el objetivo
  interno ≥60 fps se cumple de sobra; GL 3.3 con GPU ni lo nota.

## Pase F0 (v0.3.0 — OMEGA, 2026-12-18)

Cuatro features del hueco de roadmap (ROADMAP §1.1): **consumo de input**,
**auto-repeat**, **combos** y **vibración en cola FIFO**. 12 símbolos
nuevos documentados en `docs/API.md`; API v0.2 intacta (255 checks del
oráculo F0 incluyen regresión de la API previa).

- **Oráculo F0** (`make f0`): 255 checks — semántica exacta de consumo
  (oculta Down/Pressed/Released/Value/Repeated, NO RawValue; idempotente;
  muere al iniciar el siguiente frame), repeat (delay 3/rate 2 → bordes en
  ticks exactos, nunca en el Pressed original), combos (paso esperado,
  reinicio por paso equivocado, ventana inclusive desde el primer paso,
  re-arma solo), rumble (FIFO global fija, drenaje selectivo por fuente,
  GIN_ERR_FULL), regresión init 16 ciclos, golden de determinismo
  (`../../test/ginput/golden/f0_determinismo_v1.txt`, regenerable con
  GT_UPDATE_GOLDEN=1), fuzz 20k iteraciones modelo 1:1, presupuesto.
- **Presupuesto (medido 2026-12-18, método GT_Budget en el oráculo F0,
  gcc -O2)**: `GI_Update` con **64 acciones + 128 bindings + 16 combos** =
  **0.003705 ms** ≤ 0.033 ms (un tercio de la franja §5 de 0.10 ms).
- **Demo headless** (`make f0demo`): 8/8 fases EXIT 0 — las 4 features con
  números exactos en 30 ticks + determinismo ×2 + cola vacía; corre en
  cualquier sandbox (sin raylib).
- **Bug cazado y arreglado**: UB en `GI_Init(NULL)` — el `GIConfig`
  default no inicializaba los campos nuevos (maxCombos/maxRumble) →
  capacidades garbage, fallo no determinista a -O2 que ASan escondía.
  Fix: memset del default antes de rellenar. Cobrado por el oráculo
  (regresión init 16 ciclos).
- **Demo visual extendida** (`../../examples/ginput/demo_ginput_visual.c`, fases 9-12):
  panel F0 en pantalla (puntos de combo + flash ¡COMBO!, contador repeat,
  vibración drenada por el "adaptador", UI que roba "saltar" con la barra
  marcada [ROBADA POR UI]) + guion determinista extendido. Corrida visual
  pendiente de entorno con GLX (el sandbox de esta jornada no genera
  FBConfigs sin root); evidencia v0.2 (captura + pixel_oracle) vigente,
  re-verificada 2026-12-18: PIXEL_ORACLE_OK.
