# API.md — ginput (módulo 12, Input)

Referencia de la API pública de ginput v0.1. Cabecera única:
`src/ginput.h` (C99, sin dependencias). Ciclo como rlight/gsave:
`Init → fuentes y bindings → Update por frame → consultas O(1)`.

## Filosofía en 5 líneas

El juego pregunta por **acciones con nombre** (`saltar`, `mover_x`), nunca
por teclas. Binario y analógico son lo mismo: una acción tiene **valor
0..1**; "down" es valor ≥ umbral. Los ADAPTADORES (raylib, stub de tests,
una red) entregan **señales crudas** al núcleo; el núcleo aplica dead zone,
curva, sensibilidad e inversión; `GI_Update()` congela el snapshot del frame
y las consultas son O(1).

## Ciclo de vida

```c
GI_Result GI_Init(const GIConfig* cfg);  // NULL = defectos
void      GI_Shutdown(void);
void      GI_Update(void);               // UNA vez por frame: snapshot
```

`GIConfig` (todo parametrizable):

```c
typedef struct GIConfig {
    uint32_t maxActions;   // 0 = 64
    uint32_t maxBindings;  // 0 = 128
    uint32_t maxSources;   // 0 = 8 dispositivos/fuentes
} GIConfig;
```

## Fuentes (señales crudas — las entrega el ADAPTADOR, no el juego)

```c
int  GI_AddSource(const char* nombre, uint32_t botones, uint32_t ejes);
void GI_SetButton(int fuente, uint32_t boton, bool down);
void GI_SetAxis  (int fuente, uint32_t eje, float valor);   // crudo -1..1
int  GI_FindSource(const char* nombre);
```

- `GI_AddSource` devuelve el id de fuente (−1 = error). Los botones y ejes
  que declara son fijos (presupuesto de la era).
- Dead zone por eje de fuente (escalada, estilo SDL):

```c
void GI_SetDeadZone(int fuente, uint32_t eje, float dz); // 0..0.9, defecto 0.12
```

## Acciones y remapeo

```c
int  GI_AddAction(const char* nombre);        // devuelve id de acción
int  GI_FindAction(const char* nombre);
GI_Result GI_Bind(int accion, int fuente, uint32_t control, bool esEje);
void GI_UnbindAll(int accion);
GI_Result GI_SetCurve(int accion, GICurve curva);   // LINEAL | EXPO | BINARIA
GI_Result GI_SetSensitivity(int accion, float s);   // defecto 1.0
GI_Result GI_SetInvert(int accion, bool invertir);  // ejes: niega la señal cruda
GI_Result GI_SetThreshold(int accion, float t);     // defecto 0.5
```

- Varios bindings por acción = OR (tecla Y gamepad disparan `saltar`).
- Re-bind en caliente: `UnbindAll` + `Bind` a mitad de partida, sin reset.

## Consultas (O(1), snapshot del último Update)

```c
bool  GI_Down    (const char* accion);              // valor >= umbral
bool  GI_Pressed (const char* accion);              // borde de subida
bool  GI_Released(const char* accion);              // borde de bajada
float GI_Value   (const char* accion);              // 0..1 procesado
float GI_RawValue(const char* accion);              // antes de curva/sens
```

Por id (hot-path, sin búsqueda): `GI_DownId(int, bool*)`, `GI_ValueId(int,
float*)`, `GI_PressedId`, `GI_ReleasedId`.

## F0: consumo de input (la UI roba señales al juego)

```c
GI_Result GI_Consume (const char* accion);        // por nombre
GI_Result GI_ConsumeId(int accion);               // por id (hot-path)
bool      GI_Consumed (const char* accion);
bool      GI_ConsumedId(int accion, bool* out);
```

- Consumir OCULTA la acción al juego desde ese instante hasta el inicio del
  PRÓXIMO frame: `Down/Pressed/Released/Value/Repeated` pasan a 0/false.
- `RawValue` NO se oculta: la física que necesita el valor crudo (mirar con
  el stick mientras la pausa roba el botón) sigue viendo la verdad.
- Idempotente: consumir dos veces cuesta una. Consumir una acción sin
  binding es válido (no-op, GIN_OK).
- La UI pausa/menús consume; el mundo sigue con el resto de acciones.

## F0: auto-repeat (repetición del SO en ticks, determinista)

```c
GI_Result GI_SetRepeatId (int accion, uint32_t delayTicks, uint32_t rateTicks);
bool      GI_Repeated    (const char* accion);
bool      GI_RepeatedId  (int accion, bool* out);
```

- `delayTicks` = ticks con la acción presionada antes del primer repeat;
  `rateTicks` = separación entre repeats. 0/0 = sin repeat (default).
- `Repeated` es true SOLO el tick del repeat (franja de 1 tick, como
  `Pressed`). Nunca dispara en el tick del Pressed original.
- Tick-determinista: no usa reloj de pared; graba/reproduce igual.

