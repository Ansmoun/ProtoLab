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

## Perfiles (bindings como datos — la era en ROM, aquí serializables)

```c
uint32_t  GI_SerializeBindings(uint8_t* buf, uint32_t cap); // 0 = no cabe
GI_Result GI_LoadBindings(const uint8_t* buf, uint32_t len);
```

- `SerializeBindings` volca TODOS los bindings (nombre de acción + fuente +
  control). `LoadBindings` limpia los bindings actuales y aplica los del
  buffer (por nombre; acción/fuente ausente se salta, no aborta).
- No incluye curvas/sensibilidad/umbral: son tuning del proyecto, no
  remapeo del jugador (decisión en docs/MOTOR.md §6).
- Persistencia: el PROYECTO guarda este bloque con el módulo 13 (gsave) —
  la demo lo demuestra por API pública; el núcleo no depende de gsave.

## Diagnóstico

```c
typedef struct GIStats {
    uint32_t actions, bindings, sources;
    uint32_t updates;
} GIStats;
const GIStats* GI_GetStats(void);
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
  serialízalos y guárdalos con gsave (demo/demo_input.c, fase 7).
