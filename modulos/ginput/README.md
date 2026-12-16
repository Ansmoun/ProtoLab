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
demo/demo_input.c       demo "el mando que se remapea solo" (7 fases, con
                        integración gsave por API pública)
tests/test_ginput.c     ORÁCULO del núcleo: 80 checks (stub de fuentes)
tests/test_raylib_layer.c  validación de la capa raylib contra stub: 10 checks
tests/test_persistencia.c  integración de perfiles con gsave (opcional, make persist)
tests/stub_raylib.h     doble mínimo de raylib (sin ventana, sin GPU)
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
make demo      # demo de 7 fases; exit 0 solo si TODO pasó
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
| `GI_GetStats` | contadores del motor |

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

`demo/demo_ginput_visual.c` (raylib 6): el input EN PANTALLA — barras de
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
- **Paquete de evidencia committeado**: `demo/captura_final.png` +
  `tests/pixel_oracle.py` (stdlib, PIXEL_ORACLE_OK) +
  `tests/ultima_corrida.log`.
- **Presupuesto de rendimiento (medido en sandbox, RLSW software
  1280x720)**: `GI_Update` = **0.000114 ms** con 16 acciones + 32
  bindings (restricción declarada ≤ 0.01 ms: ~90× de margen); la demo
  visual es 2D puro (rectángulos + círculos, cero shaders) — el objetivo
  interno ≥60 fps se cumple de sobra; GL 3.3 con GPU ni lo nota.