## F0: combos (secuencia de acciones dentro de una ventana)

```c
int  GI_ComboAdd  (const int* acciones, uint32_t n, uint32_t ventanaTicks);
bool GI_ComboFired(int combo);
bool GI_ComboFiredId(int combo, bool* out);
```

- `acciones[]` = ids de `GI_AddAction`; `n` en 1..16; `ventanaTicks` >= 1.
- Ventana = ticks desde la PRIMERA acción de la secuencia (inclusive): la
  secuencia completa debe caber en ella.
- Avanza cuando la acción esperada `seq[progress]` se marca Pressed; con un
  paso equivocado (otra acción de la secuencia marcada) reinicia a
  `progress = 1` si el paso coincide con `seq[0]`, o a 0. Acciones ajenas
  al combo no lo afectan. Al completarse, `Fired` es true SOLO ese tick y
  la secuencia puede re-armarse de inmediato (el último paso ya cuenta
  como primer candidato del siguiente ciclo).
- Pool fijo: `GIConfig.maxCombos` (default 16).

## F0: vibración (el juego ENCOLA, el adaptador DRENA)

```c
typedef struct GIRumble {
    uint32_t ms;     /* duración del pulso */
    uint16_t fuerte; /* motor fuerte 0..65535 */
    uint16_t debil;  /* motor débil  0..65535 */
} GIRumble;

GIResult GI_Rumble    (int fuente, uint32_t ms, uint16_t fuerte, uint16_t debil);
bool     GI_RumblePop (int fuente, GIRumble* out);   /* false si no hay */
```

- El núcleo NO toca hardware: `GI_Rumble` encola un comando por fuente en
  una cola FIFO global fija (`GIConfig.maxRumble`, default 32; llena →
  `GIN_ERR_FULL`).
- El ADAPTADOR (capa raylib) drena con `GI_RumblePop(fuente, &out)`: saca
  el comando MÁS ANTIGUO de ESA fuente (drenaje selectivo; `*out` queda a
  cero si no hay). Pattern `página 12 del manual`: núcleo produce señales,
  adaptador las traduce.

## Perfiles (bindings como datos — la era en ROM, aquí serializables)

```c
uint32_t  GI_SerializeBindings(uint8_t* buf, uint32_t cap); // 0 = no cabe
GI_Result GI_LoadBindings(const uint8_t* buf, uint32_t len);
```

- `SerializeBindings` volca TODOS los bindings (nombre de acción + fuente +
  control). `LoadBindings` limpia los bindings actuales y aplica los del
  buffer (por nombre; acción/fuente ausente se salta, no aborta).
- No incluye curvas/sensibilidad/umbral: son tuning del proyecto, no
  remapeo del jugador (decisión en docs/ENGINE.md §6).
- Persistencia: el PROYECTO guarda este bloque con el módulo 13 (gsave) —
  la demo lo demuestra por API pública; el núcleo no depende de gsave.

## Diagnóstico

```c
typedef struct GIStats {
    uint32_t actions, bindings, sources;
    uint32_t updates;
    uint32_t combos, rumbles;   /* F0: disparos de combo / comandos encolados */
} GIStats;
const GIStats* GI_GetStats(void);
```

## Config (límites F0)

```c
cfg->maxCombos = 0;  /* 0 = 16  (pool fijo de combos) */
cfg->maxRumble = 0;  /* 0 = 32  (cola FIFO de vibración) */
```

## Receta mínima

```c
#include "ginput.h"

GI_Init(NULL);
int tec = GI_AddSource("teclado", 256, 0);
int pad = GI_AddSource("gamepad1", 16, 4);
int saltar = GI_AddAction("saltar");
GI_Bind(saltar, tec, KEY_SPACE, false);       // por id
GI_Bind(saltar, pad, PAD_A, false);           // OR: dos caminos, una acción
int mx = GI_AddAction("mover_x");
GI_Bind(mx, pad, 0, true);                    // stick izquierdo X
GI_SetDeadZone(pad, 0, 0.15f);

// por frame:
adaptador_entrega_senales();                  // GI_SetButton / GI_SetAxis
GI_Update();
if (GI_Pressed("saltar")) jugador_salta();
jugador.vx += GI_Value("mover_x") * VELOCIDAD;
```

## Errores comunes

- **`GI_Pressed` siempre false** — llamaste `GI_Update` más de una vez por
  frame (el borde se consume). Un Update por frame, consultas las veces que
  quieras.
- **El analógico no llega a 1** — dead zone escalada + curva EXPO: el valor
  1 exige señal cruda plena. Revisa `GI_RawValue` para distinguir señal de
  procesado.
- **`GI_Bind` devuelve GIN_ERR_FULL** — presupuesto de bindings agotado:
  sube `maxBindings` o `GI_UnbindAll` de acciones muertas.
- **Cambié los controles y no persisten** — los bindings viven en RAM;
  serialízalos y guárdalos con gsave (../../../examples/ginput/demo_input.c, fase 7).
