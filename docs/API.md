# ProtoLab Public API

This document is generated from the public headers under `modules/*/src/`.
Signatures use C99 syntax. `Args:` and `Returns:` follow Google-style documentation conventions.
Header contract notes are included when the source provides them; otherwise consult the linked header for ownership and error details.

## `ai`

### Headers

- `modules/ai/src/rl_ai.h`
- `modules/ai/src/rl_ai_raylib.h`

#### Public types

- `RL_AI_AgentCfg`
- `RL_AI_DrawCfg`
- `RL_AI_Plane`
- `RL_AI_State`

#### Public macros and constants

- `RL_AI_MAX_AGENTS`
- `RL_AI_PI`

#### Functions

##### `RL_AI_Init`

```c
int RL_AI_Init(uint32_t seed);
```

Initializes the module or object.

**Args:**

- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_Shutdown`

```c
void RL_AI_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_AddAgent`

```c
int RL_AI_AddAgent(const RL_AI_AgentCfg *cfg);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `cfg` (`const RL_AI_AgentCfg *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: >=0, -1 si lleno

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_AgentCount`

```c
int RL_AI_AgentCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetTarget`

```c
void RL_AI_SetTarget(int id, const float pos[3]);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetThreat`

```c
void RL_AI_SetThreat(int id, const float pos[3]);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetThreatActive`

```c
void RL_AI_SetThreatActive(int id, bool active);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `active` (`bool active`): Parameter `active`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetParams`

```c
void RL_AI_SetParams(int id, const RL_AI_AgentCfg *cfg);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `cfg` (`const RL_AI_AgentCfg *cfg`): Configuration values.

**Returns:**

- `void`: No return value.

> Header contract: re-parametrizar

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetPos`

```c
void RL_AI_SetPos(int id, const float pos[3]);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Colocar el agente en pos (teleport) y anular su velocidad y separacion pendiente. Para reposicionar tras un reset o nacimiento: sin esto, el agente conserva la velocidad vieja y el consumidor ve un salto.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetQuality`

```c
void RL_AI_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..3: decide cada 1,2,4,8 ticks

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_Tick`

```c
void RL_AI_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: dt en segundos

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_GetPos`

```c
const float * RL_AI_GetPos(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_GetVel`

```c
const float * RL_AI_GetVel(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_GetState`

```c
RL_AI_State RL_AI_GetState(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `RL_AI_State`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_StateName`

```c
const char * RL_AI_StateName(int id);
```

Public operation `State Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_CanSee`

```c
bool RL_AI_CanSee(int id, const float targetPos[3], float range, float fovDeg);
```

Public operation `Can See`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `targetPos` (`const float targetPos[3]`): Parameter `targetPos`; see the header contract.
- `range` (`float range`): Parameter `range`; see the header contract.
- `fovDeg` (`float fovDeg`): Parameter `fovDeg`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: true si targetPos esta a <= range Y dentro del cono FOV medido desde la direccion actual de movimiento del agente (2D: plano XY).

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_NearestVisible`

```c
int RL_AI_NearestVisible(int id, const float *positions, int n);
```

Public operation `Nearest Visible`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `positions` (`const float *positions`): Parameter `positions`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Percepcion multi-objetivo: de una LISTA de posiciones candidatas devuelve el INDICE de la mas cercana que el agente ve (CanSee con su rango/FOV); -1 si no ve ninguna. Epoca: el target mas cercano de los shooters de los 90 (linear scan honesto). Moderno: igual — para n pequeno el escaneo lineal gana a cualquier estructura. O(n), sin malloc; lista NULL o n<=0 = -1.

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_Separate`

```c
void RL_AI_Separate(int id, const int *otherIds, int n, float radius, float strength);
```

Public operation `Separate`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `otherIds` (`const int *otherIds`): Parameter `otherIds`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `strength` (`float strength`): Parameter `strength`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Separacion local (v0.3): empuje para NO solaparse con otros agentes. Calcula la repulsion de los agentes de la lista a distancia < radius (kernel 1-d/radius, direccion desde el vecino; empate exacto se resuelve con ruido determinista) y la ACUMULA en el agente: el siguiente Tick la aplica como empuje de velocidad (con clamp a strength*maxSpeed) y la limpia. Los otrosIds son indices de agentes de E

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_SetAlarm`

```c
void RL_AI_SetAlarm(int originId, const int *hearerIds, int n, float radius, float seconds);
```

Sets the requested value or state.

**Args:**

- `originId` (`int originId`): Item identifier.
- `hearerIds` (`const int *hearerIds`): Parameter `hearerIds`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `seconds` (`float seconds`): Parameter `seconds`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Alarma propagada (v0.4): el agente origin (en panico REAL: threatActive) "grita" y contagia panico a los agentes de hearerIds que estan a distancia < radius de origin Y lo VEN (CanSee con el rango y el FOV del hearer, desde su rumbo). Un hearer contagiado HUYE de la amenaza del origin durante `seconds` (bypassa su propio panicRange: el panico se contagia aunque el depredador este fuera de su alcan

Source: `modules/ai/src/rl_ai.h`.

##### `RL_AI_DrawCfgDefault`

```c
static inline RL_AI_DrawCfg RL_AI_DrawCfgDefault(void);
```

Draws the requested primitive or entity.

**Args:**

- None.

**Returns:**

- `RL_AI_DrawCfg`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ai/src/rl_ai_raylib.h`.

##### `RL_AI_StateColor`

```c
static inline Color RL_AI_StateColor(RL_AI_DrawCfg *c, RL_AI_State s);
```

Public operation `State Color`; see the header contract for exact behavior.

**Args:**

- `c` (`RL_AI_DrawCfg *c`): Parameter `c`; see the header contract.
- `s` (`RL_AI_State s`): Parameter `s`; see the header contract.

**Returns:**

- `Color`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ai/src/rl_ai_raylib.h`.

##### `RL_AI_DrawAgent2D`

```c
static inline void RL_AI_DrawAgent2D(int id, RL_AI_DrawCfg *c);
```

Draws the requested primitive or entity.

**Args:**

- `id` (`int id`): Item identifier.
- `c` (`RL_AI_DrawCfg *c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Dibuja un agente (2D): triangulo orientado a su velocidad + estado.

Source: `modules/ai/src/rl_ai_raylib.h`.

##### `sinf`

```c
pos[1] + sinf(ang + 2.5f);
```

Public operation `sinf`; see the header contract for exact behavior.

**Args:**

- `f` (`ang + 2.5f`): Parameter `f`; see the header contract.

**Returns:**

- `pos[1] +`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ai/src/rl_ai_raylib.h`.

##### `RL_AI_DrawAll2D`

```c
static inline void RL_AI_DrawAll2D(RL_AI_DrawCfg *c);
```

Draws the requested primitive or entity.

**Args:**

- `c` (`RL_AI_DrawCfg *c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Dibuja todos los agentes.

Source: `modules/ai/src/rl_ai_raylib.h`.

## `audio`

### Headers

- `modules/audio/src/rla.h`
- `modules/audio/src/rla_raylib.h`
- `modules/audio/src/rla_synth.h`

#### Public types

- `RLAB`
- `RLA_Eff`
- `RLA_SfxLimiter`
- `RLA_SynthClip`
- `RLA_SynthWave`
- `RLA_VoiceInfo`

#### Public macros and constants

- `RLA_FADE_RATE`
- `RLA_INST_MAX`
- `RLA_MAX_BUSES`
- `RLA_MAX_LAYERS`
- `RLA_MAX_TRACKS`
- `RLA_MAX_VOICES`
- `RLA_SYNTH_MAX_SAMPLES`
- `RLA_SYNTH_SAMPLE_RATE`

#### Functions

##### `RLA_Init`

```c
void RLA_Init(int maxVoices);
```

Initializes the module or object.

**Args:**

- `maxVoices` (`int maxVoices`): Parameter `maxVoices`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: presupuesto de voces (<= RLA_MAX_VOICES)

Source: `modules/audio/src/rla.h`.

##### `RLA_Shutdown`

```c
void RLA_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetBusVolume`

```c
void RLA_SetBusVolume(int bus, float v);
```

Sets the requested value or state.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `v` (`float v`): Parameter `v`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..1 (master incluido como bus 0)

Source: `modules/audio/src/rla.h`.

##### `RLA_GetBusVolume`

```c
float RLA_GetBusVolume(int bus);
```

Gets the requested value or state.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/audio/src/rla.h`.

##### `RLA_BusMute`

```c
void RLA_BusMute(int bus, int m);
```

Public operation `Bus Mute`; see the header contract for exact behavior.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `m` (`int m`): Parameter `m`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetBusRoute`

```c
void RLA_SetBusRoute(int bus, int parent);
```

Sets the requested value or state.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `parent` (`int parent`): Parameter `parent`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: parent -1 = bus de cima

Source: `modules/audio/src/rla.h`.

##### `RLA_GetBusRoute`

```c
int RLA_GetBusRoute(int bus);
```

Gets the requested value or state.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si bus invalido o cima

Source: `modules/audio/src/rla.h`.

##### `RLA_SetListener`

```c
void RLA_SetListener(float x, float y, float z, int dim);
```

Sets the requested value or state.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `dim` (`int dim`): Parameter `dim`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: dim: 2D solo usa x

Source: `modules/audio/src/rla.h`.

##### `RLA_SetListenerRight`

```c
void RLA_SetListenerRight(float rx, float rz);
```

Sets the requested value or state.

**Args:**

- `rx` (`float rx`): Parameter `rx`; see the header contract.
- `rz` (`float rz`): Parameter `rz`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: eje "derecha" para pan 3D (defecto +X)

Source: `modules/audio/src/rla.h`.

##### `RLA_SetSpatial`

```c
void RLA_SetSpatial(float maxDist, int model, float minGain);
```

Sets the requested value or state.

**Args:**

- `maxDist` (`float maxDist`): Parameter `maxDist`; see the header contract.
- `model` (`int model`): Parameter `model`; see the header contract.
- `minGain` (`float minGain`): Parameter `minGain`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetQuantize`

```c
void RLA_SetQuantize(int levels);
```

Sets the requested value or state.

**Args:**

- `levels` (`int levels`): Parameter `levels`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: cuantizacion retro opcional del gain final a N niveles (0 = continua)

Source: `modules/audio/src/rla.h`.

##### `RLA_SetLayers`

```c
void RLA_SetLayers(int n);
```

Sets the requested value or state.

**Args:**

- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `void`: No return value.

> Header contract: 0 = off (default)

Source: `modules/audio/src/rla.h`.

##### `RLA_Layers`

```c
int RLA_Layers(void);
```

Public operation `Layers`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetLayerWeight`

```c
void RLA_SetLayerWeight(int layer, float w);
```

Sets the requested value or state.

**Args:**

- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `w` (`float w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: objetivo 0..1 (clamp)

Source: `modules/audio/src/rla.h`.

##### `RLA_LayerWeight`

```c
float RLA_LayerWeight(int layer);
```

Public operation `Layer Weight`; see the header contract for exact behavior.

**Args:**

- `layer` (`int layer`): Parameter `layer`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: peso ACTUAL (fade)

Source: `modules/audio/src/rla.h`.

##### `RLA_PlayLayer`

```c
int RLA_PlayLayer(int bus, int layer, int priority, int loop, float gain);
```

Starts playback or an operation.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.
- `loop` (`int loop`): Parameter `loop`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetDistanceFilter`

```c
void RLA_SetDistanceFilter(int on);
```

Sets the requested value or state.

**Args:**

- `on` (`int on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: filtros. OFF (default): siempre 255 (compat).

Source: `modules/audio/src/rla.h`.

##### `RLA_Play`

```c
int RLA_Play(int bus, int priority, int loop, float gain);
```

Starts playback or an operation.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.
- `loop` (`int loop`): Parameter `loop`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 2D sin pan

Source: `modules/audio/src/rla.h`.

##### `RLA_PlayAt`

```c
int RLA_PlayAt(int bus, int priority, int loop, float gain, float x, float y, float z);
```

Starts playback or an operation.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.
- `loop` (`int loop`): Parameter `loop`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla.h`.

##### `RLA_Stop`

```c
void RLA_Stop(int voice);
```

Stops the requested operation.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_VoiceAlive`

```c
int RLA_VoiceAlive(int voice);
```

Public operation `Voice Alive`; see the header contract for exact behavior.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla.h`.

##### `RLA_StopBus`

```c
void RLA_StopBus(int bus);
```

Stops the requested operation.

**Args:**

- `bus` (`int bus`): Parameter `bus`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: solo el bus exacto.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetVoiceGain`

```c
void RLA_SetVoiceGain(int voice, float gain);
```

Sets the requested value or state.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_SetVoicePos`

```c
void RLA_SetVoicePos(int voice, float x, float y, float z);
```

Sets the requested value or state.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_GetEffective`

```c
int RLA_GetEffective(int voice, RLA_Eff *out);
```

Gets the requested value or state.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.
- `out` (`RLA_Eff *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: resultado del tick: el backend APLICA esto (gain 0..1, pan -1..1)

Source: `modules/audio/src/rla.h`.

##### `RLA_Duck`

```c
void RLA_Duck(int fromBus, int toBus, float amount, float attackS, float releaseS);
```

Public operation `Duck`; see the header contract for exact behavior.

**Args:**

- `fromBus` (`int fromBus`): Parameter `fromBus`; see the header contract.
- `toBus` (`int toBus`): Parameter `toBus`; see the header contract.
- `amount` (`float amount`): Parameter `amount`; see the header contract.
- `attackS` (`float attackS`): Parameter `attackS`; see the header contract.
- `releaseS` (`float releaseS`): Parameter `releaseS`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_Tick`

```c
void RLA_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: dt en segundos; recalcula ganancia/pan efectivos

Source: `modules/audio/src/rla.h`.

##### `RLA_SetPlaylist`

```c
void RLA_SetPlaylist(const char *const *names, int n);
```

Sets the requested value or state.

**Args:**

- `names` (`const char *const *names`): Parameter `names`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla.h`.

##### `RLA_NextTrack`

```c
int RLA_NextTrack(void);
```

Public operation `Next Track`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: avanza y devuelve indice (circular)

Source: `modules/audio/src/rla.h`.

##### `RLA_CurrentTrack`

```c
int RLA_CurrentTrack(void);
```

Public operation `Current Track`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: indice actual o -1

Source: `modules/audio/src/rla.h`.

##### `RLAB_Reset`

```c
static inline void RLAB_Reset(void);
```

Resets the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_Bind`

```c
static inline void RLAB_Bind(int voice, Sound snd);
```

Public operation `Bind`; see the header contract for exact behavior.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.
- `snd` (`Sound snd`): Parameter `snd`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: registra el Sound del consumidor en la voz que devolvio RLA_Play/PlayAt

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_Apply`

```c
static inline void RLAB_Apply(int voice);
```

Public operation `Apply`; see the header contract for exact behavior.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: aplica el efectivo del nucleo a la instancia de la voz (llamar tras RLA_Tick)

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_Play`

```c
static inline void RLAB_Play(int voice);
```

Starts playback or an operation.

**Args:**

- `voice` (`int voice`): Parameter `voice`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: reproduce un Sound ya registrado: arranca y aplica el efectivo del frame

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_SetTrackHook`

```c
static inline void RLAB_SetTrackHook(void (*fn)(int trackIndex));
```

Sets the requested value or state.

**Args:**

- `fn` (`void (*fn)(int trackIndex)`): Parameter `fn`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_MusicSet`

```c
static inline void RLAB_MusicSet(Music m);
```

Public operation `Music Set`; see the header contract for exact behavior.

**Args:**

- `m` (`Music m`): Parameter `m`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: MUSIC y el ducking del nucleo la gobierna desde ya

Source: `modules/audio/src/rla_raylib.h`.

##### `RLAB_MusicTick`

```c
static inline void RLAB_MusicTick(void);
```

Public operation `Music Tick`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: por frame: avanza el stream, aplica bus+duck del nucleo, y rota al terminar

Source: `modules/audio/src/rla_raylib.h`.

##### `RLA_SynthSweep`

```c
int RLA_SynthSweep(RLA_SynthClip *clip, float durS, float f0, float f1, RLA_SynthWave wave, float gain);
```

Public operation `Synth Sweep`; see the header contract for exact behavior.

**Args:**

- `clip` (`RLA_SynthClip *clip`): Parameter `clip`; see the header contract.
- `durS` (`float durS`): Parameter `durS`; see the header contract.
- `f0` (`float f0`): Parameter `f0`; see the header contract.
- `f1` (`float f1`): Parameter `f1`; see the header contract.
- `wave` (`RLA_SynthWave wave`): Parameter `wave`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SynthNoise`

```c
int RLA_SynthNoise(RLA_SynthClip *clip, float durS, float gain, uint32_t seed);
```

Public operation `Synth Noise`; see the header contract for exact behavior.

**Args:**

- `clip` (`RLA_SynthClip *clip`): Parameter `clip`; see the header contract.
- `durS` (`float durS`): Parameter `durS`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SynthChime`

```c
int RLA_SynthChime(RLA_SynthClip *clip, float durS, float freq, float gain);
```

Public operation `Synth Chime`; see the header contract for exact behavior.

**Args:**

- `clip` (`RLA_SynthClip *clip`): Parameter `clip`; see the header contract.
- `durS` (`float durS`): Parameter `durS`; see the header contract.
- `freq` (`float freq`): Parameter `freq`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SynthWav`

```c
int RLA_SynthWav(const RLA_SynthClip *clip, uint8_t *out, uint32_t cap);
```

Public operation `Synth Wav`; see the header contract for exact behavior.

**Args:**

- `clip` (`const RLA_SynthClip *clip`): Parameter `clip`; see the header contract.
- `out` (`uint8_t *out`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: RIFF/WAVE PCM16 little-endian. Devuelve bytes escritos o -1 si cap es insuficiente o el clip es inválido; no escribe parcial en error.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SfxLimiterReset`

```c
void RLA_SfxLimiterReset(RLA_SfxLimiter *lim);
```

Public operation `Sfx Limiter Reset`; see the header contract for exact behavior.

**Args:**

- `lim` (`RLA_SfxLimiter *lim`): Parameter `lim`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SfxTick`

```c
void RLA_SfxTick(RLA_SfxLimiter *lim, float dt);
```

Public operation `Sfx Tick`; see the header contract for exact behavior.

**Args:**

- `lim` (`RLA_SfxLimiter *lim`): Parameter `lim`; see the header contract.
- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

Source: `modules/audio/src/rla_synth.h`.

##### `RLA_SfxAllow`

```c
int RLA_SfxAllow(RLA_SfxLimiter *lim, int kind);
```

Public operation `Sfx Allow`; see the header contract for exact behavior.

**Args:**

- `lim` (`RLA_SfxLimiter *lim`): Parameter `lim`; see the header contract.
- `kind` (`int kind`): Mode, kind, or flags.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/audio/src/rla_synth.h`.

## `camera`

### Headers

- `modules/camera/src/rlc.h`
- `modules/camera/src/rlc2.h`
- `modules/camera/src/rlc_raylib.h`

#### Public types

- `RLC2_Anchor`
- `RLC2_AnchorGhost`
- `RLC2_Cfg`
- `RLC2_Limits`
- `RLC2_Margins`
- `RLC_Env`
- `RLC_Orbit`
- `RLC_RaylibGhost`
- `RLC_Shot`
- `RLC_StackEntry`

#### Public macros and constants

- `RLC2_VERSION`
- `RLC_FAR`
- `RLC_MAX_SHOTS`
- `RLC_MAX_STACK`
- `RLC_NEAR`

#### Functions

##### `RLC_Init`

```c
void RLC_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Shutdown`

```c
void RLC_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_AddShot2D`

```c
int RLC_AddShot2D(const char *name, float x, float y, float zoom, float rotDeg);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `name` (`const char *name`): Name or tag.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `zoom` (`float zoom`): Parameter `zoom`; see the header contract.
- `rotDeg` (`float rotDeg`): Parameter `rotDeg`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/camera/src/rlc.h`.

##### `RLC_AddShot3D`

```c
int RLC_AddShot3D(const char *name, const float pos[3], const float target[3], float fov);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `name` (`const char *name`): Name or tag.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.
- `target` (`const float target[3]`): Parameter `target`; see the header contract.
- `fov` (`float fov`): Parameter `fov`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/camera/src/rlc.h`.

##### `RLC_MoveShot`

```c
void RLC_MoveShot(int id, float x, float y, float z);
```

Public operation `Move Shot`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_SetHandheld`

```c
void RLC_SetHandheld(int id, float amp, float freq);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `amp` (`float amp`): Parameter `amp`; see the header contract.
- `freq` (`float freq`): Parameter `freq`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: amp 0 = apagado

Source: `modules/camera/src/rlc.h`.

##### `RLC_Handheld`

```c
void RLC_Handheld(int id, int on);
```

Public operation `Handheld`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `on` (`int on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Go`

```c
void RLC_Go(int id, float blendSeconds);
```

Public operation `Go`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `blendSeconds` (`float blendSeconds`): Parameter `blendSeconds`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = corte seco (Resident Evil)

Source: `modules/camera/src/rlc.h`.

##### `RLC_Trauma`

```c
void RLC_Trauma(float amount);
```

Public operation `Trauma`; see the header contract for exact behavior.

**Args:**

- `amount` (`float amount`): Parameter `amount`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: suma 0..1 (se acota)

Source: `modules/camera/src/rlc.h`.

##### `RLC_SetShake`

```c
void RLC_SetShake(float decayPerSec, float maxOffset, float maxRotDeg);
```

Sets the requested value or state.

**Args:**

- `decayPerSec` (`float decayPerSec`): Parameter `decayPerSec`; see the header contract.
- `maxOffset` (`float maxOffset`): Parameter `maxOffset`; see the header contract.
- `maxRotDeg` (`float maxRotDeg`): Parameter `maxRotDeg`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Tick`

```c
void RLC_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Get2D`

```c
void RLC_Get2D(float *x, float *y, float *zoom, float *rotDeg);
```

Gets the requested value or state.

**Args:**

- `x` (`float *x`): X coordinate.
- `y` (`float *y`): Y coordinate.
- `zoom` (`float *zoom`): Parameter `zoom`; see the header contract.
- `rotDeg` (`float *rotDeg`): Parameter `rotDeg`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Get3D`

```c
void RLC_Get3D(float pos[3], float target[3], float *fov);
```

Gets the requested value or state.

**Args:**

- `pos` (`float pos[3]`): Parameter `pos`; see the header contract.
- `target` (`float target[3]`): Parameter `target`; see the header contract.
- `fov` (`float *fov`): Parameter `fov`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_SetFrustumOffset`

```c
void RLC_SetFrustumOffset(int id, float offX, float offY);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `offX` (`float offX`): Parameter `offX`; see the header contract.
- `offY` (`float offY`): Parameter `offY`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: clamp -1..1

Source: `modules/camera/src/rlc.h`.

##### `RLC_Get3DExt`

```c
void RLC_Get3DExt(float pos[3], float target[3], float *fov, float *offX, float *offY);
```

Gets the requested value or state.

**Args:**

- `pos` (`float pos[3]`): Parameter `pos`; see the header contract.
- `target` (`float target[3]`): Parameter `target`; see the header contract.
- `fov` (`float *fov`): Parameter `fov`; see the header contract.
- `offX` (`float *offX`): Parameter `offX`; see the header contract.
- `offY` (`float *offY`): Parameter `offY`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_TraumaLevel`

```c
float RLC_TraumaLevel(void);
```

Public operation `Trauma Level`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/camera/src/rlc.h`.

##### `RLC_ActiveShot`

```c
int RLC_ActiveShot(void);
```

Public operation `Active Shot`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/camera/src/rlc.h`.

##### `RLC_SetEnv`

```c
void RLC_SetEnv(const RLC_Env *e);
```

Sets the requested value or state.

**Args:**

- `e` (`const RLC_Env *e`): Parameter `e`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: NULL = valores por defecto

Source: `modules/camera/src/rlc.h`.

##### `RLC_GetEnv`

```c
const RLC_Env * RLC_GetEnv(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const RLC_Env *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/camera/src/rlc.h`.

##### `RLC_SetOrbitShot`

```c
int RLC_SetOrbitShot(const char *name, const RLC_Orbit *o);
```

Sets the requested value or state.

**Args:**

- `name` (`const char *name`): Name or tag.
- `o` (`const RLC_Orbit *o`): Parameter `o`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: (RLC_Go corte seco). Devuelve el id de la toma (o -1 si args mal).

Source: `modules/camera/src/rlc.h`.

##### `RLC_Follow3D`

```c
void RLC_Follow3D(int id, const float t[3], float speed);
```

Public operation `Follow3 D`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `t` (`const float t[3]`): Parameter `t`; see the header contract.
- `speed` (`float speed`): Parameter `speed`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Follow sobre shot 2D = no-op.

Source: `modules/camera/src/rlc.h`.

##### `RLC_Frustum`

```c
int RLC_Frustum(float out[6][4]);
```

Public operation `Frustum`; see the header contract for exact behavior.

**Args:**

- `out` (`float out[6][4]`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: arriba,near,far). Devuelve 6, o 0 si la toma activa no es 3D.

Source: `modules/camera/src/rlc.h`.

##### `RLC_FrustumSphere`

```c
int RLC_FrustumSphere(float x, float y, float z, float r);
```

Public operation `Frustum Sphere`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `r` (`float r`): Parameter `r`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 1 dentro, 0 interseca, -1 fuera (distancia firmada por plano).

Source: `modules/camera/src/rlc.h`.

##### `RLC_StackPush`

```c
int RLC_StackPush(int id, int order, unsigned char vx8, unsigned char vy8, unsigned char vw8, unsigned char vh8);
```

Public operation `Stack Push`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `order` (`int order`): Parameter `order`; see the header contract.
- `vx8` (`unsigned char vx8`): Parameter `vx8`; see the header contract.
- `vy8` (`unsigned char vy8`): Parameter `vy8`; see the header contract.
- `vw8` (`unsigned char vw8`): Parameter `vw8`; see the header contract.
- `vh8` (`unsigned char vh8`): Parameter `vh8`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id inexistente o rect vacio). RLC_StackClear no toca shots.

Source: `modules/camera/src/rlc.h`.

##### `RLC_StackCount`

```c
int RLC_StackCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/camera/src/rlc.h`.

##### `RLC_StackAt`

```c
int RLC_StackAt(int i, RLC_StackEntry* out);
```

Public operation `Stack At`; see the header contract for exact behavior.

**Args:**

- `i` (`int i`): Item index.
- `out` (`RLC_StackEntry* out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 1 ok, 0 fuera de rango

Source: `modules/camera/src/rlc.h`.

##### `RLC_StackClear`

```c
void RLC_StackClear(void);
```

Public operation `Stack Clear`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_FogFactor`

```c
float RLC_FogFactor(float dist);
```

Public operation `Fog Factor`; see the header contract for exact behavior.

**Args:**

- `dist` (`float dist`): Parameter `dist`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: 0 = limpio .. 1 = niebla plena

Source: `modules/camera/src/rlc.h`.

##### `RLC_FogColor`

```c
void RLC_FogColor(const float rgba[4], float dist, float out[4]);
```

Public operation `Fog Color`; see the header contract for exact behavior.

**Args:**

- `rgba` (`const float rgba[4]`): Parameter `rgba`; see the header contract.
- `dist` (`float dist`): Parameter `dist`; see the header contract.
- `out` (`float out[4]`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/camera/src/rlc.h`.

##### `RLC_SkyColor`

```c
void RLC_SkyColor(const float rayDir[3], float out[4]);
```

Public operation `Sky Color`; see the header contract for exact behavior.

**Args:**

- `rayDir` (`const float rayDir[3]`): Parameter `rayDir`; see the header contract.
- `out` (`float out[4]`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: rayDir no nulo

Source: `modules/camera/src/rlc.h`.

##### `RLC_ToneColor`

```c
void RLC_ToneColor(const float rgba[4], float out[4]);
```

Public operation `Tone Color`; see the header contract for exact behavior.

**Args:**

- `rgba` (`const float rgba[4]`): Parameter `rgba`; see the header contract.
- `out` (`float out[4]`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: exposure+tonemap

Source: `modules/camera/src/rlc.h`.

##### `RLC2_Init`

```c
void RLC2_Init(const RLC2_Cfg* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const RLC2_Cfg* cfg`): Configuration values.

**Returns:**

- `void`: No return value.

> Header contract: Inicializa y TELEPORTA al origen (0,0) con la configuración dada. cfg NULL o campos inválidos: se usan los defaults del contrato.

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_SetZoom`

```c
void RLC2_SetZoom(float zx, float zy);
```

Sets the requested value or state.

**Args:**

- `zx` (`float zx`): Parameter `zx`; see the header contract.
- `zy` (`float zy`): Parameter `zy`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Zoom por eje (valores <=0 se corrigen a 1; NO re-clampa retroactivo).

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_Teleport`

```c
void RLC2_Teleport(float x, float y);
```

Public operation `Teleport`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `void`: No return value.

> Header contract: Ancla al objetivo SIN suavizado: posición = objetivo (clamped), sin offsets acumulados. Reset completo del seguimiento.

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_Update`

```c
void RLC2_Update(float dt, float target_x, float target_y);
```

Updates the requested state.

**Args:**

- `dt` (`float dt`): Time step or interval.
- `target_x` (`float target_x`): Parameter `target_x`; see the header contract.
- `target_y` (`float target_y`): Parameter `target_y`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Un paso de seguimiento hacia el objetivo (target en px del mundo). dt <= 0: el paso se ignora (sin estado).

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_GetCenter`

```c
void RLC2_GetCenter(float* cx, float* cy);
```

Gets the requested value or state.

**Args:**

- `cx` (`float* cx`): Parameter `cx`; see the header contract.
- `cy` (`float* cy`): Parameter `cy`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Centro de la vista tras el último Update/Teleport.

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_GetOrigin`

```c
void RLC2_GetOrigin(float* ox, float* oy);
```

Gets the requested value or state.

**Args:**

- `ox` (`float* ox`): Parameter `ox`; see the header contract.
- `oy` (`float* oy`): Parameter `oy`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Top-left de la vista (centro - vista_efectiva/2), ya clamped.

Source: `modules/camera/src/rlc2.h`.

##### `RLC2_GetView`

```c
void RLC2_GetView(float* w, float* h);
```

Gets the requested value or state.

**Args:**

- `w` (`float* w`): Parameter `w`; see the header contract.
- `h` (`float* h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Vista efectiva en px (view / zoom por eje).

Source: `modules/camera/src/rlc2.h`.

## `deform`

### Headers

- `modules/deform/src/rldf.h`
- `modules/deform/src/rldf_raylib.h`

#### Public types

- `RLDF_Material`
- `RLDF_Op`
- `RLDF_OpCfg`

#### Public macros and constants

- `RLDF_MAX_MESHES`
- `RLDF_MAX_VERTS`

#### Functions

##### `RLDF_Metal`

```c
RLDF_Material RLDF_Metal(void);
```

Public operation `Metal`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `RLDF_Material`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Material predefinido: chapa metalica (se abolla y queda abollada)

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Rubber`

```c
RLDF_Material RLDF_Rubber(void);
```

Public operation `Rubber`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `RLDF_Material`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Material predefinido: goma (se hunde y vuelve)

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Clay`

```c
RLDF_Material RLDF_Clay(void);
```

Public operation `Clay`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `RLDF_Material`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Material predefinido: plastilina (todo queda)

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Init`

```c
int RLDF_Init(uint32_t seed);
```

Initializes the module or object.

**Args:**

- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Shutdown`

```c
void RLDF_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_AddMesh`

```c
int RLDF_AddMesh(const float *vertices, int count, const RLDF_Material *mat);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `vertices` (`const float *vertices`): Parameter `vertices`; see the header contract.
- `count` (`int count`): Count, capacity, or limit.
- `mat` (`const RLDF_Material *mat`): Parameter `mat`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Malla = buffer de posiciones (count float[3]). Copia interna estatica. Devuelve id >= 0, -1 si no cabe.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetMaterial`

```c
void RLDF_SetMaterial(int meshId, const RLDF_Material *mat);
```

Sets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `mat` (`const RLDF_Material *mat`): Parameter `mat`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetQuality`

```c
void RLDF_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..3: escalones de coste

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetWind`

```c
void RLDF_SetWind(const float dir[3], float strength, float gustFreq);
```

Sets the requested value or state.

**Args:**

- `dir` (`const float dir[3]`): Parameter `dir`; see the header contract.
- `strength` (`float strength`): Parameter `strength`; see the header contract.
- `gustFreq` (`float gustFreq`): Parameter `gustFreq`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Epoca: banderas y hierba de los juegos de los 90 (fuerza senoidal barata por frame). Moderno: la rafaga es una onda de Ammann et al simplificada — strength modulada por 0.7+0.3*sin(t*gustFreq), sin ruido caro. Fusion: empuje continuo al buffer elastico: el material con recovery alto forma equilibrio visible (sag), y al cortar el viento VUELVE solo. Determinista: la fase viene del tiempo acumulado 

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Impact`

```c
void RLDF_Impact(int meshId, const float point[3], const float dir[3], float strength, float radius);
```

Public operation `Impact`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `point` (`const float point[3]`): Parameter `point`; see the header contract.
- `dir` (`const float dir[3]`): Parameter `dir`; see the header contract.
- `strength` (`float strength`): Parameter `strength`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Impacto: punto de contacto, fuerza (unidades arbitrarias), radio de falloff. Los vertices a distancia d <= radius se hunden a lo largo de dir con kernel 1-(d/radius)^2, escalado por stiffness.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Squash`

```c
void RLDF_Squash(int meshId, int axis, float factor);
```

Public operation `Squash`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `axis` (`int axis`): Parameter `axis`; see the header contract.
- `factor` (`float factor`): Parameter `factor`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Deformacion estilizada (sin impacto): aplastar a lo largo de axis factor<1 estira los otros dos ejes (volumen aprox constante).

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetOperator`

```c
void RLDF_SetOperator(int meshId, const RLDF_OpCfg *cfg);
```

Sets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `cfg` (`const RLDF_OpCfg *cfg`): Configuration values.

**Returns:**

- `void`: No return value.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetMorph`

```c
int RLDF_SetMorph(int meshId, const float *target, int count);
```

Sets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `target` (`const float *target`): Parameter `target`; see the header contract.
- `count` (`int count`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Mezclar dos buffers declarados: pos = base + (target-base)*w. Epoca: los morph targets de los FPS de los 90 (Quake: alias frames). Moderno: el peso por mesh con re-cooking determinista (misma filosofia que los operadores: transform de autor sobre base, se pone ANTES de golpear; los impactos posteriores componen encima). w=0 = base exacta, w=1 = target exacto. weight fuera de [0,1] se recorta. NULL

Source: `modules/deform/src/rldf.h`.

##### `RLDF_MorphWeight`

```c
void RLDF_MorphWeight(int meshId, float w);
```

Public operation `Morph Weight`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `w` (`float w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_SetPBD`

```c
int RLDF_SetPBD(int meshId, float stiffness, int iterations);
```

Sets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `stiffness` (`float stiffness`): Parameter `stiffness`; see the header contract.
- `iterations` (`int iterations`): Parameter `iterations`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Proyeccion de restricciones de distancia sobre los vecinos-K (4) de cada vertice EN EL REPOSO (la topologia se construye UNA vez al activar, O(n^2) de configuracion, sin malloc). Epoca: Jakobsen 2001 (Hitman): Verlet + relajacion Gauss-Seidel de restricciones, pocas iteraciones. Moderno: PBD/XPBD (Muller 2007, Macklin 2016) — la correccion de cada restriccion se reparte a mitades y se escala por s

Source: `modules/deform/src/rldf.h`.

##### `RLDF_PBDConstraints`

```c
int RLDF_PBDConstraints(int meshId);
```

Public operation `PBDConstraints`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_Tick`

```c
void RLDF_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: recuperacion elastica + damping

Source: `modules/deform/src/rldf.h`.

##### `RLDF_GetVertices`

```c
const float * RLDF_GetVertices(int meshId, int *count);
```

Gets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `count` (`int *count`): Count, capacity, or limit.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Buffer vivo de posiciones deformadas (count x float[3]).

Source: `modules/deform/src/rldf.h`.

##### `RLDF_MaxDisplacement`

```c
float RLDF_MaxDisplacement(int meshId);
```

Public operation `Max Displacement`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Desplazamiento maximo absoluto (para oracle y HUD).

Source: `modules/deform/src/rldf.h`.

##### `RLDF_MeshVertexCount`

```c
int RLDF_MeshVertexCount(int meshId);
```

Returns the number of tracked items.

**Args:**

- `meshId` (`int meshId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/deform/src/rldf.h`.

##### `RLDF_DrawGridLines3D`

```c
static inline void RLDF_DrawGridLines3D(int meshId, int gridW, int gridH, Color col);
```

Draws the requested primitive or entity.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `gridW` (`int gridW`): Parameter `gridW`; see the header contract.
- `gridH` (`int gridH`): Parameter `gridH`; see the header contract.
- `col` (`Color col`): Parameter `col`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Dibuja una malla-rejilla (gridW x gridH, creada fila por fila) como lineas 3D siguiendo los vertices deformados.

Source: `modules/deform/src/rldf_raylib.h`.

##### `RLDF_DrawImpactMark`

```c
static inline void RLDF_DrawImpactMark(const float point[3], float radius, Color col);
```

Draws the requested primitive or entity.

**Args:**

- `point` (`const float point[3]`): Parameter `point`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `col` (`Color col`): Parameter `col`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Marca de impacto: anillo en el punto (feedback del golpe).

Source: `modules/deform/src/rldf_raylib.h`.

## `ganim`

### Headers

- `modules/ganim/src/ganim.h`
- `modules/ganim/src/ganim_glb.h`

#### Public types

- `GANChannel`
- `GANConfig`
- `GANEvent`
- `GANHumanoid`
- `GANLoadResult`
- `GANQuality`
- `GANQuat`
- `GANResult`
- `GANStats`
- `GANTransform`
- `GANVec3`

#### Public macros and constants

- `GANIM_VERSION`
- `GAN_MAX_NAME`

#### Functions

##### `GAN_Init`

```c
GANResult GAN_Init(const GANConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GANConfig* cfg`): Configuration values.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Shutdown`

```c
void GAN_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_DefineBone`

```c
int GAN_DefineBone(const char* name, int32_t parent, GANHumanoid humanoid);
```

Public operation `Define Bone`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `parent` (`int32_t parent`): Parameter `parent`; see the header contract.
- `humanoid` (`GANHumanoid humanoid`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Esqueleto: los padres se declaran antes (orden = pasada de composición). humanoid: rol de la tabla VRM o GAN_H_NONE.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_BoneId`

```c
int GAN_BoneId(const char* name);
```

Public operation `Bone Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_BoneName`

```c
const char* GAN_BoneName(int boneId);
```

Public operation `Bone Name`; see the header contract for exact behavior.

**Args:**

- `boneId` (`int boneId`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_BoneParent`

```c
int GAN_BoneParent(int boneId);
```

Public operation `Bone Parent`; see the header contract for exact behavior.

**Args:**

- `boneId` (`int boneId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Humanoid`

```c
GANHumanoid GAN_Humanoid(int boneId);
```

Public operation `Humanoid`; see the header contract for exact behavior.

**Args:**

- `boneId` (`int boneId`): Item identifier.

**Returns:**

- `GANHumanoid`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_BoneCount`

```c
int GAN_BoneCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SetRest`

```c
GANResult GAN_SetRest(int boneId, const GANTransform* local);
```

Sets the requested value or state.

**Args:**

- `boneId` (`int boneId`): Item identifier.
- `local` (`const GANTransform* local`): Parameter `local`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SetQuality`

```c
void GAN_SetQuality(GANQuality q);
```

Sets the requested value or state.

**Args:**

- `q` (`GANQuality q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Calidad (LOD de esqueleto): filtra qué huesos se actualizan por frame.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Quality`

```c
GANQuality GAN_Quality(void);
```

Public operation `Quality`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GANQuality`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_ClipBegin`

```c
int GAN_ClipBegin(const char* name, float durSec);
```

Public operation `Clip Begin`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `durSec` (`float durSec`): Parameter `durSec`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: clipId o -1

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Track`

```c
GANResult GAN_Track(int clipId, int boneId, GANChannel ch, const float* times, const void* values, int count);
```

Public operation `Track`; see the header contract for exact behavior.

**Args:**

- `clipId` (`int clipId`): Item identifier.
- `boneId` (`int boneId`): Item identifier.
- `ch` (`GANChannel ch`): Parameter `ch`; see the header contract.
- `times` (`const float* times`): Parameter `times`; see the header contract.
- `values` (`const void* values`): Parameter `values`; see the header contract.
- `count` (`int count`): Count, capacity, or limit.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_ClipEnd`

```c
int GAN_ClipEnd(void);
```

Public operation `Clip End`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: confirma y devuelve el id definitivo

Source: `modules/ganim/src/ganim.h`.

##### `GAN_ClipId`

```c
int GAN_ClipId(const char* name);
```

Public operation `Clip Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_ClipDuration`

```c
float GAN_ClipDuration(int clipId);
```

Public operation `Clip Duration`; see the header contract for exact behavior.

**Args:**

- `clipId` (`int clipId`): Item identifier.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Play`

```c
int GAN_Play(int clipId, bool loop, float speed);
```

Starts playback or an operation.

**Args:**

- `clipId` (`int clipId`): Item identifier.
- `loop` (`bool loop`): Parameter `loop`; see the header contract.
- `speed` (`float speed`): Parameter `speed`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: samplerId o -1

Source: `modules/ganim/src/ganim.h`.

##### `GAN_CrossFade`

```c
GANResult GAN_CrossFade(int samplerId, int clipId, float durSec, bool loop, float speed);
```

Public operation `Cross Fade`; see the header contract for exact behavior.

**Args:**

- `samplerId` (`int samplerId`): Item identifier.
- `clipId` (`int clipId`): Item identifier.
- `durSec` (`float durSec`): Parameter `durSec`; see the header contract.
- `loop` (`bool loop`): Parameter `loop`; see the header contract.
- `speed` (`float speed`): Parameter `speed`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Stop`

```c
GANResult GAN_Stop(int samplerId, float fadeSec);
```

Stops the requested operation.

**Args:**

- `samplerId` (`int samplerId`): Item identifier.
- `fadeSec` (`float fadeSec`): Parameter `fadeSec`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SamplerActive`

```c
bool GAN_SamplerActive(int samplerId);
```

Public operation `Sampler Active`; see the header contract for exact behavior.

**Args:**

- `samplerId` (`int samplerId`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SamplerTime`

```c
float GAN_SamplerTime(int samplerId);
```

Public operation `Sampler Time`; see the header contract for exact behavior.

**Args:**

- `samplerId` (`int samplerId`): Item identifier.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SetTime`

```c
GANResult GAN_SetTime(int samplerId, float t);
```

Sets the requested value or state.

**Args:**

- `samplerId` (`int samplerId`): Item identifier.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_Tick`

```c
void GAN_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: UNA pasada por frame: avanza samplers, muestrea, mezcla por pesos y compone la pose mundial (padres primero). Coste O(huesos).

Source: `modules/ganim/src/ganim.h`.

##### `GAN_GetLocal`

```c
const GANTransform* GAN_GetLocal(int boneId);
```

Gets the requested value or state.

**Args:**

- `boneId` (`int boneId`): Item identifier.

**Returns:**

- `const GANTransform*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: pose mezclada local

Source: `modules/ganim/src/ganim.h`.

##### `GAN_GetWorld`

```c
const GANTransform* GAN_GetWorld(int boneId);
```

Gets the requested value or state.

**Args:**

- `boneId` (`int boneId`): Item identifier.

**Returns:**

- `const GANTransform*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: pose compuesta

Source: `modules/ganim/src/ganim.h`.

##### `GAN_PoseCapture`

```c
uint32_t GAN_PoseCapture(GANTransform *localOut, GANTransform *worldOut, uint32_t max);
```

Public operation `Pose Capture`; see the header contract for exact behavior.

**Args:**

- `localOut` (`GANTransform *localOut`): Parameter `localOut`; see the header contract.
- `worldOut` (`GANTransform *worldOut`): Parameter `worldOut`; see the header contract.
- `max` (`uint32_t max`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Captura de pose para ragdoll/backend: buffers del caller, sin malloc nuevo. Devuelve huesos escritos (0 si max=0 o ambas salidas NULL).

Source: `modules/ganim/src/ganim.h`.

##### `GAN_PoseRestore`

```c
GANResult GAN_PoseRestore(const GANTransform *local, uint32_t count);
```

Public operation `Pose Restore`; see the header contract for exact behavior.

**Args:**

- `local` (`const GANTransform *local`): Parameter `local`; see the header contract.
- `count` (`uint32_t count`): Count, capacity, or limit.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Restaura pose local completa y recompone mundo padres→hijos. No altera rest/samplers/capas/IK; count debe ser GAN_BoneCount().

Source: `modules/ganim/src/ganim.h`.

##### `GAN_GetMatrix`

```c
bool GAN_GetMatrix(int boneId, float out16[16]);
```

Gets the requested value or state.

**Args:**

- `boneId` (`int boneId`): Item identifier.
- `out16` (`float out16[16]`): Output parameter.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Pose mundial como mat4 COLUMN-MAJOR T·R·S del motor (16 floats).

Source: `modules/ganim/src/ganim.h`.

##### `GAN_SkinPalette`

```c
int GAN_SkinPalette(float* out, uint32_t maxBones);
```

Public operation `Skin Palette`; see the header contract for exact behavior.

**Args:**

- `out` (`float* out`): Output or data buffer.
- `maxBones` (`uint32_t maxBones`): Parameter `maxBones`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Paleta COMPLETA en orden de hueso (16 floats por hueso): el ÚNICO acoplamiento con el renderer (dato plano para GPU o skinning CPU). Devuelve las matrices escritas (min(huesos, maxBones)) o -1 si !out.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LayerAdd`

```c
int GAN_LayerAdd(int clipId, bool loop, float speed, uint64_t mask, float weight);
```

Public operation `Layer Add`; see the header contract for exact behavior.

**Args:**

- `clipId` (`int clipId`): Item identifier.
- `loop` (`bool loop`): Parameter `loop`; see the header contract.
- `speed` (`float speed`): Parameter `speed`; see the header contract.
- `mask` (`uint64_t mask`): Parameter `mask`; see the header contract.
- `weight` (`float weight`): Parameter `weight`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Capa sobre la pose base: muestrea SU clip con su propio tiempo y mezcla lerp(localBase, localCapa, peso) SOLO en huesos enmascarados (bit i = hueso i; mask 0 = capa sin efecto). Aplicadas en orden de layerId ASC (cada una mezcla sobre el resultado de la anterior). layerId o -1.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LayerWeight`

```c
GANResult GAN_LayerWeight(int layerId, float weight);
```

Public operation `Layer Weight`; see the header contract for exact behavior.

**Args:**

- `layerId` (`int layerId`): Item identifier.
- `weight` (`float weight`): Parameter `weight`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: clamp 0..1, en vivo

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LayerRemove`

```c
GANResult GAN_LayerRemove(int layerId);
```

Public operation `Layer Remove`; see the header contract for exact behavior.

**Args:**

- `layerId` (`int layerId`): Item identifier.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: lápida: id estable

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LayerActive`

```c
bool GAN_LayerActive(int layerId);
```

Public operation `Layer Active`; see the header contract for exact behavior.

**Args:**

- `layerId` (`int layerId`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LayerCount`

```c
int GAN_LayerCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: capas activas

Source: `modules/ganim/src/ganim.h`.

##### `GAN_IKAdd`

```c
int GAN_IKAdd(int boneUpper, int boneLower, const float target[3], const float poleHint[3]);
```

Public operation `IKAdd`; see the header contract for exact behavior.

**Args:**

- `boneUpper` (`int boneUpper`): Parameter `boneUpper`; see the header contract.
- `boneLower` (`int boneLower`): Parameter `boneLower`; see the header contract.
- `target` (`const float target[3]`): Parameter `target`; see the header contract.
- `poleHint` (`const float poleHint[3]`): Parameter `poleHint`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Cadena upper->lower resuelta en el Tick (tras capas, antes de componer mundo): ley de cosenos con longitudes REPOSO; poleHint decide el lado del doblez. target y poleHint en ESPACIO MUNDO de la raíz. Sin iteraciones: solución cerrada, determinista. ikId o -1.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_IKTarget`

```c
GANResult GAN_IKTarget(int ikId, float x, float y, float z);
```

Public operation `IKTarget`; see the header contract for exact behavior.

**Args:**

- `ikId` (`int ikId`): Item identifier.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_IKWeight`

```c
GANResult GAN_IKWeight(int ikId, float weight);
```

Public operation `IKWeight`; see the header contract for exact behavior.

**Args:**

- `ikId` (`int ikId`): Item identifier.
- `weight` (`float weight`): Parameter `weight`; see the header contract.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: mezcla la corrección, 0..1

Source: `modules/ganim/src/ganim.h`.

##### `GAN_IKRemove`

```c
GANResult GAN_IKRemove(int ikId);
```

Public operation `IKRemove`; see the header contract for exact behavior.

**Args:**

- `ikId` (`int ikId`): Item identifier.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_IKActive`

```c
bool GAN_IKActive(int ikId);
```

Public operation `IKActive`; see the header contract for exact behavior.

**Args:**

- `ikId` (`int ikId`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_EventAdd`

```c
GANResult GAN_EventAdd(int clipId, float tSec, uint32_t id);
```

Public operation `Event Add`; see the header contract for exact behavior.

**Args:**

- `clipId` (`int clipId`): Item identifier.
- `tSec` (`float tSec`): Parameter `tSec`; see the header contract.
- `id` (`uint32_t id`): Item identifier.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Declara un evento EN el clip (orden interno t ASC, id ASC; duplicados válidos). Durante GAN_Tick se emiten los de la ventana [tAnterior, tActual) (con wrap en loops) a la cola fija.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_EventCount`

```c
int GAN_EventCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_EventAt`

```c
bool GAN_EventAt(int i, GANEvent* out);
```

Public operation `Event At`; see the header contract for exact behavior.

**Args:**

- `i` (`int i`): Item index.
- `out` (`GANEvent* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_EventsClear`

```c
void GAN_EventsClear(void);
```

Public operation `Events Clear`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_QuatNlerp`

```c
GANQuat GAN_QuatNlerp(GANQuat a, GANQuat b, float t);
```

Public operation `Quat Nlerp`; see the header contract for exact behavior.

**Args:**

- `a` (`GANQuat a`): Parameter `a`; see the header contract.
- `b` (`GANQuat b`): Parameter `b`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GANQuat`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Matemáticas públicas (por si otra capa las reutiliza).

Source: `modules/ganim/src/ganim.h`.

##### `GAN_QuatMul`

```c
GANQuat GAN_QuatMul(GANQuat a, GANQuat b);
```

Public operation `Quat Mul`; see the header contract for exact behavior.

**Args:**

- `a` (`GANQuat a`): Parameter `a`; see the header contract.
- `b` (`GANQuat b`): Parameter `b`; see the header contract.

**Returns:**

- `GANQuat`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_QuatRotate`

```c
GANVec3 GAN_QuatRotate(GANQuat q, GANVec3 v);
```

Public operation `Quat Rotate`; see the header contract for exact behavior.

**Args:**

- `q` (`GANQuat q`): Parameter `q`; see the header contract.
- `v` (`GANVec3 v`): Parameter `v`; see the header contract.

**Returns:**

- `GANVec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_GetError`

```c
GANResult GAN_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_GetStats`

```c
const GANStats* GAN_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GANStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ganim/src/ganim.h`.

##### `GAN_LoadGLB`

```c
GANResult GAN_LoadGLB(const char* path, GANLoadResult* out);
```

Loads state from the supplied source.

**Args:**

- `path` (`const char* path`): File path or name.
- `out` (`GANLoadResult* out`): Output or data buffer.

**Returns:**

- `GANResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Carga un .vrm/.vrma/.glb y define huesos + clips en la sesión viva. Devuelve GAN_OK o un error honesto (fichero, magic, JSON, presupuesto).

Source: `modules/ganim/src/ganim_glb.h`.

## `garena`

### Headers

- `modules/garena/src/garena.h`
- `modules/garena/src/garena_raylib.h`

#### Public types

- `GARaylibRenderer`
- `GarenaAnimClip`
- `GarenaAnimKey`
- `GarenaAnimProperty`
- `GarenaBox`
- `GarenaEntity`
- `GarenaEntityData`
- `GarenaEntityKind`
- `GarenaHumanoidAnim`
- `GarenaHumanoidDef`
- `GarenaMap`
- `GarenaPart`
- `GarenaPartRole`
- `GarenaRamp`
- `GarenaRampAxis`
- `GarenaResult`
- `GarenaShape`
- `GarenaShapeDef`
- `GarenaTrack`
- `GarenaWeaponDef`
- `GarenaWeaponKind`
- `GarenaWorld`

#### Public macros and constants

- `GARENA_INVALID_ENTITY`
- `GARENA_MAP_EXTENT`
- `GARENA_MAP_MAX_BOXES`
- `GARENA_MAP_MAX_RAMPS`
- `GARENA_MAX_ENTITIES`
- `GARENA_MAX_KEYS`
- `GARENA_MAX_NAME`
- `GARENA_MAX_PARTS`
- `GARENA_MAX_TRACKS`
- `GARENA_VERSION`

#### Functions

##### `GARENA_Init`

```c
GarenaResult GARENA_Init(GarenaWorld* world);
```

Initializes the module or object.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_Shutdown`

```c
void GARENA_Shutdown(GarenaWorld* world);
```

Releases resources held by the module or object.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena.h`.

##### `GARENA_GetError`

```c
GarenaResult GARENA_GetError(const GarenaWorld* world);
```

Gets the requested value or state.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_EntityCount`

```c
uint32_t GARENA_EntityCount(const GarenaWorld* world);
```

Returns the number of tracked items.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/garena/src/garena.h`.

##### `GARENA_Get`

```c
const GarenaEntityData* GARENA_Get(const GarenaWorld* world, GarenaEntity id);
```

Gets the requested value or state.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.

**Returns:**

- `const GarenaEntityData*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SpawnShape`

```c
GarenaEntity GARENA_SpawnShape(GarenaWorld* world, const GarenaShapeDef* def);
```

Public operation `Spawn Shape`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `def` (`const GarenaShapeDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GarenaEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SpawnHumanoid`

```c
GarenaEntity GARENA_SpawnHumanoid(GarenaWorld* world, const GarenaHumanoidDef* def);
```

Public operation `Spawn Humanoid`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `def` (`const GarenaHumanoidDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GarenaEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SpawnWeapon`

```c
GarenaEntity GARENA_SpawnWeapon(GarenaWorld* world, const GarenaWeaponDef* def);
```

Public operation `Spawn Weapon`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `def` (`const GarenaWeaponDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GarenaEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SetMesh`

```c
GarenaResult GARENA_SetMesh(GarenaWorld* world, GarenaEntity id, uint32_t mesh_id);
```

Sets the requested value or state.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `mesh_id` (`uint32_t mesh_id`): Item identifier.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SetTransform`

```c
GarenaResult GARENA_SetTransform(GarenaWorld* world, GarenaEntity id, GM_Vec3 position, GM_Quat rotation, GM_Vec3 scale);
```

Sets the requested value or state.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `position` (`GM_Vec3 position`): Parameter `position`; see the header contract.
- `rotation` (`GM_Quat rotation`): Parameter `rotation`; see the header contract.
- `scale` (`GM_Vec3 scale`): Parameter `scale`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_Attach`

```c
GarenaResult GARENA_Attach(GarenaWorld* world, GarenaEntity child, GarenaEntity parent);
```

Public operation `Attach`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `child` (`GarenaEntity child`): Parameter `child`; see the header contract.
- `parent` (`GarenaEntity parent`): Parameter `parent`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_AttachWeapon`

```c
GarenaResult GARENA_AttachWeapon(GarenaWorld* world, GarenaEntity humanoid, GarenaEntity weapon);
```

Public operation `Attach Weapon`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `humanoid` (`GarenaEntity humanoid`): Item identifier.
- `weapon` (`GarenaEntity weapon`): Parameter `weapon`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_Destroy`

```c
GarenaResult GARENA_Destroy(GarenaWorld* world, GarenaEntity id);
```

Public operation `Destroy`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_GetWorldMatrix`

```c
GarenaResult GARENA_GetWorldMatrix(const GarenaWorld* world, GarenaEntity id, GM_Mat4* out);
```

Gets the requested value or state.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_GetPartMatrix`

```c
GarenaResult GARENA_GetPartMatrix(const GarenaWorld* world, GarenaEntity id, uint32_t part, GM_Mat4* out);
```

Gets the requested value or state.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `part` (`uint32_t part`): Parameter `part`; see the header contract.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_PlayClip`

```c
GarenaResult GARENA_PlayClip(GarenaWorld* world, GarenaEntity id, const GarenaAnimClip* clip);
```

Starts playback or an operation.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `clip` (`const GarenaAnimClip* clip`): Parameter `clip`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_PlayHumanoidAnim`

```c
GarenaResult GARENA_PlayHumanoidAnim(GarenaWorld* world, GarenaEntity id, GarenaHumanoidAnim anim);
```

Starts playback or an operation.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `anim` (`GarenaHumanoidAnim anim`): Parameter `anim`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_StopAnimation`

```c
GarenaResult GARENA_StopAnimation(GarenaWorld* world, GarenaEntity id);
```

Stops the requested operation.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_SeekAnimation`

```c
GarenaResult GARENA_SeekAnimation(GarenaWorld* world, GarenaEntity id, float time);
```

Public operation `Seek Animation`; see the header contract for exact behavior.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.
- `time` (`float time`): Parameter `time`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_Tick`

```c
void GARENA_Tick(GarenaWorld* world, float dt);
```

Advances the module by the supplied time step.

**Args:**

- `world` (`GarenaWorld* world`): Parameter `world`; see the header contract.
- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena.h`.

##### `GARENA_MapInit`

```c
void GARENA_MapInit(GarenaMap* map);
```

Public operation `Map Init`; see the header contract for exact behavior.

**Args:**

- `map` (`GarenaMap* map`): Parameter `map`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena.h`.

##### `GARENA_MapArena`

```c
void GARENA_MapArena(GarenaMap* map);
```

Public operation `Map Arena`; see the header contract for exact behavior.

**Args:**

- `map` (`GarenaMap* map`): Parameter `map`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena.h`.

##### `GARENA_MapAddBox`

```c
GarenaResult GARENA_MapAddBox(GarenaMap* map, const GarenaBox* box);
```

Public operation `Map Add Box`; see the header contract for exact behavior.

**Args:**

- `map` (`GarenaMap* map`): Parameter `map`; see the header contract.
- `box` (`const GarenaBox* box`): Parameter `box`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_MapAddRamp`

```c
GarenaResult GARENA_MapAddRamp(GarenaMap* map, const GarenaRamp* ramp);
```

Public operation `Map Add Ramp`; see the header contract for exact behavior.

**Args:**

- `map` (`GarenaMap* map`): Parameter `map`; see the header contract.
- `ramp` (`const GarenaRamp* ramp`): Parameter `ramp`; see the header contract.

**Returns:**

- `GarenaResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARENA_MapHeight`

```c
float GARENA_MapHeight(const GarenaMap* map, float x, float z);
```

Public operation `Map Height`; see the header contract for exact behavior.

**Args:**

- `map` (`const GarenaMap* map`): Parameter `map`; see the header contract.
- `x` (`float x`): X coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/garena/src/garena.h`.

##### `GARaylibInit`

```c
int GARaylibInit(GARaylibRenderer* renderer);
```

Public operation `GARaylib Init`; see the header contract for exact behavior.

**Args:**

- `renderer` (`GARaylibRenderer* renderer`): Parameter `renderer`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/garena/src/garena_raylib.h`.

##### `GARaylibShutdown`

```c
void GARaylibShutdown(GARaylibRenderer* renderer);
```

Public operation `GARaylib Shutdown`; see the header contract for exact behavior.

**Args:**

- `renderer` (`GARaylibRenderer* renderer`): Parameter `renderer`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena_raylib.h`.

##### `GARaylibColor`

```c
Color GARaylibColor(uint32_t color);
```

Public operation `GARaylib Color`; see the header contract for exact behavior.

**Args:**

- `color` (`uint32_t color`): Parameter `color`; see the header contract.

**Returns:**

- `Color`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/garena/src/garena_raylib.h`.

##### `GARaylibDrawMap`

```c
void GARaylibDrawMap(const GARaylibRenderer* renderer, const GarenaMap* map);
```

Public operation `GARaylib Draw Map`; see the header contract for exact behavior.

**Args:**

- `renderer` (`const GARaylibRenderer* renderer`): Parameter `renderer`; see the header contract.
- `map` (`const GarenaMap* map`): Parameter `map`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena_raylib.h`.

##### `GARaylibDrawEntity`

```c
void GARaylibDrawEntity(const GARaylibRenderer* renderer, const GarenaWorld* world, GarenaEntity id);
```

Public operation `GARaylib Draw Entity`; see the header contract for exact behavior.

**Args:**

- `renderer` (`const GARaylibRenderer* renderer`): Parameter `renderer`; see the header contract.
- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena_raylib.h`.

##### `GARaylibDrawEntityPrimitives`

```c
void GARaylibDrawEntityPrimitives(const GarenaWorld* world, GarenaEntity id);
```

Public operation `GARaylib Draw Entity Primitives`; see the header contract for exact behavior.

**Args:**

- `world` (`const GarenaWorld* world`): Parameter `world`; see the header contract.
- `id` (`GarenaEntity id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/garena/src/garena_raylib.h`.

## `gassets`

### Headers

- `modules/gassets/src/gassets.h`
- `modules/gassets/src/gassets_gpk.h`
- `modules/gassets/src/gassets_host.h`

#### Public types

- `GAConfig`
- `GAReloadFn`
- `GAResult`
- `GAStats`
- `GA_HOST_Config`
- `GA_HOST_ReadFn`
- `GA_HOST_StatFn`
- `GA_Handle`

#### Public macros and constants

- `GAGPK_MAX_SOURCES`
- `GASSETS_HOST_VERSION`
- `GASSETS_VERSION`

#### Functions

##### `GA_Init`

```c
int GA_Init(const GAConfig *cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GAConfig *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Vida

Source: `modules/gassets/src/gassets.h`.

##### `GA_Shutdown`

```c
void GA_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Id`

```c
int GA_Id(const char *name);
```

Public operation `Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: registra si no existe; id >= 0

Source: `modules/gassets/src/gassets.h`.

##### `GA_Find`

```c
int GA_Find(const char *name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no existe (NO registra)

Source: `modules/gassets/src/gassets.h`.

##### `GA_Name`

```c
const char * GA_Name(int id);
```

Public operation `Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Publish`

```c
int GA_Publish(int id, const void *bytes, uint32_t size);
```

Public operation `Publish`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `bytes` (`const void *bytes`): Parameter `bytes`; see the header contract.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: size 0 = vacío

Source: `modules/gassets/src/gassets.h`.

##### `GA_Bytes`

```c
const void * GA_Bytes(int id, uint32_t *sizeOut);
```

Public operation `Bytes`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `sizeOut` (`uint32_t *sizeOut`): Parameter `sizeOut`; see the header contract.

**Returns:**

- `const void *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Version`

```c
uint32_t GA_Version(int id);
```

Public operation `Version`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Depend`

```c
int GA_Depend(int dependiente, int causa);
```

Public operation `Depend`; see the header contract for exact behavior.

**Args:**

- `dependiente` (`int dependiente`): Parameter `dependiente`; see the header contract.
- `causa` (`int causa`): Parameter `causa`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Manifiesto: dependiente depende de causa. Ciclos = GA_ERR_ARG (check O(prof)).

Source: `modules/gassets/src/gassets.h`.

##### `GA_IsDirty`

```c
int GA_IsDirty(int id);
```

Public operation `Is Dirty`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Recarga: suciedad transitiva y consumo en ORDEN DE ID (determinista).

Source: `modules/gassets/src/gassets.h`.

##### `GA_DrainReloads`

```c
int GA_DrainReloads(GAReloadFn fn, void *user);
```

Public operation `Drain Reloads`; see the header contract for exact behavior.

**Args:**

- `fn` (`GAReloadFn fn`): Parameter `fn`; see the header contract.
- `user` (`void *user`): Parameter `user`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: consume todos los sucios en orden

Source: `modules/gassets/src/gassets.h`.

##### `GA_Reloads`

```c
uint32_t GA_Reloads(int id);
```

Public operation `Reloads`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: recargas consumidas del asset

Source: `modules/gassets/src/gassets.h`.

##### `GA_Deps`

```c
int GA_Deps(int id, int *out, uint32_t max);
```

Public operation `Deps`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `out` (`int *out`): Output or data buffer.
- `max` (`uint32_t max`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Deps de un asset (aristas donde es dependiente): llena out y devuelve cuántas hay (o las que caben). F0, para inspección y bundles.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Acquire`

```c
GA_Handle GA_Acquire(int id);
```

Public operation `Acquire`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GA_Handle`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: 0 si id inexistente

Source: `modules/gassets/src/gassets.h`.

##### `GA_Release`

```c
int GA_Release(GA_Handle h);
```

Public operation `Release`; see the header contract for exact behavior.

**Args:**

- `h` (`GA_Handle h`): Parameter `h`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: refs restantes (clamp 0)

Source: `modules/gassets/src/gassets.h`.

##### `GA_HandleBytes`

```c
const void * GA_HandleBytes(GA_Handle h, uint32_t *sizeOut);
```

Public operation `Handle Bytes`; see the header contract for exact behavior.

**Args:**

- `h` (`GA_Handle h`): Parameter `h`; see the header contract.
- `sizeOut` (`uint32_t *sizeOut`): Parameter `sizeOut`; see the header contract.

**Returns:**

- `const void *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL + STALE si caducó

Source: `modules/gassets/src/gassets.h`.

##### `GA_Refs`

```c
uint32_t GA_Refs(int id);
```

Public operation `Refs`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = sin interesados

Source: `modules/gassets/src/gassets.h`.

##### `GA_GetErrorCode`

```c
int GA_GetErrorCode(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Código del último error (GA_OK/.../GA_ERR_STALE); complementa el texto de GA_GetError para funciones que devuelven puntero.

Source: `modules/gassets/src/gassets.h`.

##### `GA_BundleSerialize`

```c
uint32_t GA_BundleSerialize(const int *ids, uint32_t n, uint8_t *buf, uint32_t cap);
```

Public operation `Bundle Serialize`; see the header contract for exact behavior.

**Args:**

- `ids` (`const int *ids`): Parameter `ids`; see the header contract.
- `n` (`uint32_t n`): Count, capacity, or limit.
- `buf` (`uint8_t *buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Vuelca los assets pedidos (orden CANÓNICO id ASC, dedupe) a un buffer plano: "GAB1" + versión + n + por asset {id, nombre, versión, size, bytes, deps por nombre}. Devuelve bytes escritos o 0 si no cabe.

Source: `modules/gassets/src/gassets.h`.

##### `GA_BundleLoad`

```c
int GA_BundleLoad(const uint8_t *buf, uint32_t len);
```

Public operation `Bundle Load`; see the header contract for exact behavior.

**Args:**

- `buf` (`const uint8_t *buf`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Registra y publica TODOS los assets del bundle (ATÓMICO: si algo falla no aplica nada). Deps: si la causa no está en el bundle ni registrada, la arista se omite (política tolerante). Devuelve el número de assets cargados o GA_ERR_*.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Request`

```c
int GA_Request(int id);
```

Public operation `Request`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: encola PENDING (FIFO de petición)

Source: `modules/gassets/src/gassets.h`.

##### `GA_Pending`

```c
bool GA_Pending(int id);
```

Public operation `Pending`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gassets/src/gassets.h`.

##### `GA_Fulfill`

```c
int GA_Fulfill(int id, const void *bytes, uint32_t size);
```

Public operation `Fulfill`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `bytes` (`const void *bytes`): Parameter `bytes`; see the header contract.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: publica y desencola

Source: `modules/gassets/src/gassets.h`.

##### `GA_Cancel`

```c
int GA_Cancel(int id);
```

Public operation `Cancel`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: desencola sin publicar

Source: `modules/gassets/src/gassets.h`.

##### `GA_Stats`

```c
const GAStats * GA_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GAStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gassets/src/gassets.h`.

##### `GA_GetError`

```c
const char * GA_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gassets/src/gassets.h`.

##### `GA_GPK_RegisterSource`

```c
int GA_GPK_RegisterSource(const GPKPack *pack);
```

Public operation `Register Source`; see the header contract for exact behavior.

**Args:**

- `pack` (`const GPKPack *pack`): Parameter `pack`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Registra un paquete montado (GPK_Mount del host) como fuente. 0 = ok, -1 = sin hueco, -2 = pack nulo. La última fuente montada tiene prioridad en la resolución.

Source: `modules/gassets/src/gassets_gpk.h`.

##### `GA_GPK_SourceCount`

```c
int GA_GPK_SourceCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Número de fuentes registradas.

Source: `modules/gassets/src/gassets_gpk.h`.

##### `GA_GPK_ResetSources`

```c
void GA_GPK_ResetSources(void);
```

Resets the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Vacía la lista de fuentes (nueva sesión / nuevo mundo).

Source: `modules/gassets/src/gassets_gpk.h`.

##### `GA_GPK_Import`

```c
int GA_GPK_Import(int assetId);
```

Public operation `Import`; see the header contract for exact behavior.

**Args:**

- `assetId` (`int assetId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Importa el asset (por su NOMBRE registrado en gassets) desde las fuentes, última primero. 0 = publicado (versión nueva, sucio); GA_ERR_NOT_FOUND = el nombre no está en ninguna fuente; GA_ERR_ARG = id malo / módulos no iniciados.

Source: `modules/gassets/src/gassets_gpk.h`.

##### `GA_GPK_WhereIs`

```c
int GA_GPK_WhereIs(int assetId);
```

Public operation `Where Is`; see the header contract for exact behavior.

**Args:**

- `assetId` (`int assetId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: ¿En qué fuente está el nombre del asset? Índice de fuente (0 = la primera montada) o -1 si no está.

Source: `modules/gassets/src/gassets_gpk.h`.

##### `GA_HOST_Init`

```c
int GA_HOST_Init(const GA_HOST_Config *cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GA_HOST_Config *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_Shutdown`

```c
void GA_HOST_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_SetStatFn`

```c
void GA_HOST_SetStatFn(GA_HOST_StatFn fn);
```

Sets the requested value or state.

**Args:**

- `fn` (`GA_HOST_StatFn fn`): Parameter `fn`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: NULL = stat POSIX real

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_SetReadFn`

```c
void GA_HOST_SetReadFn(GA_HOST_ReadFn fn);
```

Sets the requested value or state.

**Args:**

- `fn` (`GA_HOST_ReadFn fn`): Parameter `fn`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: NULL = fread POSIX real

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_Watch`

```c
int GA_HOST_Watch(const char *path);
```

Public operation `Watch`; see the header contract for exact behavior.

**Args:**

- `path` (`const char *path`): File path or name.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Registra un fichero vigilado (nombre de asset = path, id estable GA_Id). NO publica: el primer Tick que lo ve presente carga la v1.

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_Tick`

```c
int GA_HOST_Tick(uint32_t *publishedOut);
```

Advances the module by the supplied time step.

**Args:**

- `publishedOut` (`uint32_t *publishedOut`): Parameter `publishedOut`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Un frame del vigía: por cada vigilado (en orden de registro), stat; si el mtime cambió o es la primera vez, lee; publica SOLO si el contenido difiere del vigente. *publishedOut (si no NULL) = publicaciones de este tick. Devuelve GA_OK o GA_ERR_ARG (no iniciado) / GA_ERR_FULL (sin hueco).

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_Watched`

```c
uint32_t GA_HOST_Watched(void);
```

Public operation `Watched`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: vigilados registrados ahora

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_Errors`

```c
uint32_t GA_HOST_Errors(void);
```

Public operation `Errors`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: errores de stat/lectura acumulados

Source: `modules/gassets/src/gassets_host.h`.

##### `GA_HOST_GetError`

```c
const char * GA_HOST_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gassets/src/gassets_host.h`.

## `gbatch`

### Headers

- `modules/gbatch/src/gbatch.h`

#### Public types

- `GBABatch`
- `GBADrawable`
- `GBAResult`
- `GBAStats`

#### Public macros and constants

- `GBATCH_VERSION`
- `GBA_MAX_BATCHES`
- `GBA_MAX_DRAWABLES`
- `GBA_PLANES`

#### Functions

##### `GBA_Init`

```c
int GBA_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok; deja un frame abierto

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Shutdown`

```c
void GBA_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_BeginFrame`

```c
int GBA_BeginFrame(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: reset total; 0 ok

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Add`

```c
int GBA_Add(const GBADrawable *d);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `d` (`const GBADrawable *d`): Parameter `d`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id; -1 ARG/FULL/STATE

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Count`

```c
int GBA_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Build`

```c
int GBA_Build(const float planes[GBA_PLANES][4]);
```

Public operation `Build`; see the header contract for exact behavior.

**Args:**

- `planes` (`const float planes[GBA_PLANES][4]`): Parameter `planes`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Culling + sort + lotes sobre el frame abierto. Planes: 6 planos [a,b,c,d] con |n|=1 (camera::RLC_Frustum). 0 ok; sin lotes si error.

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_BatchCount`

```c
int GBA_BatchCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Salida del último Build (válida hasta el próximo BeginFrame)

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_GetBatch`

```c
int GBA_GetBatch(int i, GBABatch *out);
```

Gets the requested value or state.

**Args:**

- `i` (`int i`): Item index.
- `out` (`GBABatch *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok; -1 ARG

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Order`

```c
const uint32_t * GBA_Order(void);
```

Public operation `Order`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const uint32_t *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_Stats`

```c
const GBAStats * GBA_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GBAStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gbatch/src/gbatch.h`.

##### `GBA_GetError`

```c
const char * GBA_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gbatch/src/gbatch.h`.

## `gci`

No public C header is exposed by this module.

Public entry point: `modules/gci/verify.sh` (`--asan`, `--solo <module>`).

## `gconf`

### Headers

- `modules/gconf/src/gconf.h`

#### Public types

- `GCChangeFn`
- `GCConfig`
- `GCMode`
- `GCResult`
- `GCStats`
- `GCType`

#### Public macros and constants

- `GCONF_VERSION`
- `GC_MAX_NAME`
- `GC_MAX_STR`

#### Functions

##### `GC_Init`

```c
GCResult GC_Init(const GCConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GCConfig* cfg`): Configuration values.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_Shutdown`

```c
void GC_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gconf/src/gconf.h`.

##### `GC_Define`

```c
GCResult GC_Define(const char* name, GCType kind, double defNum, const char* defStr, double min, double max);
```

Public operation `Define`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `kind` (`GCType kind`): Mode, kind, or flags.
- `defNum` (`double defNum`): Parameter `defNum`; see the header contract.
- `defStr` (`const char* defStr`): Parameter `defStr`; see the header contract.
- `min` (`double min`): Parameter `min`; see the header contract.
- `max` (`double max`): Count, capacity, or limit.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Schema: declarar es CREAR. Sin declaración no hay lectura.

Source: `modules/gconf/src/gconf.h`.

##### `GC_Id`

```c
int GC_Id(const char* name);
```

Public operation `Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no declarado

Source: `modules/gconf/src/gconf.h`.

##### `GC_Name`

```c
const char* GC_Name(int id);
```

Public operation `Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gconf/src/gconf.h`.

##### `GC_Type`

```c
GCType GC_Type(int id);
```

Public operation `Type`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GCType`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_SetInt`

```c
GCResult GC_SetInt(int id, int64_t v);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `v` (`int64_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Autoridad de sesión (valida; aplica mode). Str copia hasta GC_MAX_STR.

Source: `modules/gconf/src/gconf.h`.

##### `GC_SetFloat`

```c
GCResult GC_SetFloat(int id, double v);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `v` (`double v`): Parameter `v`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_SetBool`

```c
GCResult GC_SetBool(int id, bool v);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `v` (`bool v`): Parameter `v`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_SetStr`

```c
GCResult GC_SetStr(int id, const char* v);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `v` (`const char* v`): Parameter `v`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_GetInt`

```c
int64_t GC_GetInt(int id, int64_t defecto);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `defecto` (`int64_t defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `int64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Lectura O(1) del valor VIGENTE (override si existe, si no default).

Source: `modules/gconf/src/gconf.h`.

##### `GC_GetFloat`

```c
double GC_GetFloat(int id, double defecto);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `defecto` (`double defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_GetBool`

```c
bool GC_GetBool(int id, bool defecto);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `defecto` (`bool defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gconf/src/gconf.h`.

##### `GC_GetStr`

```c
const char* GC_GetStr(int id, const char* defecto);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `defecto` (`const char* defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gconf/src/gconf.h`.

##### `GC_IsOverridden`

```c
bool GC_IsOverridden(int id);
```

Public operation `Is Overridden`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: ¿lo tocó el usuario/sesión?

Source: `modules/gconf/src/gconf.h`.

##### `GC_Reset`

```c
GCResult GC_Reset(int id);
```

Resets the requested state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: vuelve al default del schema

Source: `modules/gconf/src/gconf.h`.

##### `GC_ResetAll`

```c
void GC_ResetAll(void);
```

Resets the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gconf/src/gconf.h`.

##### `GC_OnChange`

```c
int GC_OnChange(const char* name, GCChangeFn fn, void* userData);
```

Public operation `On Change`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `fn` (`GCChangeFn fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Hot-reload: el juego decide CUÁNDO; los callbacks corren al aplicar.

Source: `modules/gconf/src/gconf.h`.

##### `GC_OffChange`

```c
GCResult GC_OffChange(int id);
```

Public operation `Off Change`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_ReloadTomlFile`

```c
GCResult GC_ReloadTomlFile(const char* path);
```

Public operation `Reload Toml File`; see the header contract for exact behavior.

**Args:**

- `path` (`const char* path`): File path or name.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: TOML (capa de adopción, 2026-12-15): parser base tomlc99 (MIT, vendor/). Mapea claves de primer nivel y "[seccion]" -> "seccion.clave"; tipos bool/int/double/string detectados automáticamente; toda validación pasa por GC_Set* (la base ajena jamás toca estado). El INI de ReloadText queda intacto: TOML es una capa AÑADIDA, no un reemplazo destructivo.

Source: `modules/gconf/src/gconf.h`.

##### `GC_ReloadText`

```c
GCResult GC_ReloadText(const char* text);
```

Public operation `Reload Text`; see the header contract for exact behavior.

**Args:**

- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: INI plano de la era: parser de una pasada, tolerante, con conteo. Líneas: "clave = valor". Comentarios '#' y ';'. Valor inválido o ajuste no declarado se SALTA con conteo (nunca aborta el archivo entero).

Source: `modules/gconf/src/gconf.h`.

##### `GC_DumpText`

```c
uint32_t GC_DumpText(char* buf, uint32_t cap);
```

Public operation `Dump Text`; see the header contract for exact behavior.

**Args:**

- `buf` (`char* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = no cabe

Source: `modules/gconf/src/gconf.h`.

##### `GC_DumpOverrides`

```c
uint32_t GC_DumpOverrides(uint8_t* buf, uint32_t cap);
```

Public operation `Dump Overrides`; see the header contract for exact behavior.

**Args:**

- `buf` (`uint8_t* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Overrides binarios compactos (solo lo no-default) para gsave (13).

Source: `modules/gconf/src/gconf.h`.

##### `GC_LoadOverrides`

```c
GCResult GC_LoadOverrides(const uint8_t* buf, uint32_t len);
```

Loads state from the supplied source.

**Args:**

- `buf` (`const uint8_t* buf`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gconf/src/gconf.h`.

##### `GC_GetStats`

```c
const GCStats* GC_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GCStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gconf/src/gconf.h`.

## `gconsole`

### Headers

- `modules/gconsole/src/gconsole.h`

#### Public types

- `GCConsole`
- `GCNChangeFn`
- `GCNCmd`
- `GCNCmdFn`
- `GCNCvar`
- `GCNStats`

#### Public macros and constants

- `GCN_F_CHEAT`
- `GCN_F_READONLY`
- `GCN_LOG_LINE`
- `GCN_LOG_LINES`
- `GCN_MAX_CMDS`
- `GCN_MAX_CVARS`
- `GCN_MAX_TOKENS`
- `GCN_NAME_MAX`

#### Functions

##### `GCN_Init`

```c
int GCN_Init(GCConsole* c);
```

Initializes the module or object.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: vida: 0 = ok | -1 = c NULL

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_CvarRegister`

```c
int GCN_CvarRegister(GCConsole* c, const char* name, const char* defecto, uint32_t flags);
```

Public operation `Cvar Register`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `defecto` (`const char* defecto`): Parameter `defecto`; see the header contract.
- `flags` (`uint32_t flags`): Mode, kind, or flags.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: registro: id >= 0 | -1 (duplicado, sin espacio, nombre inválido)

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_CmdRegister`

```c
int GCN_CmdRegister(GCConsole* c, const char* name, GCNCmdFn fn, void* userData);
```

Public operation `Cmd Register`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `fn` (`GCNCmdFn fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_Get`

```c
const char* GCN_Get(GCConsole* c, int id);
```

Gets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si id inválido

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_Set`

```c
int GCN_Set(GCConsole* c, int id, const char* value);
```

Sets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.
- `value` (`const char* value`): Parameter `value`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 | -1

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_GetInt`

```c
int64_t GCN_GetInt(GCConsole* c, int id, int64_t defecto);
```

Gets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.
- `defecto` (`int64_t defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `int64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_GetFloat`

```c
double GCN_GetFloat(GCConsole* c, int id, double defecto);
```

Gets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.
- `defecto` (`double defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_GetBool`

```c
bool GCN_GetBool(GCConsole* c, int id, bool defecto);
```

Gets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.
- `defecto` (`bool defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_IsModified`

```c
bool GCN_IsModified(GCConsole* c, int id);
```

Public operation `Is Modified`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_ClearModified`

```c
void GCN_ClearModified(GCConsole* c, int id);
```

Clears the requested state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_ModifiedCount`

```c
uint32_t GCN_ModifiedCount(GCConsole* c);
```

Returns the number of tracked items.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_OnChange`

```c
int GCN_OnChange(GCConsole* c, int id, GCNChangeFn fn, void* userData);
```

Public operation `On Change`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `id` (`int id`): Item identifier.
- `fn` (`GCNChangeFn fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_CvarId`

```c
int GCN_CvarId(GCConsole* c, const char* name);
```

Public operation `Cvar Id`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no existe

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_Execute`

```c
int GCN_Execute(GCConsole* c, const char* line);
```

Public operation `Execute`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `line` (`const char* line`): Parameter `line`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: despachador único: 0 = línea atendida | -1 = c/linea nula o vacía, o token[0] desconocido (causa SIEMPRE en el log)

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_LogLine`

```c
int GCN_LogLine(GCConsole* c, uint32_t i, char* out, uint32_t cap);
```

Public operation `Log Line`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `i` (`uint32_t i`): Item index.
- `out` (`char* out`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: log ring: len de la línea i (orden de llegada) | -1 si fuera de rango; out NULL cuenta la longitud sin copiar

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_Log`

```c
void GCN_Log(GCConsole* c, const char* text);
```

Public operation `Log`; see the header contract for exact behavior.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.
- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: prefixa y encola

Source: `modules/gconsole/src/gconsole.h`.

##### `GCN_GetStats`

```c
const GCNStats* GCN_GetStats(GCConsole* c);
```

Gets the requested value or state.

**Args:**

- `c` (`GCConsole* c`): Parameter `c`; see the header contract.

**Returns:**

- `const GCNStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gconsole/src/gconsole.h`.

## `gdraw`

### Headers

- `modules/gdraw/src/gdraw.h`

#### Public types

- `GDRPrim`
- `GDRResult`
- `GDRStats`
- `GDRType`

#### Public macros and constants

- `GDRAW_VERSION`
- `GDR_MAX_PRIMS`
- `GDR_MAX_SIDES`
- `GDR_MAX_TEXT`

#### Functions

##### `GDR_Init`

```c
int GDR_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Shutdown`

```c
void GDR_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_BeginFrame`

```c
int GDR_BeginFrame(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Line`

```c
int GDR_Line(float ax, float ay, float az, float bx, float by, float bz, int r, int g, int b);
```

Public operation `Line`; see the header contract for exact behavior.

**Args:**

- `ax` (`float ax`): Parameter `ax`; see the header contract.
- `ay` (`float ay`): Parameter `ay`; see the header contract.
- `az` (`float az`): Parameter `az`; see the header contract.
- `bx` (`float bx`): Parameter `bx`; see the header contract.
- `by` (`float by`): Parameter `by`; see the header contract.
- `bz` (`float bz`): Parameter `bz`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Encolado instantáneo (muere en BeginFrame): id de prim o error

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_AABB`

```c
int GDR_AABB(float minx, float miny, float minz, float maxx, float maxy, float maxz, int r, int g, int b);
```

Public operation `AABB`; see the header contract for exact behavior.

**Args:**

- `minx` (`float minx`): Parameter `minx`; see the header contract.
- `miny` (`float miny`): Parameter `miny`; see the header contract.
- `minz` (`float minz`): Parameter `minz`; see the header contract.
- `maxx` (`float maxx`): Parameter `maxx`; see the header contract.
- `maxy` (`float maxy`): Parameter `maxy`; see the header contract.
- `maxz` (`float maxz`): Parameter `maxz`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_OBB`

```c
int GDR_OBB(float x, float y, float z, float hx, float hy, float hz, const float axes[9], int r, int g, int b);
```

Public operation `OBB`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `hx` (`float hx`): Parameter `hx`; see the header contract.
- `hy` (`float hy`): Parameter `hy`; see the header contract.
- `hz` (`float hz`): Parameter `hz`; see the header contract.
- `axes` (`const float axes[9]`): Parameter `axes`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Sphere`

```c
int GDR_Sphere(float x, float y, float z, float radius, int segments, int r, int g, int b);
```

Public operation `Sphere`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `segments` (`int segments`): Parameter `segments`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Text`

```c
int GDR_Text(float x, float y, float z, const char *txt, int r, int g, int b);
```

Public operation `Text`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `txt` (`const char *txt`): Parameter `txt`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_LineP`

```c
int GDR_LineP(float ax, float ay, float az, float bx, float by, float bz, int r, int g, int b);
```

Public operation `Line P`; see the header contract for exact behavior.

**Args:**

- `ax` (`float ax`): Parameter `ax`; see the header contract.
- `ay` (`float ay`): Parameter `ay`; see the header contract.
- `az` (`float az`): Parameter `az`; see the header contract.
- `bx` (`float bx`): Parameter `bx`; see the header contract.
- `by` (`float by`): Parameter `by`; see the header contract.
- `bz` (`float bz`): Parameter `bz`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Techo: persistente vs instantáneo — mismas formas, sobreviven al BeginFrame; devuelven id estable (> 0) para GDR_Borra

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_AABBP`

```c
int GDR_AABBP(float minx, float miny, float minz, float maxx, float maxy, float maxz, int r, int g, int b);
```

Public operation `AABBP`; see the header contract for exact behavior.

**Args:**

- `minx` (`float minx`): Parameter `minx`; see the header contract.
- `miny` (`float miny`): Parameter `miny`; see the header contract.
- `minz` (`float minz`): Parameter `minz`; see the header contract.
- `maxx` (`float maxx`): Parameter `maxx`; see the header contract.
- `maxy` (`float maxy`): Parameter `maxy`; see the header contract.
- `maxz` (`float maxz`): Parameter `maxz`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_OBBP`

```c
int GDR_OBBP(float x, float y, float z, float hx, float hy, float hz, const float axes[9], int r, int g, int b);
```

Public operation `OBBP`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `hx` (`float hx`): Parameter `hx`; see the header contract.
- `hy` (`float hy`): Parameter `hy`; see the header contract.
- `hz` (`float hz`): Parameter `hz`; see the header contract.
- `axes` (`const float axes[9]`): Parameter `axes`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_SphereP`

```c
int GDR_SphereP(float x, float y, float z, float radius, int segments, int r, int g, int b);
```

Public operation `Sphere P`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `segments` (`int segments`): Parameter `segments`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_TextP`

```c
int GDR_TextP(float x, float y, float z, const char *txt, int r, int g, int b);
```

Public operation `Text P`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `txt` (`const char *txt`): Parameter `txt`; see the header contract.
- `r` (`int r`): Parameter `r`; see the header contract.
- `g` (`int g`): Parameter `g`; see the header contract.
- `b` (`int b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Remove`

```c
int GDR_Remove(uint32_t id);
```

Removes the requested item.

**Args:**

- `id` (`uint32_t id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok; -1 ARG si id no existe

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Count`

```c
int GDR_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: prims vivas: persistentes + instantáneas

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_GetPrim`

```c
int GDR_GetPrim(int i, GDRPrim *out);
```

Gets the requested value or state.

**Args:**

- `i` (`int i`): Item index.
- `out` (`GDRPrim *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_Stats`

```c
const GDRStats * GDR_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GDRStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gdraw/src/gdraw.h`.

##### `GDR_GetError`

```c
const char * GDR_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gdraw/src/gdraw.h`.

## `geditor`

### Headers

- `modules/geditor/src/ged.h`
- `modules/geditor/src/ged_brush.h`
- `modules/geditor/src/ged_dock.h`

#### Public types

- `GED_BPlane`
- `GED_BPlaneGhost`
- `GED_DockItem`
- `GED_DockItemGhost`
- `GED_Prop`
- `GED_Schema`
- `GED_SchemaGhost`
- `GED_Value`

#### Public macros and constants

- `GED_BRUSH_MAX_PLANES`
- `GED_BRUSH_VERSION`
- `GED_DOCK_MAX`
- `GED_DOCK_VERSION`
- `GED_MAX_COMPS_PER_ENT`
- `GED_MAX_DOCS`
- `GED_MAX_ENTITIES`
- `GED_MAX_NAME`
- `GED_MAX_OPS`
- `GED_MAX_PROPS`
- `GED_MAX_SCHEMAS`
- `GED_VERSION`

#### Functions

##### `GED_Init`

```c
void GED_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: GED_Init reinicia el documento ACTIVO (no toca los demás).

Source: `modules/geditor/src/ged.h`.

##### `GED_DocOpen`

```c
int GED_DocOpen(void);
```

Public operation `Doc Open`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: abre y activa: handle, o -1 si el pool está lleno

Source: `modules/geditor/src/ged.h`.

##### `GED_DocClose`

```c
bool GED_DocClose(int doc);
```

Public operation `Doc Close`; see the header contract for exact behavior.

**Args:**

- `doc` (`int doc`): Parameter `doc`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: libera la ranura (no el 0); activo→0 si era él

Source: `modules/geditor/src/ged.h`.

##### `GED_DocActivate`

```c
bool GED_DocActivate(int doc);
```

Public operation `Doc Activate`; see the header contract for exact behavior.

**Args:**

- `doc` (`int doc`): Parameter `doc`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: cambia el documento activo

Source: `modules/geditor/src/ged.h`.

##### `GED_DocActive`

```c
int GED_DocActive(void);
```

Public operation `Doc Active`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: handle del documento activo

Source: `modules/geditor/src/ged.h`.

##### `GED_DocCount`

```c
int GED_DocCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: documentos abiertos (>= 1)

Source: `modules/geditor/src/ged.h`.

##### `GED_RegisterSchema`

```c
int GED_RegisterSchema(const GED_Schema* s);
```

Public operation `Register Schema`; see the header contract for exact behavior.

**Args:**

- `s` (`const GED_Schema* s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1 si inválido/lleno

Source: `modules/geditor/src/ged.h`.

##### `GED_SchemaCount`

```c
int GED_SchemaCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged.h`.

##### `GED_SchemaOf`

```c
const GED_Schema* GED_SchemaOf(int schema_id);
```

Public operation `Schema Of`; see the header contract for exact behavior.

**Args:**

- `schema_id` (`int schema_id`): Item identifier.

**Returns:**

- `const GED_Schema*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/geditor/src/ged.h`.

##### `GED_AddEntity`

```c
int GED_AddEntity(const char* name);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1

Source: `modules/geditor/src/ged.h`.

##### `GED_RemoveEntity`

```c
bool GED_RemoveEntity(int ent);
```

Removes the requested item.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_RenameEntity`

```c
bool GED_RenameEntity(int ent, const char* name);
```

Public operation `Rename Entity`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_EntityCount`

```c
int GED_EntityCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged.h`.

##### `GED_EntityName`

```c
const char* GED_EntityName(int ent);
```

Public operation `Entity Name`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/geditor/src/ged.h`.

##### `GED_EntityAlive`

```c
bool GED_EntityAlive(int ent);
```

Public operation `Entity Alive`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_AddComp`

```c
int GED_AddComp(int ent, int schema_id);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 1 ok / 0 dup / -1 lleno

Source: `modules/geditor/src/ged.h`.

##### `GED_HasComp`

```c
bool GED_HasComp(int ent, int schema_id);
```

Public operation `Has Comp`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_CompAt`

```c
int GED_CompAt(int ent, int index);
```

Public operation `Comp At`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `index` (`int index`): Item index.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: i-ésimo schema_id o -1

Source: `modules/geditor/src/ged.h`.

##### `GED_SetParent`

```c
bool GED_SetParent(int ent, int parent);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `parent` (`int parent`): Parameter `parent`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: parent -1 = raíz

Source: `modules/geditor/src/ged.h`.

##### `GED_Parent`

```c
int GED_Parent(int ent);
```

Public operation `Parent`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si raíz o muerta

Source: `modules/geditor/src/ged.h`.

##### `GED_ChildCount`

```c
int GED_ChildCount(int parent);
```

Returns the number of tracked items.

**Args:**

- `parent` (`int parent`): Parameter `parent`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged.h`.

##### `GED_ChildAt`

```c
int GED_ChildAt(int parent, int index);
```

Public operation `Child At`; see the header contract for exact behavior.

**Args:**

- `parent` (`int parent`): Parameter `parent`; see the header contract.
- `index` (`int index`): Item index.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si fuera de rango

Source: `modules/geditor/src/ged.h`.

##### `GED_Depth`

```c
int GED_Depth(int ent);
```

Public operation `Depth`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: raíz = 0; -1 si muerta

Source: `modules/geditor/src/ged.h`.

##### `GED_TreeAt`

```c
int GED_TreeAt(int root, int index);
```

Public operation `Tree At`; see the header contract for exact behavior.

**Args:**

- `root` (`int root`): Parameter `root`; see the header contract.
- `index` (`int index`): Item index.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: preorden DFS del subárbol

Source: `modules/geditor/src/ged.h`.

##### `GED_SaveText`

```c
int GED_SaveText(char* out, int cap);
```

Saves state to the supplied destination.

**Args:**

- `out` (`char* out`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Formato texto "GEDSCENE 1": schemas + entidades + parent + comp + sval, Write/Parse SIMÉTRICOS (toda línea que Write emite, Parse la lee). Save devuelve bytes escritos (sin \0) o -1 si NO CABE (doc intacto). Load es ATÓMICO: ante cualquier error el documento queda como estaba; una carga exitosa REEMPLAZA todo (schemas incluidos) y limpia undo/redo. Cadenas entre comillas (nombres y STR); sin comil

Source: `modules/geditor/src/ged.h`.

##### `GED_LoadText`

```c
bool GED_LoadText(const char* text);
```

Loads state from the supplied source.

**Args:**

- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_SetInt`

```c
bool GED_SetInt(int ent, int schema_id, const char* prop, int v);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `v` (`int v`): Parameter `v`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Set valida: entidad viva, componente presente, propiedad existente y tipo coincidente (enum en rango, str copiado con truncamiento seguro). Empuja op de undo; si el TOPE de la pila es la MISMA propiedad, hace MERGE (top.new = v): el arrastre continuo es UNA operación.

Source: `modules/geditor/src/ged.h`.

##### `GED_SetFloat`

```c
bool GED_SetFloat(int ent, int schema_id, const char* prop, float v);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `v` (`float v`): Parameter `v`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_SetBool`

```c
bool GED_SetBool(int ent, int schema_id, const char* prop, bool v);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `v` (`bool v`): Parameter `v`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_SetEnum`

```c
bool GED_SetEnum(int ent, int schema_id, const char* prop, int index);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `index` (`int index`): Item index.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_SetStr`

```c
bool GED_SetStr(int ent, int schema_id, const char* prop, const char* v);
```

Sets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `v` (`const char* v`): Parameter `v`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_GetInt`

```c
bool GED_GetInt(int ent, int schema_id, const char* prop, int* out);
```

Gets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `out` (`int* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_GetFloat`

```c
bool GED_GetFloat(int ent, int schema_id, const char* prop, float* out);
```

Gets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `out` (`float* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_GetBool`

```c
bool GED_GetBool(int ent, int schema_id, const char* prop, bool* out);
```

Gets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_GetEnum`

```c
bool GED_GetEnum(int ent, int schema_id, const char* prop, int* out);
```

Gets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `out` (`int* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_GetStr`

```c
bool GED_GetStr(int ent, int schema_id, const char* prop, char* out, int cap);
```

Gets the requested value or state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `out` (`char* out`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_Select`

```c
void GED_Select(int ent);
```

Public operation `Select`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: -1 = nada

Source: `modules/geditor/src/ged.h`.

##### `GED_Selected`

```c
int GED_Selected(void);
```

Public operation `Selected`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged.h`.

##### `GED_Dirty`

```c
bool GED_Dirty(int ent);
```

Public operation `Dirty`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: GED_MarkDirty: para capas externas (dock de assets) que detectan cambios fuera de un Set (p. ej. recarga de un recurso); entidad muerta = no-op.

Source: `modules/geditor/src/ged.h`.

##### `GED_ClearDirty`

```c
void GED_ClearDirty(int ent);
```

Clears the requested state.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/geditor/src/ged.h`.

##### `GED_MarkDirty`

```c
void GED_MarkDirty(int ent);
```

Public operation `Mark Dirty`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/geditor/src/ged.h`.

##### `GED_DirtyCount`

```c
int GED_DirtyCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged.h`.

##### `GED_CanUndo`

```c
bool GED_CanUndo(void);
```

Public operation `Can Undo`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_CanRedo`

```c
bool GED_CanRedo(void);
```

Public operation `Can Redo`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_Undo`

```c
bool GED_Undo(void);
```

Public operation `Undo`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: restaura el valor previo de la última op

Source: `modules/geditor/src/ged.h`.

##### `GED_Redo`

```c
bool GED_Redo(void);
```

Public operation `Redo`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged.h`.

##### `GED_Ops`

```c
int GED_Ops(void);
```

Public operation `Ops`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: operaciones en la pila de undo

Source: `modules/geditor/src/ged.h`.

##### `GED_Undone`

```c
int GED_Undone(void);
```

Public operation `Undone`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: operaciones en la pila de redo

Source: `modules/geditor/src/ged.h`.

##### `GED_BrushClear`

```c
void GED_BrushClear(void);
```

Public operation `Brush Clear`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushPlaneN`

```c
bool GED_BrushPlaneN(float nx, float ny, float nz, float d);
```

Public operation `Brush Plane N`; see the header contract for exact behavior.

**Args:**

- `nx` (`float nx`): Parameter `nx`; see the header contract.
- `ny` (`float ny`): Parameter `ny`; see the header contract.
- `nz` (`float nz`): Parameter `nz`; see the header contract.
- `d` (`float d`): Parameter `d`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Plano directo (normal exterior, NO se normaliza: queda como venga).

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushPlane3p`

```c
bool GED_BrushPlane3p(const float p0[3], const float p1[3], const float p2[3]);
```

Public operation `Brush Plane3p`; see the header contract for exact behavior.

**Args:**

- `p0` (`const float p0[3]`): Parameter `p0`; see the header contract.
- `p1` (`const float p1[3]`): Parameter `p1`; see the header contract.
- `p2` (`const float p2[3]`): Parameter `p2`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Plano estilo .map: definido por 3 puntos; normal = cross(p1-p0, p2-p0) (el autor ordena la winding para que quede EXTERIOR), d = n·p0. Tres puntos colineales (normal nula) = rechazo.

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushPlanes`

```c
int GED_BrushPlanes(void);
```

Public operation `Brush Planes`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushPlaneAt`

```c
const GED_BPlane* GED_BrushPlaneAt(int index);
```

Public operation `Brush Plane At`; see the header contract for exact behavior.

**Args:**

- `index` (`int index`): Item index.

**Returns:**

- `const GED_BPlane*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: 0 si fuera de rango

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushAABB`

```c
bool GED_BrushAABB(float mn[3], float mx[3]);
```

Public operation `Brush AABB`; see the header contract for exact behavior.

**Args:**

- `mn` (`float mn[3]`): Parameter `mn`; see the header contract.
- `mx` (`float mx[3]`): Parameter `mx`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: AABB del brush: false si está vacío (0 planos o ningún vértice válido).

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushSave`

```c
int GED_BrushSave(char* out, int cap);
```

Public operation `Brush Save`; see the header contract for exact behavior.

**Args:**

- `out` (`char* out`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Serialización epair de texto: "BRUSH 1\np nx ny nz d\n..." (notación %g). Save devuelve bytes (sin \0) o -1 si NO cabe (brush intacto). Load es ATÓMICO: ante cualquier error el brush queda como estaba.

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_BrushLoad`

```c
bool GED_BrushLoad(const char* text);
```

Public operation `Brush Load`; see the header contract for exact behavior.

**Args:**

- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged_brush.h`.

##### `GED_DockReset`

```c
void GED_DockReset(void);
```

Public operation `Dock Reset`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Limpia TODOS los bindings (no toca el documento).

Source: `modules/geditor/src/ged_dock.h`.

##### `GED_DockBind`

```c
int GED_DockBind(int ent, int schema_id, const char* prop, const char* asset_name);
```

Public operation `Dock Bind`; see the header contract for exact behavior.

**Args:**

- `ent` (`int ent`): Parameter `ent`; see the header contract.
- `schema_id` (`int schema_id`): Item identifier.
- `prop` (`const char* prop`): Parameter `prop`; see the header contract.
- `asset_name` (`const char* asset_name`): Parameter `asset_name`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Enlaza (ent, schema, prop) con el asset de nombre asset_name. Valida: entidad viva, componente presente, propiedad STR existente y asset registrado en gassets. Re-bind del mismo objetivo ACTUALIZA el binding (mismo id, sin duplicado). Devuelve el id o -1.

Source: `modules/geditor/src/ged_dock.h`.

##### `GED_DockUnbind`

```c
bool GED_DockUnbind(int binding);
```

Public operation `Dock Unbind`; see the header contract for exact behavior.

**Args:**

- `binding` (`int binding`): Parameter `binding`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: ranura libre para reuso

Source: `modules/geditor/src/ged_dock.h`.

##### `GED_DockCount`

```c
int GED_DockCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: bindings vivos

Source: `modules/geditor/src/ged_dock.h`.

##### `GED_DockAt`

```c
bool GED_DockAt(int binding, GED_DockItem* out);
```

Public operation `Dock At`; see the header contract for exact behavior.

**Args:**

- `binding` (`int binding`): Parameter `binding`; see the header contract.
- `out` (`GED_DockItem* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/geditor/src/ged_dock.h`.

##### `GED_DockSync`

```c
int GED_DockSync(void);
```

Public operation `Dock Sync`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Recorre los bindings en orden de id: si GA_Version cambió desde la última vista, actualiza la versión, marca la entidad dirty (GED_MarkDirty) y cuenta. Devuelve el nº de cambios detectados. Bindings de entidades muertas o assets borrados se IGNORAN (sin crash).

Source: `modules/geditor/src/ged_dock.h`.

## `gevent`

### Headers

- `modules/gevent/src/gevent.h`

#### Public types

- `GEVCallback`
- `GEVConfig`
- `GEVEvent`
- `GEVResult`
- `GEVStats`
- `GEVTraffic`
- `GEVTriggerDef`

#### Public macros and constants

- `GEVENT_VERSION`
- `GEV_MAX_NAME`
- `GEV_TRAFFIC_MAX`

#### Functions

##### `GEV_Init`

```c
GEVResult GEV_Init(const GEVConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GEVConfig* cfg`): Configuration values.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Shutdown`

```c
void GEV_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_On`

```c
int GEV_On(const char* event, GEVCallback fn, void* userData, int priority);
```

Public operation `On`; see the header contract for exact behavior.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.
- `fn` (`GEVCallback fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_OnOnce`

```c
int GEV_OnOnce(const char* event, GEVCallback fn, void* userData, int priority);
```

Public operation `On Once`; see the header contract for exact behavior.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.
- `fn` (`GEVCallback fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_OnTag`

```c
int GEV_OnTag(const char* event, GEVCallback fn, void* userData, int priority, uint32_t tag, uint32_t mask);
```

Public operation `On Tag`; see the header contract for exact behavior.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.
- `fn` (`GEVCallback fn`): Parameter `fn`; see the header contract.
- `userData` (`void* userData`): Parameter `userData`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.
- `tag` (`uint32_t tag`): Name or tag.
- `mask` (`uint32_t mask`): Parameter `mask`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: F0: suscripción con filtro por tag: SOLO recibe eventos con (ev->tag & mask) == tag. mask == 0 = sin filtro (como GEV_On). Un evento filtrado NO cuenta como skip (docs/DESIGN-F0.md).

Source: `modules/gevent/src/gevent.h`.

##### `GEV_SetCooldown`

```c
GEVResult GEV_SetCooldown(int id, float ms);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `ms` (`float ms`): Parameter `ms`; see the header contract.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Off`

```c
GEVResult GEV_Off(int id);
```

Public operation `Off`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Find`

```c
int GEV_Find(const char* event);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: primer suscriptor activo del evento

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Emit`

```c
GEVResult GEV_Emit(const char* event, void* payload, uint32_t tag);
```

Public operation `Emit`; see the header contract for exact behavior.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.
- `payload` (`void* payload`): Parameter `payload`; see the header contract.
- `tag` (`uint32_t tag`): Name or tag.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_EmitNow`

```c
GEVResult GEV_EmitNow(const char* event, void* payload, uint32_t tag);
```

Public operation `Emit Now`; see the header contract for exact behavior.

**Args:**

- `event` (`const char* event`): Parameter `event`; see the header contract.
- `payload` (`void* payload`): Parameter `payload`; see the header contract.
- `tag` (`uint32_t tag`): Name or tag.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Pending`

```c
uint32_t GEV_Pending(void);
```

Public operation `Pending`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Trigger`

```c
int GEV_Trigger(const GEVTriggerDef* def);
```

Public operation `Trigger`; see the header contract for exact behavior.

**Args:**

- `def` (`const GEVTriggerDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1 (GEV_GetStats)

Source: `modules/gevent/src/gevent.h`.

##### `GEV_TriggerOff`

```c
GEVResult GEV_TriggerOff(int id);
```

Public operation `Trigger Off`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GEVResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_TriggerCount`

```c
uint32_t GEV_TriggerCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_Tick`

```c
void GEV_Tick(float deltaMs);
```

Advances the module by the supplied time step.

**Args:**

- `deltaMs` (`float deltaMs`): Time step or interval.

**Returns:**

- `void`: No return value.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_GetStats`

```c
const GEVStats* GEV_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GEVStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_TrafficCount`

```c
uint32_t GEV_TrafficCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gevent/src/gevent.h`.

##### `GEV_TrafficAt`

```c
const GEVTraffic* GEV_TrafficAt(uint32_t index);
```

Public operation `Traffic At`; see the header contract for exact behavior.

**Args:**

- `index` (`uint32_t index`): Item index.

**Returns:**

- `const GEVTraffic*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL fuera de rango

Source: `modules/gevent/src/gevent.h`.

## `ginput`

### Headers

- `modules/ginput/src/ginput.h`
- `modules/ginput/src/ginput_raylib.h`

#### Public types

- `GIConfig`
- `GICurve`
- `GIResult`
- `GIRumble`
- `GIStats`

#### Public macros and constants

- `GI2_KEYS`
- `GI2_PAD_AXES`
- `GI2_PAD_BUTTONS`
- `GINPUT_VERSION`
- `GIN_MAX_COMBO`
- `GIN_MAX_NAME`

#### Functions

##### `GI_Init`

```c
GIResult GI_Init(const GIConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GIConfig* cfg`): Configuration values.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Shutdown`

```c
void GI_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Update`

```c
void GI_Update(void);
```

Updates the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: UNA vez por frame: evalúa todas las acciones y congela el snapshot. Consultas O(1) las veces que haga falta hasta el siguiente Update.

Source: `modules/ginput/src/ginput.h`.

##### `GI_AddSource`

```c
int GI_AddSource(const char* name, uint32_t botones, uint32_t axes);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `name` (`const char* name`): Name or tag.
- `botones` (`uint32_t botones`): Parameter `botones`; see the header contract.
- `axes` (`uint32_t axes`): Parameter `axes`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ginput/src/ginput.h`.

##### `GI_FindSource`

```c
int GI_FindSource(const char* name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetButton`

```c
void GI_SetButton(int source, uint32_t boton, bool down);
```

Sets the requested value or state.

**Args:**

- `source` (`int source`): Parameter `source`; see the header contract.
- `boton` (`uint32_t boton`): Parameter `boton`; see the header contract.
- `down` (`bool down`): Parameter `down`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetAxis`

```c
void GI_SetAxis(int source, uint32_t axis, float value);
```

Sets the requested value or state.

**Args:**

- `source` (`int source`): Parameter `source`; see the header contract.
- `axis` (`uint32_t axis`): Parameter `axis`; see the header contract.
- `value` (`float value`): Parameter `value`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: crudo -1..1

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetDeadZone`

```c
GIResult GI_SetDeadZone(int source, uint32_t axis, float dz);
```

Sets the requested value or state.

**Args:**

- `source` (`int source`): Parameter `source`; see the header contract.
- `axis` (`uint32_t axis`): Parameter `axis`; see the header contract.
- `dz` (`float dz`): Parameter `dz`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Dead zone ESCALADA por eje de fuente (estilo SDL): fuera de la zona el valor reaparece suave. 0..0.9, defecto 0.12.

Source: `modules/ginput/src/ginput.h`.

##### `GI_AddAction`

```c
int GI_AddAction(const char* name);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ginput/src/ginput.h`.

##### `GI_FindAction`

```c
int GI_FindAction(const char* name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Bind`

```c
GIResult GI_Bind(int accion, int source, uint32_t control, bool isAxis);
```

Public operation `Bind`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `source` (`int source`): Parameter `source`; see the header contract.
- `control` (`uint32_t control`): Parameter `control`; see the header contract.
- `isAxis` (`bool isAxis`): Parameter `isAxis`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: control = índice de botón o de eje según esEje. Varios bindings por acción = OR (el procesado gana el valor máximo).

Source: `modules/ginput/src/ginput.h`.

##### `GI_UnbindAll`

```c
void GI_UnbindAll(int accion);
```

Public operation `Unbind All`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetCurve`

```c
GIResult GI_SetCurve(int accion, GICurve curve);
```

Sets the requested value or state.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `curve` (`GICurve curve`): Parameter `curve`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetSensitivity`

```c
GIResult GI_SetSensitivity(int accion, float s);
```

Sets the requested value or state.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `s` (`float s`): Parameter `s`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: defecto 1.0

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetInvert`

```c
GIResult GI_SetInvert(int accion, bool invertir);
```

Sets the requested value or state.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `invertir` (`bool invertir`): Parameter `invertir`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: ejes: valor = 1 - x

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetThreshold`

```c
GIResult GI_SetThreshold(int accion, float t);
```

Sets the requested value or state.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: defecto 0.5

Source: `modules/ginput/src/ginput.h`.

##### `GI_Down`

```c
bool GI_Down(const char* accion);
```

Public operation `Down`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Pressed`

```c
bool GI_Pressed(const char* accion);
```

Public operation `Pressed`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Released`

```c
bool GI_Released(const char* accion);
```

Public operation `Released`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Value`

```c
float GI_Value(const char* accion);
```

Public operation `Value`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: 0..1 procesado

Source: `modules/ginput/src/ginput.h`.

##### `GI_RawValue`

```c
float GI_RawValue(const char* accion);
```

Public operation `Raw Value`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: antes de curva/sensibilidad

Source: `modules/ginput/src/ginput.h`.

##### `GI_DownId`

```c
bool GI_DownId(int accion, bool* out);
```

Public operation `Down Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ValueId`

```c
void GI_ValueId(int accion, float* out);
```

Public operation `Value Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`float* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/ginput/src/ginput.h`.

##### `GI_PressedId`

```c
bool GI_PressedId(int accion, bool* out);
```

Public operation `Pressed Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ReleasedId`

```c
bool GI_ReleasedId(int accion, bool* out);
```

Public operation `Released Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SerializeBindings`

```c
uint32_t GI_SerializeBindings(uint8_t* buf, uint32_t cap);
```

Public operation `Serialize Bindings`; see the header contract for exact behavior.

**Args:**

- `buf` (`uint8_t* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Volta TODOS los bindings; devuelve bytes escritos (0 = no cabe).

Source: `modules/ginput/src/ginput.h`.

##### `GI_LoadBindings`

```c
GIResult GI_LoadBindings(const uint8_t* buf, uint32_t len);
```

Loads state from the supplied source.

**Args:**

- `buf` (`const uint8_t* buf`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Limpia los bindings actuales y aplica los del buffer. Acción o fuente ausente se salta (no aborta).

Source: `modules/ginput/src/ginput.h`.

##### `GI_GetStats`

```c
const GIStats* GI_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GIStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ConsumeId`

```c
GIResult GI_ConsumeId(int accion);
```

Public operation `Consume Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: La UI consume la acción POR EL RESTO DEL FRAME: Down/Pressed/Released pasan a false y Value a 0 en las consultas siguientes; RawValue y Consumed siguen honestos. El flag se limpia al INICIO del siguiente GI_Update. El ORDEN de llamadas del frame ES la prioridad.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Consume`

```c
GIResult GI_Consume(const char* accion);
```

Public operation `Consume`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ConsumedId`

```c
bool GI_ConsumedId(int accion, bool* out);
```

Public operation `Consumed Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Consumed`

```c
bool GI_Consumed(const char* accion);
```

Public operation `Consumed`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_SetRepeatId`

```c
GIResult GI_SetRepeatId(int accion, uint32_t delayTicks, uint32_t rateTicks);
```

Sets the requested value or state.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `delayTicks` (`uint32_t delayTicks`): Parameter `delayTicks`; see the header contract.
- `rateTicks` (`uint32_t rateTicks`): Parameter `rateTicks`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: delay=rate=0 desactiva (defecto). rate==0 con delay>0 = GIN_ERR_ARG.

Source: `modules/ginput/src/ginput.h`.

##### `GI_RepeatedId`

```c
bool GI_RepeatedId(int accion, bool* out);
```

Public operation `Repeated Id`; see the header contract for exact behavior.

**Args:**

- `accion` (`int accion`): Parameter `accion`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_Repeated`

```c
bool GI_Repeated(const char* accion);
```

Public operation `Repeated`; see the header contract for exact behavior.

**Args:**

- `accion` (`const char* accion`): Parameter `accion`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ComboAdd`

```c
int GI_ComboAdd(const int* acciones, uint32_t n, uint32_t windowTicks);
```

Public operation `Combo Add`; see the header contract for exact behavior.

**Args:**

- `acciones` (`const int* acciones`): Parameter `acciones`; see the header contract.
- `n` (`uint32_t n`): Count, capacity, or limit.
- `windowTicks` (`uint32_t windowTicks`): Parameter `windowTicks`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: acciones[] = ids de GI_AddAction; n en 1..GIN_MAX_COMBO; ventana>=1. Devuelve el id del combo o -1 (argumento inválido / pool lleno).

Source: `modules/ginput/src/ginput.h`.

##### `GI_ComboFiredId`

```c
bool GI_ComboFiredId(int combo, bool* out);
```

Public operation `Combo Fired Id`; see the header contract for exact behavior.

**Args:**

- `combo` (`int combo`): Parameter `combo`; see the header contract.
- `out` (`bool* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/ginput/src/ginput.h`.

##### `GI_ComboFired`

```c
bool GI_ComboFired(int combo);
```

Public operation `Combo Fired`; see the header contract for exact behavior.

**Args:**

- `combo` (`int combo`): Parameter `combo`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: combo inválido → false

Source: `modules/ginput/src/ginput.h`.

##### `GI_Rumble`

```c
GIResult GI_Rumble(int source, uint32_t ms, uint16_t strong, uint16_t weak);
```

Public operation `Rumble`; see the header contract for exact behavior.

**Args:**

- `source` (`int source`): Parameter `source`; see the header contract.
- `ms` (`uint32_t ms`): Parameter `ms`; see the header contract.
- `strong` (`uint16_t strong`): Parameter `strong`; see the header contract.
- `weak` (`uint16_t weak`): Parameter `weak`; see the header contract.

**Returns:**

- `GIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Encola un pulso para la fuente. Llena → GIN_ERR_FULL.

Source: `modules/ginput/src/ginput.h`.

##### `GI_RumblePop`

```c
bool GI_RumblePop(int source, GIRumble* out);
```

Public operation `Rumble Pop`; see the header contract for exact behavior.

**Args:**

- `source` (`int source`): Parameter `source`; see the header contract.
- `out` (`GIRumble* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Saca el comando MÁS ANTIGUO de ESA fuente (FIFO global, drenaje selectivo). false si no hay: *out queda a cero.

Source: `modules/ginput/src/ginput.h`.

## `gjob`

### Headers

- `modules/gjob/src/gjob.h`

#### Public types

- `GJConfig`
- `GJJob`
- `GJReduceFn`
- `GJResult`
- `GJStats`
- `GJWorkFn`

#### Public macros and constants

- `GJOB_VERSION`

#### Functions

##### `GJ_Init`

```c
int GJ_Init(const GJConfig *cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GJConfig *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok; -1 = ya iniciado / cfg nula

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Shutdown`

```c
void GJ_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Define`

```c
int GJ_Define(const GJJob *job);
```

Public operation `Define`; see the header contract for exact behavior.

**Args:**

- `job` (`const GJJob *job`): Parameter `job`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Definición (fase de setup; padres ANTES que hijos). Devuelve id >= 0 o error <0.

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Count`

```c
int GJ_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Find`

```c
int GJ_Find(const char *name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no está; O(trabajos) solo en setup

Source: `modules/gjob/src/gjob.h`.

##### `GJ_FrameBegin`

```c
void GJ_FrameBegin(void);
```

Public operation `Frame Begin`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Por frame

Source: `modules/gjob/src/gjob.h`.

##### `GJ_RunAll`

```c
int GJ_RunAll(void *ctx);
```

Public operation `Run All`; see the header contract for exact behavior.

**Args:**

- `ctx` (`void *ctx`): Parameter `ctx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: ejecuta en orden fijo con presupuesto; 0 ok

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Reduce`

```c
int GJ_Reduce(GJReduceFn reduce, void *reduceUser, void *ctx);
```

Public operation `Reduce`; see the header contract for exact behavior.

**Args:**

- `reduce` (`GJReduceFn reduce`): Parameter `reduce`; see the header contract.
- `reduceUser` (`void *reduceUser`): Parameter `reduceUser`; see the header contract.
- `ctx` (`void *ctx`): Parameter `ctx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Stats`

```c
const GJStats * GJ_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GJStats *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: reduce(partial_i, reduceUser) se llama por cada trabajo EJECUTADO, en orden de declaración; partial_i es lo que work dejó en su salida. ctx: puntero de contexto compartido; NULL permitido.

Source: `modules/gjob/src/gjob.h`.

##### `GJ_Output`

```c
int GJ_Output(int id, void **out);
```

Public operation `Output`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `out` (`void **out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: lo que work escribió en *out esta frame

Source: `modules/gjob/src/gjob.h`.

##### `GJ_DeferredCount`

```c
uint64_t GJ_DeferredCount(int id);
```

Returns the number of tracked items.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `uint64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: aplazamientos acumulados del trabajo

Source: `modules/gjob/src/gjob.h`.

##### `GJ_GetError`

```c
const char * GJ_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gjob/src/gjob.h`.

## `glight`

### Headers

- `modules/glight/src/glight.h`

#### Public types

- `GLLight`
- `GLLightType`
- `GLTResult`
- `GLTStats`

#### Public macros and constants

- `GLIGHT_VERSION`
- `GLT_MAX_LIGHTS`

#### Functions

##### `GLT_Init`

```c
int GLT_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok

Source: `modules/glight/src/glight.h`.

##### `GLT_Shutdown`

```c
void GLT_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/glight/src/glight.h`.

##### `GLT_Add`

```c
int GLT_Add(const GLLight *l);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `l` (`const GLLight *l`): Parameter `l`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: índice 0..7; -1 lleno/ARG

Source: `modules/glight/src/glight.h`.

##### `GLT_Count`

```c
int GLT_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/glight/src/glight.h`.

##### `GLT_Get`

```c
const GLLight * GLT_Get(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const GLLight *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si id malo

Source: `modules/glight/src/glight.h`.

##### `GLT_Set`

```c
int GLT_Set(int id, const GLLight *l);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `l` (`const GLLight *l`): Parameter `l`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: edición en vivo validada

Source: `modules/glight/src/glight.h`.

##### `GLT_Remove`

```c
void GLT_Remove(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/glight/src/glight.h`.

##### `GLT_Eval`

```c
float GLT_Eval(int id, float x, float y, float z);
```

Public operation `Eval`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Contribución pura: irradiancia (lux) de la luz id en el punto. 0 si el id es malo (documentado) o el punto está fuera del radio.

Source: `modules/glight/src/glight.h`.

##### `GLT_EvalAll`

```c
int GLT_EvalAll(float x, float y, float z, float *out, int cap);
```

Public operation `Eval All`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `out` (`float *out`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Contribución de TODAS las luces activas en orden de índice. Escribe min(count, cap) y devuelve cuántas escribió.

Source: `modules/glight/src/glight.h`.

##### `GLT_Stats`

```c
const GLTStats * GLT_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GLTStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/glight/src/glight.h`.

##### `GLT_GetError`

```c
const char * GLT_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/glight/src/glight.h`.

## `gloc`

### Headers

- `modules/gloc/src/gloc.h`

#### Public types

- `GLCConfig`
- `GLCStats`
- `GLCWorld`

#### Functions

##### `GLC_New`

```c
GLCWorld* GLC_New(const GLCConfig* cfg);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GLCConfig* cfg`): Configuration values.

**Returns:**

- `GLCWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_Free`

```c
void GLC_Free(GLCWorld* w);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_LoadLanguage`

```c
int GLC_LoadLanguage(GLCWorld* w, const char* name, const char* buffer);
```

Loads state from the supplied source.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `buffer` (`const char* buffer`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Carga o RECARGA un idioma desde un buffer de texto. Si el idioma ya existe, sus valores se sustituyen in situ (misma tabla de ids): eso ES la recarga en caliente. Devuelve entradas cargadas o -1 si no cabe.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_UnloadLanguage`

```c
bool GLC_UnloadLanguage(GLCWorld* w, const char* name);
```

Public operation `Unload Language`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_HasLanguage`

```c
bool GLC_HasLanguage(GLCWorld* w, const char* name);
```

Public operation `Has Language`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_SetLanguage`

```c
bool GLC_SetLanguage(GLCWorld* w, const char* name);
```

Sets the requested value or state.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Idioma activo y idioma de reserva (fallback). Por defecto: el primero cargado. La cadena de consulta es: activo -> fallback -> la clave misma.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_SetFallbackLanguage`

```c
bool GLC_SetFallbackLanguage(GLCWorld* w, const char* name);
```

Sets the requested value or state.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_Language`

```c
const char* GLC_Language(GLCWorld* w);
```

Public operation `Language`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_FallbackLanguage`

```c
const char* GLC_FallbackLanguage(GLCWorld* w);
```

Public operation `Fallback Language`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_Text`

```c
const char* GLC_Text(GLCWorld* w, const char* key);
```

Public operation `Text`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_TextOf`

```c
const char* GLC_TextOf(GLCWorld* w, const char* lang, const char* key);
```

Public operation `Text Of`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `lang` (`const char* lang`): Parameter `lang`; see the header contract.
- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_Format`

```c
int GLC_Format(GLCWorld* w, const char* key, char* out, uint32_t cap, const char* const* args, int nargs);
```

Public operation `Format`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `key` (`const char* key`): Parameter `key`; see the header contract.
- `out` (`char* out`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.
- `args` (`const char* const* args`): Parameter `args`; see the header contract.
- `nargs` (`int nargs`): Parameter `nargs`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Formato con argumentos posicionales (v0.2): toma el texto de la clave (idioma activo con fallback) y sustituye cada token {n} (n = 0..9) por args[n], escribiendo en el buffer DEL HOST (sin malloc, sin estado). Determinista: un solo pase de izquierda a derecha. Un token sin argumento ({9} con 3 args) se deja INTACTO; "{0}" literal se escapa con "{{0}}". Devuelve la longitud escrita (sin NUL) o -1 s

Source: `modules/gloc/src/gloc.h`.

##### `GLC_Intern`

```c
uint32_t GLC_Intern(GLCWorld* w, const char* key);
```

Public operation `Intern`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Id estable de una clave (la interna si no existía). Válido entre recargas: el texto se vuelve a pedir por id cada frame.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_TextById`

```c
const char* GLC_TextById(GLCWorld* w, uint32_t id);
```

Public operation `Text By Id`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `id` (`uint32_t id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si no existe

Source: `modules/gloc/src/gloc.h`.

##### `GLC_KeyById`

```c
const char* GLC_KeyById(GLCWorld* w, uint32_t id);
```

Public operation `Key By Id`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `id` (`uint32_t id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_FormatById`

```c
int GLC_FormatById(GLCWorld* w, uint32_t id, char* out, uint32_t cap, const char* const* args, int nargs);
```

Public operation `Format By Id`; see the header contract for exact behavior.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `id` (`uint32_t id`): Item identifier.
- `out` (`char* out`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.
- `args` (`const char* const* args`): Parameter `args`; see the header contract.
- `nargs` (`int nargs`): Parameter `nargs`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Formato por ID (v0.3): igual que GLC_Format pero resolviendo el texto por id internado (salta la búsqueda de clave en hot loops). Mismas reglas de formato, retorno y truncado. -1 si id inexistente.

Source: `modules/gloc/src/gloc.h`.

##### `GLC_GetStats`

```c
void GLC_GetStats(GLCWorld* w, GLCStats* out);
```

Gets the requested value or state.

**Args:**

- `w` (`GLCWorld* w`): Parameter `w`; see the header contract.
- `out` (`GLCStats* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/gloc/src/gloc.h`.

## `gmat`

### Headers

- `modules/gmat/src/gmat.h`

#### Public types

- `GMatClass`
- `GMatDef`
- `GMatInst`
- `GMatKeyMode`
- `GMatResult`
- `GMatShading`
- `GMatState`
- `GMatStats`
- `GMatSystem`
- `GMatUType`
- `GMatUniformDesc`

#### Public macros and constants

- `GMAT_BLOCK`
- `GMAT_MAX_NAME`
- `GMAT_VERSION`

#### Functions

##### `GMAT_Init`

```c
GMatResult GMAT_Init(GMatSystem* s, GMatDef* mat_storage, int max_mats, char* name_storage, size_t name_cap, int* next_storage);
```

Initializes the module or object.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `mat_storage` (`GMatDef* mat_storage`): Parameter `mat_storage`; see the header contract.
- `max_mats` (`int max_mats`): Parameter `max_mats`; see the header contract.
- `name_storage` (`char* name_storage`): Parameter `name_storage`; see the header contract.
- `name_cap` (`size_t name_cap`): Parameter `name_cap`; see the header contract.
- `next_storage` (`int* next_storage`): Parameter `next_storage`; see the header contract.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: El host posee el sistema y los storages (cero malloc). next_storage: v0.2, un int por material (cadena next_pass).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Register`

```c
GMatResult GMAT_Register(GMatSystem* s, const GMatDef* def, int* out_id);
```

Public operation `Register`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `def` (`const GMatDef* def`): Parameter `def`; see the header contract.
- `out_id` (`int* out_id`): Output parameter.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: El id 0 es el material por defecto "default" (registrado en Init).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Find`

```c
int GMAT_Find(const GMatSystem* s, const char* name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no existe (el llamante usa entonces GMAT_DefaultId(s)).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_DefaultId`

```c
int GMAT_DefaultId(const GMatSystem* s);
```

Public operation `Default Id`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Get`

```c
const GMatDef* GMAT_Get(const GMatSystem* s, int id);
```

Gets the requested value or state.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `id` (`int id`): Item identifier.

**Returns:**

- `const GMatDef*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_QueueInit`

```c
GMatResult GMAT_QueueInit(GMatSystem* s, uint64_t* key_storage, uint16_t* idx_storage, uint64_t* tmp_key, uint16_t* tmp_idx, int max_items);
```

Public operation `Queue Init`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `key_storage` (`uint64_t* key_storage`): Parameter `key_storage`; see the header contract.
- `idx_storage` (`uint16_t* idx_storage`): Parameter `idx_storage`; see the header contract.
- `tmp_key` (`uint64_t* tmp_key`): Parameter `tmp_key`; see the header contract.
- `tmp_idx` (`uint16_t* tmp_idx`): Parameter `tmp_idx`; see the header contract.
- `max_items` (`int max_items`): Parameter `max_items`; see the header contract.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Submit`

```c
GMatResult GMAT_Submit(GMatSystem* s, int mat_id, float depth, GMatKeyMode mode, uint32_t seq);
```

Public operation `Submit`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `mat_id` (`int mat_id`): Item identifier.
- `depth` (`float depth`): Parameter `depth`; see the header contract.
- `mode` (`GMatKeyMode mode`): Mode, kind, or flags.
- `seq` (`uint32_t seq`): Parameter `seq`; see the header contract.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: depth ∈ [0,1] normalizado (0 = cerca). seq = orden de envío.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Sort`

```c
void GMAT_Sort(GMatSystem* s);
```

Public operation `Sort`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Radix estable de 4 pasadas de 16 bits (sin alloc).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Walk`

```c
int GMAT_Walk(GMatSystem* s);
```

Public operation `Walk`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: "Dibujo" simulado: recorre la cola ordenada y cuenta cambios de estado REALES (transiciones del hash de estado). Devuelve draws.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_QueueCount`

```c
int GMAT_QueueCount(const GMatSystem* s);
```

Returns the number of tracked items.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_QueueKey`

```c
uint64_t GMAT_QueueKey(const GMatSystem* s, int i);
```

Public operation `Queue Key`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `i` (`int i`): Item index.

**Returns:**

- `uint64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_QueueMat`

```c
int GMAT_QueueMat(const GMatSystem* s, int i);
```

Public operation `Queue Mat`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `i` (`int i`): Item index.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id del material en i

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_StateHash`

```c
uint32_t GMAT_StateHash(const GMatState* st);
```

Public operation `State Hash`; see the header contract for exact behavior.

**Args:**

- `st` (`const GMatState* st`): Parameter `st`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: hash del estado (cache de pipelines): dos materiales con igual estado NO cuentan como cambio en los stats.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_SetNextPass`

```c
GMatResult GMAT_SetNextPass(GMatSystem* s, int id, int next_id);
```

Sets the requested value or state.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `id` (`int id`): Item identifier.
- `next_id` (`int next_id`): Item identifier.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Encadena: tras dibujar `id`, Walk dibuja `next_id` INMEDIATAMENTE con el mismo sort (no ocupa hueco de cola; herede clave y profundidad). next_id = -1 desencadena. Valida: ids existentes, no auto-ciclo, y que la cadena resultante no cierre ciclo (check O(prof)).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_NextPass`

```c
int GMAT_NextPass(const GMatSystem* s, int id);
```

Public operation `Next Pass`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si ninguna

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_UniformDescs`

```c
int GMAT_UniformDescs(GMatShading sh, const GMatUniformDesc** out);
```

Public operation `Uniform Descs`; see the header contract for exact behavior.

**Args:**

- `sh` (`GMatShading sh`): Parameter `sh`; see the header contract.
- `out` (`const GMatUniformDesc** out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Tabla canónica de uniformes POR MODELO (dato estático, no código): devuelve el nº de uniformes y copia el puntero a la tabla.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_PipelineHash`

```c
uint32_t GMAT_PipelineHash(const GMatDef* d);
```

Public operation `Pipeline Hash`; see the header contract for exact behavior.

**Args:**

- `d` (`const GMatDef* d`): Parameter `d`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Hash de pipeline: estado de pasada + modelo de shading (dos materiales con igual raster-state pero distinto shading SON cambio de pipeline).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_SetUniform`

```c
GMatResult GMAT_SetUniform(GMatSystem* s, int mat_id, const char* name, const float* v, int n);
```

Sets the requested value or state.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `mat_id` (`int mat_id`): Item identifier.
- `name` (`const char* name`): Name or tag.
- `v` (`const float* v`): Parameter `v`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Escribe/lee un uniforme del bloque del material por NOMBRE canónico. n debe ser exactamente el nº de floats del tipo; si no, GMAT_ERR_ARG sin escribir. Los defaults se escriben en Register.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_GetUniform`

```c
GMatResult GMAT_GetUniform(const GMatSystem* s, int mat_id, const char* name, float* out, int n);
```

Gets the requested value or state.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `mat_id` (`int mat_id`): Item identifier.
- `name` (`const char* name`): Name or tag.
- `out` (`float* out`): Output or data buffer.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstInit`

```c
GMatResult GMAT_InstInit(GMatSystem* s, GMatInst* storage, int max_insts);
```

Public operation `Inst Init`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `storage` (`GMatInst* storage`): Parameter `storage`; see the header contract.
- `max_insts` (`int max_insts`): Parameter `max_insts`; see the header contract.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Storage de instancias del host (cero malloc tras Init).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstCreate`

```c
GMatResult GMAT_InstCreate(GMatSystem* s, int base_id, int* out_iid);
```

Public operation `Inst Create`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `base_id` (`int base_id`): Item identifier.
- `out_iid` (`int* out_iid`): Output parameter.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Crea una instancia: hereda el bloque COMPLETO del base, mask 0.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstSet`

```c
GMatResult GMAT_InstSet(GMatSystem* s, int iid, const char* name, const float* v, int n);
```

Public operation `Inst Set`; see the header contract for exact behavior.

**Args:**

- `s` (`GMatSystem* s`): Parameter `s`; see the header contract.
- `iid` (`int iid`): Item identifier.
- `name` (`const char* name`): Name or tag.
- `v` (`const float* v`): Parameter `v`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Override por nombre canónico del shading del BASE; marca los bits del mask de los slots escritos.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstResolve`

```c
GMatResult GMAT_InstResolve(const GMatSystem* s, int iid, float out[16]);
```

Public operation `Inst Resolve`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `iid` (`int iid`): Item identifier.
- `out` (`float out[16]`): Output or data buffer.

**Returns:**

- `GMatResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Bloque efectivo de la instancia (ya materializado en create/set).

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstBase`

```c
int GMAT_InstBase(const GMatSystem* s, int iid);
```

Public operation `Inst Base`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.
- `iid` (`int iid`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_InstCount`

```c
int GMAT_InstCount(const GMatSystem* s);
```

Returns the number of tracked items.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmat/src/gmat.h`.

##### `GMAT_Stats`

```c
const GMatStats* GMAT_Stats(const GMatSystem* s);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- `s` (`const GMatSystem* s`): Parameter `s`; see the header contract.

**Returns:**

- `const GMatStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmat/src/gmat.h`.

## `gmath`

### Headers

- `modules/gmath/src/gmath.h`

#### Public types

- `GM_AABB`
- `GM_Mat4`
- `GM_OBB`
- `GM_Plane`
- `GM_Quat`
- `GM_Ray`
- `GM_Sphere`
- `GM_Vec2`
- `GM_Vec3`
- `GM_Vec4`
- `gm_disabled_t_`

#### Public macros and constants

- `GM_DISABLED_BODY`

#### Functions

##### `GM_Vec2Add`

```c
GM_Vec2 GM_Vec2Add(GM_Vec2 a, GM_Vec2 b);
```

Public operation `Vec2 Add`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec2 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- vec2 ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Sub`

```c
GM_Vec2 GM_Vec2Sub(GM_Vec2 a, GM_Vec2 b);
```

Public operation `Vec2 Sub`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec2 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Scale`

```c
GM_Vec2 GM_Vec2Scale(GM_Vec2 a, float s);
```

Public operation `Vec2 Scale`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `s` (`float s`): Parameter `s`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Dot`

```c
float GM_Vec2Dot(GM_Vec2 a, GM_Vec2 b);
```

Public operation `Vec2 Dot`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec2 b`): Parameter `b`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2LenSq`

```c
float GM_Vec2LenSq(GM_Vec2 a);
```

Public operation `Vec2 Len Sq`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Len`

```c
float GM_Vec2Len(GM_Vec2 a);
```

Public operation `Vec2 Len`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Norm`

```c
GM_Vec2 GM_Vec2Norm(GM_Vec2 a, bool* ok);
```

Public operation `Vec2 Norm`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `ok` (`bool* ok`): Parameter `ok`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: cero => ok=false, (0,0)

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Lerp`

```c
GM_Vec2 GM_Vec2Lerp(GM_Vec2 a, GM_Vec2 b, float t);
```

Public operation `Vec2 Lerp`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec2 b`): Parameter `b`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec2Perp`

```c
GM_Vec2 GM_Vec2Perp(GM_Vec2 a);
```

Public operation `Vec2 Perp`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec2 a`): Parameter `a`; see the header contract.

**Returns:**

- `GM_Vec2`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: rotado +90°: (-y, x)

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Add`

```c
GM_Vec3 GM_Vec3Add(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Add`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- vec3 ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Sub`

```c
GM_Vec3 GM_Vec3Sub(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Sub`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Scale`

```c
GM_Vec3 GM_Vec3Scale(GM_Vec3 a, float s);
```

Public operation `Vec3 Scale`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `s` (`float s`): Parameter `s`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Mul`

```c
GM_Vec3 GM_Vec3Mul(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Mul`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: componente a componente

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Dot`

```c
float GM_Vec3Dot(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Dot`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Cross`

```c
GM_Vec3 GM_Vec3Cross(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Cross`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3LenSq`

```c
float GM_Vec3LenSq(GM_Vec3 a);
```

Public operation `Vec3 Len Sq`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Len`

```c
float GM_Vec3Len(GM_Vec3 a);
```

Public operation `Vec3 Len`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Norm`

```c
GM_Vec3 GM_Vec3Norm(GM_Vec3 v, bool* ok);
```

Public operation `Vec3 Norm`; see the header contract for exact behavior.

**Args:**

- `v` (`GM_Vec3 v`): Parameter `v`; see the header contract.
- `ok` (`bool* ok`): Parameter `ok`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: cero => ok=false, (0,0,0)

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Lerp`

```c
GM_Vec3 GM_Vec3Lerp(GM_Vec3 a, GM_Vec3 b, float t);
```

Public operation `Vec3 Lerp`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Min`

```c
GM_Vec3 GM_Vec3Min(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Min`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec3Max`

```c
GM_Vec3 GM_Vec3Max(GM_Vec3 a, GM_Vec3 b);
```

Public operation `Vec3 Max`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec4Add`

```c
GM_Vec4 GM_Vec4Add(GM_Vec4 a, GM_Vec4 b);
```

Public operation `Vec4 Add`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec4 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec4 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec4`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- vec4 ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec4Sub`

```c
GM_Vec4 GM_Vec4Sub(GM_Vec4 a, GM_Vec4 b);
```

Public operation `Vec4 Sub`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec4 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec4 b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec4Scale`

```c
GM_Vec4 GM_Vec4Scale(GM_Vec4 a, float s);
```

Public operation `Vec4 Scale`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec4 a`): Parameter `a`; see the header contract.
- `s` (`float s`): Parameter `s`; see the header contract.

**Returns:**

- `GM_Vec4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Vec4Dot`

```c
float GM_Vec4Dot(GM_Vec4 a, GM_Vec4 b);
```

Public operation `Vec4 Dot`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec4 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec4 b`): Parameter `b`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Identity`

```c
GM_Mat4 GM_Mat4Identity(void);
```

Public operation `Mat4 Identity`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- mat4 (column-major, v' = M·v) ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Mul`

```c
GM_Mat4 GM_Mat4Mul(const GM_Mat4* a, const GM_Mat4* b);
```

Public operation `Mat4 Mul`; see the header contract for exact behavior.

**Args:**

- `a` (`const GM_Mat4* a`): Parameter `a`; see the header contract.
- `b` (`const GM_Mat4* b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: a·b: b actúa primero

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Translate`

```c
GM_Mat4 GM_Mat4Translate(GM_Vec3 t);
```

Public operation `Mat4 Translate`; see the header contract for exact behavior.

**Args:**

- `t` (`GM_Vec3 t`): Parameter `t`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Scale`

```c
GM_Mat4 GM_Mat4Scale(GM_Vec3 s);
```

Public operation `Mat4 Scale`; see the header contract for exact behavior.

**Args:**

- `s` (`GM_Vec3 s`): Parameter `s`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4RotX`

```c
GM_Mat4 GM_Mat4RotX(float rad);
```

Public operation `Mat4 Rot X`; see the header contract for exact behavior.

**Args:**

- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4RotY`

```c
GM_Mat4 GM_Mat4RotY(float rad);
```

Public operation `Mat4 Rot Y`; see the header contract for exact behavior.

**Args:**

- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4RotZ`

```c
GM_Mat4 GM_Mat4RotZ(float rad);
```

Public operation `Mat4 Rot Z`; see the header contract for exact behavior.

**Args:**

- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4RotQuat`

```c
GM_Mat4 GM_Mat4RotQuat(const GM_Quat* q);
```

Public operation `Mat4 Rot Quat`; see the header contract for exact behavior.

**Args:**

- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Persp`

```c
GM_Mat4 GM_Mat4Persp(float fovYRad, float aspect, float zn, float zf);
```

Public operation `Mat4 Persp`; see the header contract for exact behavior.

**Args:**

- `fovYRad` (`float fovYRad`): Parameter `fovYRad`; see the header contract.
- `aspect` (`float aspect`): Parameter `aspect`; see the header contract.
- `zn` (`float zn`): Parameter `zn`; see the header contract.
- `zf` (`float zf`): Parameter `zf`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Ortho`

```c
GM_Mat4 GM_Mat4Ortho(float l, float r, float b, float t, float zn, float zf);
```

Public operation `Mat4 Ortho`; see the header contract for exact behavior.

**Args:**

- `l` (`float l`): Parameter `l`; see the header contract.
- `r` (`float r`): Parameter `r`; see the header contract.
- `b` (`float b`): Parameter `b`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.
- `zn` (`float zn`): Parameter `zn`; see the header contract.
- `zf` (`float zf`): Parameter `zf`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4LookAt`

```c
GM_Mat4 GM_Mat4LookAt(GM_Vec3 eye, GM_Vec3 at, GM_Vec3 up);
```

Public operation `Mat4 Look At`; see the header contract for exact behavior.

**Args:**

- `eye` (`GM_Vec3 eye`): Parameter `eye`; see the header contract.
- `at` (`GM_Vec3 at`): Parameter `at`; see the header contract.
- `up` (`GM_Vec3 up`): Parameter `up`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4TransformPoint`

```c
GM_Vec3 GM_Mat4TransformPoint(const GM_Mat4* m, GM_Vec3 p);
```

Public operation `Mat4 Transform Point`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.
- `p` (`GM_Vec3 p`): Parameter `p`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: w=1, /w

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4TransformDir`

```c
GM_Vec3 GM_Mat4TransformDir(const GM_Mat4* m, GM_Vec3 d);
```

Public operation `Mat4 Transform Dir`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.
- `d` (`GM_Vec3 d`): Parameter `d`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: w=0

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4TransformVec4`

```c
GM_Vec4 GM_Mat4TransformVec4(const GM_Mat4* m, GM_Vec4 v);
```

Public operation `Mat4 Transform Vec4`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.
- `v` (`GM_Vec4 v`): Parameter `v`; see the header contract.

**Returns:**

- `GM_Vec4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Transpose`

```c
GM_Mat4 GM_Mat4Transpose(const GM_Mat4* m);
```

Public operation `Mat4 Transpose`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4Invert`

```c
bool GM_Mat4Invert(const GM_Mat4* m, GM_Mat4* out);
```

Public operation `Mat4 Invert`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: singular => false + Identity

Source: `modules/gmath/src/gmath.h`.

##### `GM_Mat4InvertRigid`

```c
bool GM_Mat4InvertRigid(const GM_Mat4* m, GM_Mat4* out);
```

Public operation `Mat4 Invert Rigid`; see the header contract for exact behavior.

**Args:**

- `m` (`const GM_Mat4* m`): Parameter `m`; see the header contract.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: rot+trans pura

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatIdentity`

```c
GM_Quat GM_QuatIdentity(void);
```

Public operation `Quat Identity`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GM_Quat`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- quat ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatFromAxisAngle`

```c
GM_Quat GM_QuatFromAxisAngle(GM_Vec3 axis, float rad);
```

Public operation `Quat From Axis Angle`; see the header contract for exact behavior.

**Args:**

- `axis` (`GM_Vec3 axis`): Parameter `axis`; see the header contract.
- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GM_Quat`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: axis unitario

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatMul`

```c
GM_Quat GM_QuatMul(const GM_Quat* a, const GM_Quat* b);
```

Public operation `Quat Mul`; see the header contract for exact behavior.

**Args:**

- `a` (`const GM_Quat* a`): Parameter `a`; see the header contract.
- `b` (`const GM_Quat* b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Quat`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: b actúa primero

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatConj`

```c
GM_Quat GM_QuatConj(const GM_Quat* q);
```

Public operation `Quat Conj`; see the header contract for exact behavior.

**Args:**

- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.

**Returns:**

- `GM_Quat`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatNorm`

```c
bool GM_QuatNorm(const GM_Quat* q, GM_Quat* out);
```

Public operation `Quat Norm`; see the header contract for exact behavior.

**Args:**

- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.
- `out` (`GM_Quat* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: cero => false + Identity

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatSlerp`

```c
bool GM_QuatSlerp(const GM_Quat* a, const GM_Quat* b, float t, GM_Quat* out);
```

Public operation `Quat Slerp`; see the header contract for exact behavior.

**Args:**

- `a` (`const GM_Quat* a`): Parameter `a`; see the header contract.
- `b` (`const GM_Quat* b`): Parameter `b`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.
- `out` (`GM_Quat* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatRotVec3`

```c
GM_Vec3 GM_QuatRotVec3(const GM_Quat* q, GM_Vec3 v);
```

Public operation `Quat Rot Vec3`; see the header contract for exact behavior.

**Args:**

- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.
- `v` (`GM_Vec3 v`): Parameter `v`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: rotación por quat

Source: `modules/gmath/src/gmath.h`.

##### `GM_QuatToMat4`

```c
GM_Mat4 GM_QuatToMat4(const GM_Quat* q);
```

Public operation `Quat To Mat4`; see the header contract for exact behavior.

**Args:**

- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.

**Returns:**

- `GM_Mat4`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBFromCenterExtents`

```c
GM_AABB GM_AABBFromCenterExtents(GM_Vec3 c, GM_Vec3 he);
```

Public operation `AABBFrom Center Extents`; see the header contract for exact behavior.

**Args:**

- `c` (`GM_Vec3 c`): Parameter `c`; see the header contract.
- `he` (`GM_Vec3 he`): Parameter `he`; see the header contract.

**Returns:**

- `GM_AABB`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- AABB ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBCenter`

```c
GM_Vec3 GM_AABBCenter(const GM_AABB* b);
```

Public operation `AABBCenter`; see the header contract for exact behavior.

**Args:**

- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBExtents`

```c
GM_Vec3 GM_AABBExtents(const GM_AABB* b);
```

Public operation `AABBExtents`; see the header contract for exact behavior.

**Args:**

- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: semi-extensión

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBUnion`

```c
GM_AABB GM_AABBUnion(const GM_AABB* a, const GM_AABB* b);
```

Public operation `AABBUnion`; see the header contract for exact behavior.

**Args:**

- `a` (`const GM_AABB* a`): Parameter `a`; see the header contract.
- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.

**Returns:**

- `GM_AABB`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBContainsPoint`

```c
bool GM_AABBContainsPoint(const GM_AABB* b, GM_Vec3 p);
```

Public operation `AABBContains Point`; see the header contract for exact behavior.

**Args:**

- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.
- `p` (`GM_Vec3 p`): Parameter `p`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBIntersectsAabb`

```c
bool GM_AABBIntersectsAabb(const GM_AABB* a, const GM_AABB* b);
```

Public operation `AABBIntersects Aabb`; see the header contract for exact behavior.

**Args:**

- `a` (`const GM_AABB* a`): Parameter `a`; see the header contract.
- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBExpand`

```c
GM_AABB GM_AABBExpand(const GM_AABB* b, float pad);
```

Public operation `AABBExpand`; see the header contract for exact behavior.

**Args:**

- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.
- `pad` (`float pad`): Parameter `pad`; see the header contract.

**Returns:**

- `GM_AABB`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_AABBRotated`

```c
GM_AABB GM_AABBRotated(const GM_AABB* b, const GM_Quat* q);
```

Public operation `AABBRotated`; see the header contract for exact behavior.

**Args:**

- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.
- `q` (`const GM_Quat* q`): Parameter `q`; see the header contract.

**Returns:**

- `GM_AABB`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: envolvente de la rotada

Source: `modules/gmath/src/gmath.h`.

##### `GM_OBBCorners`

```c
void GM_OBBCorners(const GM_OBB* o, GM_Vec3 out[8]);
```

Public operation `OBBCorners`; see the header contract for exact behavior.

**Args:**

- `o` (`const GM_OBB* o`): Parameter `o`; see the header contract.
- `out` (`GM_Vec3 out[8]`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: --- OBB ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_OBBRayIntersect`

```c
bool GM_OBBRayIntersect(const GM_OBB* o, const GM_Ray* r, float* tOut);
```

Public operation `OBBRay Intersect`; see the header contract for exact behavior.

**Args:**

- `o` (`const GM_OBB* o`): Parameter `o`; see the header contract.
- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `tOut` (`float* tOut`): Parameter `tOut`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_PlaneFromPointNormal`

```c
GM_Plane GM_PlaneFromPointNormal(GM_Vec3 p, GM_Vec3 n);
```

Public operation `Plane From Point Normal`; see the header contract for exact behavior.

**Args:**

- `p` (`GM_Vec3 p`): Parameter `p`; see the header contract.
- `n` (`GM_Vec3 n`): Count, capacity, or limit.

**Returns:**

- `GM_Plane`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: normaliza n

Source: `modules/gmath/src/gmath.h`.

##### `GM_PlaneFrom3Points`

```c
GM_Plane GM_PlaneFrom3Points(GM_Vec3 a, GM_Vec3 b, GM_Vec3 c);
```

Public operation `Plane From3 Points`; see the header contract for exact behavior.

**Args:**

- `a` (`GM_Vec3 a`): Parameter `a`; see the header contract.
- `b` (`GM_Vec3 b`): Parameter `b`; see the header contract.
- `c` (`GM_Vec3 c`): Parameter `c`; see the header contract.

**Returns:**

- `GM_Plane`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_PlaneDistToPoint`

```c
float GM_PlaneDistToPoint(const GM_Plane* pl, GM_Vec3 p);
```

Public operation `Plane Dist To Point`; see the header contract for exact behavior.

**Args:**

- `pl` (`const GM_Plane* pl`): Parameter `pl`; see the header contract.
- `p` (`GM_Vec3 p`): Parameter `p`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/gmath/src/gmath.h`.

##### `GM_PlaneRayIntersect`

```c
bool GM_PlaneRayIntersect(const GM_Plane* pl, const GM_Ray* r, float* tOut);
```

Public operation `Plane Ray Intersect`; see the header contract for exact behavior.

**Args:**

- `pl` (`const GM_Plane* pl`): Parameter `pl`; see the header contract.
- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `tOut` (`float* tOut`): Parameter `tOut`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_RayAt`

```c
GM_Vec3 GM_RayAt(const GM_Ray* r, float t);
```

Public operation `Ray At`; see the header contract for exact behavior.

**Args:**

- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `GM_Vec3`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: --- rayo ---

Source: `modules/gmath/src/gmath.h`.

##### `GM_RayAABB`

```c
bool GM_RayAABB(const GM_Ray* r, const GM_AABB* b, float* tOut);
```

Public operation `Ray AABB`; see the header contract for exact behavior.

**Args:**

- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `b` (`const GM_AABB* b`): Parameter `b`; see the header contract.
- `tOut` (`float* tOut`): Parameter `tOut`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: slab

Source: `modules/gmath/src/gmath.h`.

##### `GM_RayOBB`

```c
bool GM_RayOBB(const GM_Ray* r, const GM_OBB* o, float* tOut);
```

Public operation `Ray OBB`; see the header contract for exact behavior.

**Args:**

- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `o` (`const GM_OBB* o`): Parameter `o`; see the header contract.
- `tOut` (`float* tOut`): Parameter `tOut`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

##### `GM_RaySphere`

```c
bool GM_RaySphere(const GM_Ray* r, const GM_Sphere* s, float* tOut);
```

Public operation `Ray Sphere`; see the header contract for exact behavior.

**Args:**

- `r` (`const GM_Ray* r`): Parameter `r`; see the header contract.
- `s` (`const GM_Sphere* s`): Parameter `s`; see the header contract.
- `tOut` (`float* tOut`): Parameter `tOut`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gmath/src/gmath.h`.

## `gmem`

### Headers

- `modules/gmem/src/gmem.h`

#### Public types

- `GMemArena`
- `GMemMark`
- `GMemPool`
- `GMemResult`
- `GMemStats`
- `GMemTagStats`

#### Public macros and constants

- `GMEM_TAGS_MAX`
- `GMEM_TAG_NAME`
- `GMEM_VERSION`

#### Functions

##### `GMEM_ArenaInit`

```c
GMemResult GMEM_ArenaInit(GMemArena* a, void* buf, size_t cap);
```

Public operation `Arena Init`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`size_t cap`): Count, capacity, or limit.

**Returns:**

- `GMemResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: El buffer es del host y debe vivir más que la arena.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaAlloc`

```c
void* GMEM_ArenaAlloc(GMemArena* a, size_t size, size_t align);
```

Public operation `Arena Alloc`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.
- `size` (`size_t size`): Parameter `size`; see the header contract.
- `align` (`size_t align`): Parameter `align`; see the header contract.

**Returns:**

- `void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Bump O(1). NULL si no hay presupuesto (cuenta un OOM).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaReset`

```c
void GMEM_ArenaReset(GMemArena* a);
```

Public operation `Arena Reset`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Recicla TODO el frame de golpe; el highwater se conserva en stats.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaMark`

```c
GMemMark GMEM_ArenaMark(const GMemArena* a);
```

Public operation `Arena Mark`; see the header contract for exact behavior.

**Args:**

- `a` (`const GMemArena* a`): Parameter `a`; see the header contract.

**Returns:**

- `GMemMark`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaRollback`

```c
void GMEM_ArenaRollback(GMemArena* a, GMemMark m);
```

Public operation `Arena Rollback`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.
- `m` (`GMemMark m`): Parameter `m`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaTag`

```c
int GMEM_ArenaTag(GMemArena* a, const char* name);
```

Public operation `Arena Tag`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: F0: registra la etiqueta (id estable; nombre repetido = mismo id; tabla llena / NULL / nombre >= 16 = GMEM_ERR_ARG).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaAllocT`

```c
void* GMEM_ArenaAllocT(GMemArena* a, size_t size, size_t align, int tag);
```

Public operation `Arena Alloc T`; see the header contract for exact behavior.

**Args:**

- `a` (`GMemArena* a`): Parameter `a`; see the header contract.
- `size` (`size_t size`): Parameter `size`; see the header contract.
- `align` (`size_t align`): Parameter `align`; see the header contract.
- `tag` (`int tag`): Name or tag.

**Returns:**

- `void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Bump con atribución a la etiqueta (stats global + etiqueta).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_ArenaTagStats`

```c
const GMemTagStats* GMEM_ArenaTagStats(const GMemArena* a, int tag);
```

Public operation `Arena Tag Stats`; see the header contract for exact behavior.

**Args:**

- `a` (`const GMemArena* a`): Parameter `a`; see the header contract.
- `tag` (`int tag`): Name or tag.

**Returns:**

- `const GMemTagStats*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Stats de la etiqueta; tag inválido = NULL.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolInit`

```c
GMemResult GMEM_PoolInit(GMemPool* p, void* buf, size_t cap, size_t block_size, size_t align);
```

Public operation `Pool Init`; see the header contract for exact behavior.

**Args:**

- `p` (`GMemPool* p`): Parameter `p`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`size_t cap`): Count, capacity, or limit.
- `block_size` (`size_t block_size`): Parameter `block_size`; see the header contract.
- `align` (`size_t align`): Parameter `align`; see the header contract.

**Returns:**

- `GMemResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolAlloc`

```c
void* GMEM_PoolAlloc(GMemPool* p);
```

Public operation `Pool Alloc`; see the header contract for exact behavior.

**Args:**

- `p` (`GMemPool* p`): Parameter `p`; see the header contract.

**Returns:**

- `void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si no hay bloques libres (cuenta un OOM).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolFree`

```c
bool GMEM_PoolFree(GMemPool* p, void* ptr);
```

Public operation `Pool Free`; see the header contract for exact behavior.

**Args:**

- `p` (`GMemPool* p`): Parameter `p`; see the header contract.
- `ptr` (`void* ptr`): Parameter `ptr`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Devuelve el bloque a la freelist. false si el puntero no es de este pool (rechazo honesto, sin corromper).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolTag`

```c
int GMEM_PoolTag(GMemPool* p, const char* name);
```

Public operation `Pool Tag`; see the header contract for exact behavior.

**Args:**

- `p` (`GMemPool* p`): Parameter `p`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: F0: registra la etiqueta (id estable; nombre repetido = mismo id; tabla llena / NULL / nombre >= 16 = GMEM_ERR_ARG).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolAllocT`

```c
void* GMEM_PoolAllocT(GMemPool* p, int tag);
```

Public operation `Pool Alloc T`; see the header contract for exact behavior.

**Args:**

- `p` (`GMemPool* p`): Parameter `p`; see the header contract.
- `tag` (`int tag`): Name or tag.

**Returns:**

- `void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Alloc con atribución a la etiqueta (stats global + etiqueta).

Source: `modules/gmem/src/gmem.h`.

##### `GMEM_PoolTagStats`

```c
const GMemTagStats* GMEM_PoolTagStats(const GMemPool* p, int tag);
```

Public operation `Pool Tag Stats`; see the header contract for exact behavior.

**Args:**

- `p` (`const GMemPool* p`): Parameter `p`; see the header contract.
- `tag` (`int tag`): Name or tag.

**Returns:**

- `const GMemTagStats*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Stats de la etiqueta; tag inválido = NULL.

Source: `modules/gmem/src/gmem.h`.

## `gmesh`

### Headers

- `modules/gmesh/src/gmesh.h`

#### Public types

- `GMELodInfo`
- `GMEResult`
- `GMEStats`
- `GME_VertexData`

#### Public macros and constants

- `GMESH_VERSION`
- `GME_MAX_INDICES`
- `GME_MAX_LODS`
- `GME_MAX_MESHES`
- `GME_MAX_NAME`
- `GME_MAX_VERTICES`
- `GME_VF_COLOR`
- `GME_VF_NORMAL`
- `GME_VF_POS`
- `GME_VF_TANGENT`
- `GME_VF_UV`
- `GME_VF_VALID`

#### Functions

##### `GME_Init`

```c
int GME_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok; RESET total, builder incluido

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_Shutdown`

```c
void GME_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_MeshCreate`

```c
int GME_MeshCreate(const char* name);
```

Public operation `Mesh Create`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Tabla de mallas (ids = índices de hueco; Destroy libera el hueco de tabla; los slices de pools NO se compactan hasta Init — documentado)

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_MeshDestroy`

```c
int GME_MeshDestroy(int mesh);
```

Public operation `Mesh Destroy`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_MeshCount`

```c
int GME_MeshCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_MeshName`

```c
const char* GME_MeshName(int mesh);
```

Public operation `Mesh Name`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_MeshLods`

```c
int GME_MeshLods(int mesh);
```

Public operation `Mesh Lods`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: LODs con datos (sellados o en curso)

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_LODBegin`

```c
int GME_LODBegin(int mesh, int lod, uint32_t fmt, uint32_t maxVerts, uint32_t maxIndices);
```

Public operation `LODBegin`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `fmt` (`uint32_t fmt`): Parameter `fmt`; see the header contract.
- `maxVerts` (`uint32_t maxVerts`): Parameter `maxVerts`; see the header contract.
- `maxIndices` (`uint32_t maxIndices`): Parameter `maxIndices`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Builder por (malla, LOD)

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_Vertex`

```c
int GME_Vertex(int mesh, int lod, const GME_VertexData* v);
```

Public operation `Vertex`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `v` (`const GME_VertexData* v`): Parameter `v`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_Index`

```c
int GME_Index(int mesh, int lod, uint16_t i);
```

Public operation `Index`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `i` (`uint16_t i`): Item index.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_Tri`

```c
int GME_Tri(int mesh, int lod, uint16_t a, uint16_t b, uint16_t c);
```

Public operation `Tri`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `a` (`uint16_t a`): Parameter `a`; see the header contract.
- `b` (`uint16_t b`): Parameter `b`; see the header contract.
- `c` (`uint16_t c`): Parameter `c`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_LODEnd`

```c
int GME_LODEnd(int mesh, int lod, float errPx);
```

Public operation `LODEnd`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `errPx` (`float errPx`): Parameter `errPx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: sella e inmutabiliza

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_Stride`

```c
uint32_t GME_Stride(uint32_t fmt);
```

Public operation `Stride`; see the header contract for exact behavior.

**Args:**

- `fmt` (`uint32_t fmt`): Parameter `fmt`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 si fmt malo

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_GetLODInfo`

```c
const GMELodInfo* GME_GetLODInfo(int mesh, int lod);
```

Gets the requested value or state.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.

**Returns:**

- `const GMELodInfo*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_VertexPtr`

```c
const void* GME_VertexPtr(int mesh, int lod);
```

Public operation `Vertex Ptr`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.

**Returns:**

- `const void*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_IndexPtr`

```c
const uint16_t* GME_IndexPtr(int mesh, int lod);
```

Public operation `Index Ptr`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.

**Returns:**

- `const uint16_t*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_SelectLOD`

```c
int GME_SelectLOD(int mesh, float screenErrorPx);
```

Public operation `Select LOD`; see the header contract for exact behavior.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `screenErrorPx` (`float screenErrorPx`): Parameter `screenErrorPx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Selección determinista de LOD: el de mayor detalle con errPx >= screenErrorPx; si ninguno, el más burdo. -1 si id malo.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_LoadGLB`

```c
int GME_LoadGLB(int mesh, int lod, const void* data, size_t n);
```

Loads state from the supplied source.

**Args:**

- `mesh` (`int mesh`): Parameter `mesh`; see the header contract.
- `lod` (`int lod`): Parameter `lod`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `n` (`size_t n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Carga glTF 2.0 binario: primitives re-basados y concatenados, POSITION requerido + NORMAL/TEXCOORD_0 opcionales, índices u32/u16 normalizados a u16. Entrada = bytes en memoria.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_KitBox`

```c
int GME_KitBox(const char *name, const float center[3], const float half[3], float bevel, float jitter, const uint8_t color[4], uint32_t seed);
```

Public operation `Kit Box`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.
- `center` (`const float center[3]`): Parameter `center`; see the header contract.
- `half` (`const float half[3]`): Parameter `half`; see the header contract.
- `bevel` (`float bevel`): Parameter `bevel`; see the header contract.
- `jitter` (`float jitter`): Parameter `jitter`; see the header contract.
- `color` (`const uint8_t color[4]`): Parameter `color`; see the header contract.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Kit procedural code-first: cajas biseladas y octaedros con flat shading y color por cara determinista. Crean malla + LOD0.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_KitOcta`

```c
int GME_KitOcta(const char *name, const float center[3], float radius, float jitter, const uint8_t color[4], uint32_t seed);
```

Public operation `Kit Octa`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.
- `center` (`const float center[3]`): Parameter `center`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `jitter` (`float jitter`): Parameter `jitter`; see the header contract.
- `color` (`const uint8_t color[4]`): Parameter `color`; see the header contract.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_KitMerge`

```c
int GME_KitMerge(const char *name, const int *meshes, int n, float errPx);
```

Public operation `Kit Merge`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.
- `meshes` (`const int *meshes`): Parameter `meshes`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.
- `errPx` (`float errPx`): Parameter `errPx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Fusiona LOD0 sellados en orden, re-baseando índices u16. Exige mismo fmt en todas las fuentes; no modifica las fuentes.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_GetStats`

```c
const GMEStats* GME_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GMEStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

##### `GME_GetError`

```c
const char* GME_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gmesh/src/gmesh.h`.

## `gmotor`

### Headers

- `modules/gmotor/src/gmotor.h`
- `modules/gmotor/src/gmotor_frame.h`
- `modules/gmotor/src/gmotor_time.h`

#### Public types

- `GMCfg`
- `GMError`
- `GMFPlan`
- `GMResult`
- `GMServiceDef`
- `GMStats`
- `GM_ClockFn`
- `GM_ServiceFn`
- `GM_SleepFn`
- `GMotor`
- `draw`
- `load`

#### Public macros and constants

- `GMF_MAX_LAYERS`
- `GMOTOR_VERSION`
- `GM_FRAME_VERSION`
- `GM_MAX_SERVICES`
- `GM_SERVICE_NAME`
- `GM_SNAPSHOT_VERSION`
- `GM_TIME_VERSION`

#### Functions

##### `GM_SetServices`

```c
GMResult GM_SetServices(GMotor* m, const GMServiceDef* svcs, int n);
```

Sets the requested value or state.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `svcs` (`const GMServiceDef* svcs`): Parameter `svcs`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `GMResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Congela la lista (copia a buffer fijo, sin malloc). Solo ANTES del primer Tick. n > GM_MAX_SERVICIOS, NULL, fn NULL, nombre NULL o duplicado = GM_ERR_ARG.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_SnapshotSize`

```c
size_t GM_SnapshotSize(void);
```

Captures a snapshot of the requested state.

**Args:**

- None.

**Returns:**

- `size_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Tamaño fijo del snapshot (~104 bytes). Restore exige exactamente este tamaño. Los callbacks/ud del host NO se serializan: Restore exige GM_Init previo.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Snapshot`

```c
GMResult GM_Snapshot(const GMotor* m, void* buf, size_t cap);
```

Captures a snapshot of the requested state.

**Args:**

- `m` (`const GMotor* m`): Parameter `m`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`size_t cap`): Count, capacity, or limit.

**Returns:**

- `GMResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Restore`

```c
GMResult GM_Restore(GMotor* m, const void* buf, size_t cap);
```

Restores the requested state.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `buf` (`const void* buf`): Output or data buffer.
- `cap` (`size_t cap`): Count, capacity, or limit.

**Returns:**

- `GMResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_DefaultCfg`

```c
GMCfg GM_DefaultCfg(void);
```

Public operation `Default Cfg`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GMCfg`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Config por defecto: 60 Hz, techo 5, primer dt anulado.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Init`

```c
GMResult GM_Init(GMotor* m, const GMCfg* cfg, const GMCbs* cbs, void* ud);
```

Initializes the module or object.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `cfg` (`const GMCfg* cfg`): Configuration values.
- `cbs` (`const GMCbs* cbs`): Parameter `cbs`; see the header contract.
- `ud` (`void* ud`): Parameter `ud`; see the header contract.

**Returns:**

- `GMResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Prepara el motor y llama a load (si existe). No lee el reloj.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Quit`

```c
void GM_Quit(GMotor* m, int exit_code);
```

Public operation `Quit`; see the header contract for exact behavior.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `exit_code` (`int exit_code`): Parameter `exit_code`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Pide cierre con código. El callback quit puede vetarlo.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_ShouldExit`

```c
bool GM_ShouldExit(const GMotor* m);
```

Public operation `Should Exit`; see the header contract for exact behavior.

**Args:**

- `m` (`const GMotor* m`): Parameter `m`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: ¿Hay cierre pedido y NO vetado? (consulta del host)

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Tick`

```c
int GM_Tick(GMotor* m, double dt);
```

Advances the module by the supplied time step.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `dt` (`double dt`): Time step or interval.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Acumula dt y ejecuta update() N veces con paso fijo. Calcula alpha. Devuelve el número de updates ejecutados (0 si dt despreciable).

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Draw`

```c
void GM_Draw(GMotor* m);
```

Draws the requested primitive or entity.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Ejecuta render(alpha) con el último alpha.

Source: `modules/gmotor/src/gmotor.h`.

##### `GM_Run`

```c
int GM_Run(GMotor* m, GM_ClockFn clock_fn, void* clock_ud, GM_SleepFn sleep_fn, void* sleep_ud, double min_frame_ms);
```

Public operation `Run`; see the header contract for exact behavior.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `clock_fn` (`GM_ClockFn clock_fn`): Parameter `clock_fn`; see the header contract.
- `clock_ud` (`void* clock_ud`): Parameter `clock_ud`; see the header contract.
- `sleep_fn` (`GM_SleepFn sleep_fn`): Parameter `sleep_fn`; see the header contract.
- `sleep_ud` (`void* sleep_ud`): Parameter `sleep_ud`; see the header contract.
- `min_frame_ms` (`double min_frame_ms`): Parameter `min_frame_ms`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Loop por defecto (el "love.run" del lab): mientras no se salga, dt = clock() - last; Tick; Draw; sleep hasta completar min_frame_ms. Devuelve el exit_code del GM_Quit aceptado. No bombea eventos: el host los atiende en update o en su propio envoltorio.

Source: `modules/gmotor/src/gmotor.h`.

##### `GMF_Init`

```c
static inline void GMF_Init(GMFPlan* p);
```

Initializes the module or object.

**Args:**

- `p` (`GMFPlan* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gmotor/src/gmotor_frame.h`.

##### `GMF_Declara`

```c
static inline int GMF_Declara(GMFPlan* p, const char* name, void (*draw)(int idx, void* ud));
```

Public operation `Declara`; see the header contract for exact behavior.

**Args:**

- `p` (`GMFPlan* p`): Parameter `p`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `draw` (`void (*draw)(int idx, void* ud)`): Parameter `draw`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Declaración: el orden de las llamadas ES el orden del frame. Duplicar nombre de capa = plan inválido (0). Devuelve 1 si entró.

Source: `modules/gmotor/src/gmotor_frame.h`.

##### `GMF_Run`

```c
static inline int GMF_Run(GMFPlan* p, void* ud);
```

Public operation `Run`; see the header contract for exact behavior.

**Args:**

- `p` (`GMFPlan* p`): Parameter `p`; see the header contract.
- `ud` (`void* ud`): Parameter `ud`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Ejecuta el plan en orden de declaración y deja el registro en p->ejecutado. Devuelve el número de capas dibujadas.

Source: `modules/gmotor/src/gmotor_frame.h`.

##### `draw`

```c
p->layer[i]. draw(i, ud);
```

Draws the requested primitive or entity.

**Args:**

- `i` (`i`): Item index.
- `ud` (`ud`): Parameter `ud`; see the header contract.

**Returns:**

- `p->layer[i].`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gmotor/src/gmotor_frame.h`.

##### `GMF_OrderFaithful`

```c
static inline int GMF_OrderFaithful(const GMFPlan* p);
```

Public operation `Order Faithful`; see the header contract for exact behavior.

**Args:**

- `p` (`const GMFPlan* p`): Parameter `p`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: El orden EJECUTADO es exactamente el declarado (0..n-1).

Source: `modules/gmotor/src/gmotor_frame.h`.

##### `GM_TickTime`

```c
static inline int GM_TickTime(GMotor* m, GTMWorld* w, double dt);
```

Advances the module by the supplied time step.

**Args:**

- `m` (`GMotor* m`): Parameter `m`; see the header contract.
- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `dt` (`double dt`): Time step or interval.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: UN frame compuesto: GTM_Tick(w, dt) [fase step] + GM_Tick(m, dt) [acumulador del motor]. El primer dt se descarta en AMBAS si el motor tiene first_dt_zero (semántica LÖVE consistente). Devuelve los updates del motor, o 0 si el frame fue descartado/inválido. El HOST es dueño del mundo gtime: el motor nunca lo libera.

Source: `modules/gmotor/src/gmotor_time.h`.

## `gnav`

### Headers

- `modules/gnav/src/gnav.h`

#### Public types

- `GNavGrid`
- `GNavResult`
- `GNavStats`

#### Public macros and constants

- `GNAV_COST_DIAG`
- `GNAV_COST_STRAIGHT`
- `GNAV_VERSION`
- `GNAV_WORK_BYTES`

#### Functions

##### `GNAV_Init`

```c
void GNAV_Init(GNavGrid* g, int w, int h, const unsigned char* solid, void* workspace);
```

Initializes the module or object.

**Args:**

- `g` (`GNavGrid* g`): Parameter `g`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `solid` (`const unsigned char* solid`): Item identifier.
- `workspace` (`void* workspace`): Parameter `workspace`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Costes enteros del octil (deterministas, sin floats).

Source: `modules/gnav/src/gnav.h`.

##### `GNAV_SetBudget`

```c
void GNAV_SetBudget(GNavGrid* g, uint32_t max_expanded);
```

Sets the requested value or state.

**Args:**

- `g` (`GNavGrid* g`): Parameter `g`; see the header contract.
- `max_expanded` (`uint32_t max_expanded`): Parameter `max_expanded`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Presupuesto de nodos expandidos por búsqueda (época: la IA de 1998 no expandía el mapa entero por frame). Default: el grid completo. 0 = vuelve al default. Fail visible si se agota (stats.hit_budget).

Source: `modules/gnav/src/gnav.h`.

##### `GNAV_Path`

```c
GNavResult GNAV_Path(GNavGrid* g, int x0, int y0, int x1, int y1, int allow_diag, int16_t* out, int max_out, int* out_n);
```

Public operation `Path`; see the header contract for exact behavior.

**Args:**

- `g` (`GNavGrid* g`): Parameter `g`; see the header contract.
- `x0` (`int x0`): Parameter `x0`; see the header contract.
- `y0` (`int y0`): Parameter `y0`; see the header contract.
- `x1` (`int x1`): Parameter `x1`; see the header contract.
- `y1` (`int y1`): Parameter `y1`; see the header contract.
- `allow_diag` (`int allow_diag`): Parameter `allow_diag`; see the header contract.
- `out` (`int16_t* out`): Output or data buffer.
- `max_out` (`int max_out`): Parameter `max_out`; see the header contract.
- `out_n` (`int* out_n`): Output parameter.

**Returns:**

- `GNavResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: A* de (x0,y0) a (x1,y1). Escribe hasta max_out waypoints (x,y en int16_t intercalados) SIN incluir origen; INCLUYE destino. allow_diag = 0 reduce a 4-dir (época). Devuelve GNAV_OK y *out_n (pares), o error; stats siempre actualizados. Desempate: F asc, luego H asc, luego índice asc — determinista.

Source: `modules/gnav/src/gnav.h`.

## `gnet`

### Headers

- `modules/gnet/src/gnet.h`

#### Public types

- `GNETConfig`
- `GNETPeer`
- `GNETResult`
- `GNETSnapCfg`
- `GNETStats`
- `GNETWireCfg`
- `send`

#### Public macros and constants

- `GNET_VERSION`

#### Functions

##### `GNET_PeerNew`

```c
GNETPeer* GNET_PeerNew(const GNETConfig* cfg);
```

Public operation `Peer New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GNETConfig* cfg`): Configuration values.

**Returns:**

- `GNETPeer*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_PeerFree`

```c
void GNET_PeerFree(GNETPeer* p);
```

Public operation `Peer Free`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_Link`

```c
GNETResult GNET_Link(GNETPeer* a, GNETPeer* b, const GNETWireCfg* wire);
```

Public operation `Link`; see the header contract for exact behavior.

**Args:**

- `a` (`GNETPeer* a`): Parameter `a`; see the header contract.
- `b` (`GNETPeer* b`): Parameter `b`; see the header contract.
- `wire` (`const GNETWireCfg* wire`): Parameter `wire`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: cable de loopback simétrico entre dos peers (transporte por defecto). Conexiones personalizadas: GNET_SetTransport antes de Link.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SetTransport`

```c
void GNET_SetTransport(GNETPeer* p, GNETTransport t);
```

Sets the requested value or state.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `t` (`GNETTransport t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_Unlink`

```c
void GNET_Unlink(GNETPeer* p);
```

Public operation `Unlink`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_Inject`

```c
void GNET_Inject(GNETPeer* p, const uint8_t* data, uint32_t len);
```

Public operation `Inject`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `data` (`const uint8_t* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: entrada de un datagrama desde un transporte externo (el loopback no lo necesita; un socket propio sí). Integra por CRC y entrega en cola.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_WireCut`

```c
void GNET_WireCut(GNETPeer* p);
```

Public operation `Wire Cut`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: corte/retorno del cable (reconexión): los fiables pendientes se retransmiten solos cuando el cable vuelve

Source: `modules/gnet/src/gnet.h`.

##### `GNET_WireRestore`

```c
void GNET_WireRestore(GNETPeer* p);
```

Public operation `Wire Restore`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LinkUp`

```c
bool GNET_LinkUp(const GNETPeer* p);
```

Public operation `Link Up`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: noticias del otro lado recientes

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SendReliable`

```c
GNETResult GNET_SendReliable(GNETPeer* p, const void* data, uint32_t len);
```

Public operation `Send Reliable`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SendFast`

```c
GNETResult GNET_SendFast(GNETPeer* p, const void* data, uint32_t len);
```

Public operation `Send Fast`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SendEvent`

```c
GNETResult GNET_SendEvent(GNETPeer* p, uint16_t eventId, const void* data, uint32_t len);
```

Public operation `Send Event`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `eventId` (`uint16_t eventId`): Item identifier.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_PeerTick`

```c
void GNET_PeerTick(GNETPeer* p);
```

Public operation `Peer Tick`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_ReceiveReliable`

```c
int GNET_ReceiveReliable(GNETPeer* p, void* buf, uint32_t cap);
```

Public operation `Receive Reliable`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: fiable-ordenado: devuelve len (>0), 0 si no hay nada, -1 en error

Source: `modules/gnet/src/gnet.h`.

##### `GNET_ReceiveFast`

```c
int GNET_ReceiveFast(GNETPeer* p, void* buf, uint32_t cap);
```

Public operation `Receive Fast`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: rápido: solo el más reciente sobrevive (0 = nada)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_ReceiveEvent`

```c
int GNET_ReceiveEvent(GNETPeer* p, uint16_t* eventId, void* buf, uint32_t cap);
```

Public operation `Receive Event`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `eventId` (`uint16_t* eventId`): Item identifier.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: evento fiable: devuelve len, pone eventId; 0 = nada

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepStart`

```c
GNETResult GNET_LockstepStart(GNETPeer* p, uint32_t seed, uint8_t players, uint8_t myPlayer, uint8_t delay);
```

Public operation `Lockstep Start`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.
- `players` (`uint8_t players`): Parameter `players`; see the header contract.
- `myPlayer` (`uint8_t myPlayer`): Parameter `myPlayer`; see the header contract.
- `delay` (`uint8_t delay`): Parameter `delay`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: semilla + comandos = estado. delay = retardo de input en ticks (GGPO).

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepSubmit`

```c
GNETResult GNET_LockstepSubmit(GNETPeer* p, uint8_t player, const void* cmd, uint32_t len);
```

Public operation `Lockstep Submit`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `player` (`uint8_t player`): Parameter `player`; see the header contract.
- `cmd` (`const void* cmd`): Parameter `cmd`; see the header contract.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepCanAdvance`

```c
bool GNET_LockstepCanAdvance(const GNETPeer* p);
```

Public operation `Lockstep Can Advance`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepAdvance`

```c
uint32_t GNET_LockstepAdvance(GNETPeer* p);
```

Public operation `Lockstep Advance`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: ticks ejecutados; 0 = no se avanzó

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepCmd`

```c
const void* GNET_LockstepCmd(const GNETPeer* p, uint8_t player, uint32_t* len);
```

Public operation `Lockstep Cmd`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.
- `player` (`uint8_t player`): Parameter `player`; see the header contract.
- `len` (`uint32_t* len`): Parameter `len`; see the header contract.

**Returns:**

- `const void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: comando del tick actual para un jugador (tras Advance); NULL si no hay

Source: `modules/gnet/src/gnet.h`.

##### `GNET_Rand`

```c
uint32_t GNET_Rand(GNETPeer* p);
```

Public operation `Rand`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: PRNG determinista de la sesión (xorshift32, semilla de la sesión)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepSeed`

```c
uint32_t GNET_LockstepSeed(const GNETPeer* p);
```

Public operation `Lockstep Seed`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: la sesión grabada: seed + comandos en orden = replay exacto (gsave)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepRecorded`

```c
uint32_t GNET_LockstepRecorded(const GNETPeer* p);
```

Public operation `Lockstep Recorded`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_LockstepCmdAt`

```c
GNETResult GNET_LockstepCmdAt(const GNETPeer* p, uint32_t i, uint8_t* player, void* buf, uint32_t cap, uint32_t* len);
```

Public operation `Lockstep Cmd At`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.
- `player` (`uint8_t* player`): Parameter `player`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.
- `len` (`uint32_t* len`): Parameter `len`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapHostStart`

```c
GNETResult GNET_SnapHostStart(GNETPeer* p, const GNETSnapCfg* cfg);
```

Public operation `Snap Host Start`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `cfg` (`const GNETSnapCfg* cfg`): Configuration values.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapClientStart`

```c
GNETResult GNET_SnapClientStart(GNETPeer* p, const GNETSnapCfg* cfg);
```

Public operation `Snap Client Start`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `cfg` (`const GNETSnapCfg* cfg`): Configuration values.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapStop`

```c
void GNET_SnapStop(GNETPeer* p);
```

Public operation `Snap Stop`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapHostPublish`

```c
GNETResult GNET_SnapHostPublish(GNETPeer* p, uint16_t id, int32_t value);
```

Public operation `Snap Host Publish`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.
- `id` (`uint16_t id`): Item identifier.
- `value` (`int32_t value`): Parameter `value`; see the header contract.

**Returns:**

- `GNETResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: host: fija el valor del id (staging; sale con el próximo SnapHostTick)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapHostTick`

```c
void GNET_SnapHostTick(GNETPeer* p);
```

Public operation `Snap Host Tick`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: host: UNA llamada por tick del dueño de la verdad — atiende resyncs (responde FULL el mismo tick) y emite FULL por cadencia o DELTA si algo cambió; sin cambios y sin cadencia no gastan bytes

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapClientTick`

```c
void GNET_SnapClientTick(GNETPeer* p);
```

Public operation `Snap Client Tick`; see the header contract for exact behavior.

**Args:**

- `p` (`GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: cliente: UNA llamada por tick — aplica el snapshot más reciente: FULL siempre; DELTA solo si su base coincide con el tick aplicado; con hueco marca resync y espera el FULL de corrección (estado viejo intacto)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapClientReady`

```c
bool GNET_SnapClientReady(const GNETPeer* p);
```

Public operation `Snap Client Ready`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: aplicó al menos un FULL

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapClientSeq`

```c
uint32_t GNET_SnapClientSeq(const GNETPeer* p);
```

Public operation `Snap Client Seq`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: seq del último aplicado

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapHostSeq`

```c
uint32_t GNET_SnapHostSeq(const GNETPeer* p);
```

Public operation `Snap Host Seq`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: seq del último emitido

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapClientGet`

```c
bool GNET_SnapClientGet(const GNETPeer* p, uint16_t id, int32_t* value);
```

Public operation `Snap Client Get`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.
- `id` (`uint16_t id`): Item identifier.
- `value` (`int32_t* value`): Parameter `value`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: lectura del estado replicado; false si el id no cabe o aún sin FULL

Source: `modules/gnet/src/gnet.h`.

##### `GNET_SnapHostGet`

```c
bool GNET_SnapHostGet(const GNETPeer* p, uint16_t id, int32_t* value);
```

Public operation `Snap Host Get`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.
- `id` (`uint16_t id`): Item identifier.
- `value` (`int32_t* value`): Parameter `value`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: host: valor publicado en el staging actual (para oráculos y depuración)

Source: `modules/gnet/src/gnet.h`.

##### `GNET_Stats`

```c
const GNETStats* GNET_Stats(const GNETPeer* p);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- `p` (`const GNETPeer* p`): Parameter `p`; see the header contract.

**Returns:**

- `const GNETStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gnet/src/gnet.h`.

## `goctree`

### Headers

- `modules/goctree/src/goctree.h`

#### Public types

- `GOTAabb`
- `GOTNode`
- `GOTPoint`
- `GOTree`

#### Public macros and constants

- `GOT_LEAF_MAX`
- `GOT_MAX_DEPTH`
- `GOT_MAX_NODES`
- `GOT_MAX_POINTS`

#### Functions

##### `GOT_Init`

```c
int GOT_Init(GOTree* t);
```

Initializes the module or object.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: vida: 0 = ok | -1 = t NULL

Source: `modules/goctree/src/goctree.h`.

##### `GOT_Clear`

```c
void GOT_Clear(GOTree* t);
```

Clears the requested state.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/goctree/src/goctree.h`.

##### `GOT_Build`

```c
int GOT_Build(GOTree* t, const GOTPoint* pts, uint32_t n);
```

Public operation `Build`; see the header contract for exact behavior.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.
- `pts` (`const GOTPoint* pts`): Parameter `pts`; see the header contract.
- `n` (`uint32_t n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: construcción: 0 = ok | -1 = args malos / sin espacio

Source: `modules/goctree/src/goctree.h`.

##### `GOT_QueryPoint`

```c
int GOT_QueryPoint(GOTree* t, float x, float y, float z, float radius, int32_t* idsOut, uint32_t cap);
```

Public operation `Query Point`; see the header contract for exact behavior.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `idsOut` (`int32_t* idsOut`): Parameter `idsOut`; see the header contract.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: queries: n resultados (ASC por id) | -1 = args malos o no cabe

Source: `modules/goctree/src/goctree.h`.

##### `GOT_QueryAabb`

```c
int GOT_QueryAabb(GOTree* t, const GOTAabb* box, int32_t* idsOut, uint32_t cap);
```

Public operation `Query Aabb`; see the header contract for exact behavior.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.
- `box` (`const GOTAabb* box`): Parameter `box`; see the header contract.
- `idsOut` (`int32_t* idsOut`): Parameter `idsOut`; see the header contract.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/goctree/src/goctree.h`.

##### `GOT_RayAabb`

```c
int GOT_RayAabb(GOTree* t, const float orig[3], const float dir[3], float maxDist, const GOTAabb* box);
```

Public operation `Ray Aabb`; see the header contract for exact behavior.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.
- `orig` (`const float orig[3]`): Parameter `orig`; see the header contract.
- `dir` (`const float dir[3]`): Parameter `dir`; see the header contract.
- `maxDist` (`float maxDist`): Parameter `maxDist`; see the header contract.
- `box` (`const GOTAabb* box`): Parameter `box`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: ray-vs-AABB slab: 1 = cruza dentro de maxDist | 0 = no (dir sin normalizar: maxDist en unidades del parámetro t)

Source: `modules/goctree/src/goctree.h`.

##### `GOT_NodeCount`

```c
uint32_t GOT_NodeCount(GOTree* t);
```

Returns the number of tracked items.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: estructura (del último Build)

Source: `modules/goctree/src/goctree.h`.

##### `GOT_LeafCount`

```c
uint32_t GOT_LeafCount(GOTree* t);
```

Returns the number of tracked items.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/goctree/src/goctree.h`.

##### `GOT_PointCount`

```c
uint32_t GOT_PointCount(GOTree* t);
```

Returns the number of tracked items.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/goctree/src/goctree.h`.

##### `GOT_Extents`

```c
void GOT_Extents(GOTree* t, GOTAabb* out);
```

Public operation `Extents`; see the header contract for exact behavior.

**Args:**

- `t` (`GOTree* t`): Parameter `t`; see the header contract.
- `out` (`GOTAabb* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: out limpio si t NULL

Source: `modules/goctree/src/goctree.h`.

## `gpack`

### Headers

- `modules/gpack/src/gpack.h`

#### Public types

- `GPKBuilder`
- `GPKPack`

#### Functions

##### `GPKB_New`

```c
GPKBuilder* GPKB_New(void);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GPKBuilder*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gpack/src/gpack.h`.

##### `GPKB_Free`

```c
void GPKB_Free(GPKBuilder* b);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `b` (`GPKBuilder* b`): Parameter `b`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gpack/src/gpack.h`.

##### `GPKB_Add`

```c
int GPKB_Add(GPKBuilder* b, const char* name, const void* data, uint32_t size);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `b` (`GPKBuilder* b`): Parameter `b`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `data` (`const void* data`): Output or data buffer.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Añade un archivo (nombre sin '/', max 255 bytes; datos copiados). 0 = ok, -1 = inválido, -2 = sin memoria. Duplicado: rechazado.

Source: `modules/gpack/src/gpack.h`.

##### `GPKB_Write`

```c
int GPKB_Write(GPKBuilder* b, FILE* out);
```

Public operation `Write`; see the header contract for exact behavior.

**Args:**

- `b` (`GPKBuilder* b`): Parameter `b`; see the header contract.
- `out` (`FILE* out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Escribe el paquete a un FILE (little-endian, entradas ordenadas por nombre, datos alineados a 16). 0 = ok.

Source: `modules/gpack/src/gpack.h`.

##### `GPKB_TotalSize`

```c
uint32_t GPKB_TotalSize(GPKBuilder* b);
```

Public operation `Total Size`; see the header contract for exact behavior.

**Args:**

- `b` (`GPKBuilder* b`): Parameter `b`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Tamaño final del paquete sin escribirlo.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Mount`

```c
GPKPack* GPK_Mount(const void* buf, uint32_t size);
```

Public operation `Mount`; see the header contract for exact behavior.

**Args:**

- `buf` (`const void* buf`): Output or data buffer.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `GPKPack*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Monta un paquete desde un buffer DEL HOST (zero-copy: los datos no se copian). NULL si la cabecera no es válida o el buffer queda corto.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Unmount`

```c
void GPK_Unmount(GPKPack* p);
```

Public operation `Unmount`; see the header contract for exact behavior.

**Args:**

- `p` (`GPKPack* p`): Parameter `p`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Count`

```c
uint32_t GPK_Count(const GPKPack* p);
```

Returns the number of tracked items.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Name`

```c
const char* GPK_Name(const GPKPack* p, uint32_t i);
```

Public operation `Name`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: SIN NUL final

Source: `modules/gpack/src/gpack.h`.

##### `GPK_NameLen`

```c
uint32_t GPK_NameLen(const GPKPack* p, uint32_t i);
```

Public operation `Name Len`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Size`

```c
uint32_t GPK_Size(const GPKPack* p, uint32_t i);
```

Public operation `Size`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Data`

```c
const void* GPK_Data(const GPKPack* p, uint32_t i);
```

Public operation `Data`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: dentro del buffer

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Find`

```c
int32_t GPK_Find(const GPKPack* p, const char* name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Búsqueda binaria por nombre (la tabla está ordenada). -1 si no está.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_FindPrefix`

```c
int32_t GPK_FindPrefix(const GPKPack* p, const char* prefix, uint32_t len);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `prefix` (`const char* prefix`): Parameter `prefix`; see the header contract.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `int32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Búsqueda por PREFIJO (v0.3): índice de la PRIMERA entrada cuyo nombre empieza por prefix[0..len) (la tabla está ordenada), -1 si no hay ninguna. El prefijo vacío (len 0) devuelve 0 si hay entradas. Con la tabla ordenada, el rango completo se enumera desde el índice retornado mientras GPK_Name(i) siga empezando por el prefijo.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Version`

```c
uint32_t GPK_Version(const GPKPack* p);
```

Public operation `Version`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Versión del formato montado: 1 = GPK1 sin checksums, 2 = GPK2 con FNV-1a de 32 bits por entrada. 0 si args malos.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Fnv1a`

```c
uint32_t GPK_Fnv1a(const void* data, uint32_t size);
```

Public operation `Fnv1a`; see the header contract for exact behavior.

**Args:**

- `data` (`const void* data`): Output or data buffer.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: FNV-1a de 32 bits (offset basis 2166136261, primo 16777619): la misma función que el constructor guarda por entrada; disponible al host para verificar blobs sueltos.

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Checksum`

```c
uint32_t GPK_Checksum(const GPKPack* p, uint32_t i);
```

Public operation `Checksum`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Checksum ALMACENADO de la entrada i (0 si GPK1 o args malos).

Source: `modules/gpack/src/gpack.h`.

##### `GPK_Verify`

```c
int GPK_Verify(const GPKPack* p);
```

Public operation `Verify`; see the header contract for exact behavior.

**Args:**

- `p` (`const GPKPack* p`): Parameter `p`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Verificación íntegra del paquete montado: recalcula el FNV-1a de cada entrada y la compara con la almacenada. 0 = íntegro; n>0 = primera entrada corrupta (índice+1); -1 = args malos; 0 si GPK1 (sin checksums que verificar: el host decide con GPK_Version).

Source: `modules/gpack/src/gpack.h`.

##### `GPK_StrError`

```c
const char* GPK_StrError(int code);
```

Public operation `Str Error`; see the header contract for exact behavior.

**Args:**

- `code` (`int code`): Parameter `code`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: códigos negativos de las APIs

Source: `modules/gpack/src/gpack.h`.

## `gphys`

### Headers

- `modules/gphys/src/gphys.h`
- `modules/gphys/src/gphys_box2d.h`

#### Public types

- `GPB_World`
- `GPBody`
- `GPBodyDesc`
- `GPBodyType`
- `GPConfig`
- `GPHit`
- `GPLinkDesc`
- `GPShapeType`
- `GPWorld`

#### Public macros and constants

- `GPB_MAX_BODIES`
- `GPHYS_VERSION`
- `GPHY_B2_VERSION`

#### Functions

##### `GP_WorldNew`

```c
GPWorld* GP_WorldNew(const GPConfig* cfg);
```

Public operation `World New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GPConfig* cfg`): Configuration values.

**Returns:**

- `GPWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gphys/src/gphys.h`.

##### `GP_WorldFree`

```c
void GP_WorldFree(GPWorld* w);
```

Public operation `World Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gphys/src/gphys.h`.

##### `GP_AddBody`

```c
GPBody* GP_AddBody(GPWorld* w, const GPBodyDesc* d);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.
- `d` (`const GPBodyDesc* d`): Parameter `d`; see the header contract.

**Returns:**

- `GPBody*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL = lleno/args mal

Source: `modules/gphys/src/gphys.h`.

##### `GP_RemoveBody`

```c
void GP_RemoveBody(GPWorld* w, GPBody* b);
```

Removes the requested item.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.
- `b` (`GPBody* b`): Parameter `b`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gphys/src/gphys.h`.

##### `GP_BodyCount`

```c
uint32_t GP_BodyCount(const GPWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GPWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gphys/src/gphys.h`.

##### `GP_Step`

```c
void GP_Step(GPWorld* w, float frameDt);
```

Public operation `Step`; see the header contract for exact behavior.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.
- `frameDt` (`float frameDt`): Parameter `frameDt`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: avanza el mundo frameDt segundos en pasos fijos (determinismo): acumula el resto; nunca da más de maxSubsteps pasos (espiral de la muerte).

Source: `modules/gphys/src/gphys.h`.

##### `GP_LinkAdd`

```c
GPBody* GP_LinkAdd(GPWorld* w, const GPLinkDesc* d);
```

Public operation `Link Add`; see the header contract for exact behavior.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.
- `d` (`const GPLinkDesc* d`): Parameter `d`; see the header contract.

**Returns:**

- `GPBody*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: une dos cuerpos con una restricción de distancia (corrección posicional ponderada por masa + proyección de velocidad, estilo Verlet/PBD de la era). Devuelve NULL si args mal o sin presupuesto.

Source: `modules/gphys/src/gphys.h`.

##### `GP_LinkCount`

```c
uint32_t GP_LinkCount(const GPWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GPWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gphys/src/gphys.h`.

##### `GP_Raycast`

```c
uint32_t GP_Raycast(GPWorld* w, float ox, float oy, float dx, float dy, float maxDist, GPHit* hit);
```

Public operation `Raycast`; see the header contract for exact behavior.

**Args:**

- `w` (`GPWorld* w`): Parameter `w`; see the header contract.
- `ox` (`float ox`): Parameter `ox`; see the header contract.
- `oy` (`float oy`): Parameter `oy`; see the header contract.
- `dx` (`float dx`): Parameter `dx`; see the header contract.
- `dy` (`float dy`): Parameter `dy`; see the header contract.
- `maxDist` (`float maxDist`): Parameter `maxDist`; see the header contract.
- `hit` (`GPHit* hit`): Parameter `hit`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: traza un rayo (origen + dirección normalizada por ti) hasta maxDist; devuelve bodyId del PRIMER golpe o 0.

Source: `modules/gphys/src/gphys.h`.

##### `GP_WorldCfg`

```c
const GPConfig* GP_WorldCfg(const GPWorld* w);
```

Public operation `World Cfg`; see the header contract for exact behavior.

**Args:**

- `w` (`const GPWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `const GPConfig*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gphys/src/gphys.h`.

##### `GP_WorldStateEquals`

```c
bool GP_WorldStateEquals(const GPWorld* a, const GPWorld* b);
```

Public operation `World State Equals`; see the header contract for exact behavior.

**Args:**

- `a` (`const GPWorld* a`): Parameter `a`; see the header contract.
- `b` (`const GPWorld* b`): Parameter `b`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: contrato de determinismo: true si ambos mundos tienen los mismos cuerpos (número, ids y estado completo al float). Es la prueba que el replay de gnet exige: misma secuencia de GP_Step = mismo estado.

Source: `modules/gphys/src/gphys.h`.

##### `GPB_Create`

```c
GPB_World* GPB_Create(float gravityY);
```

Public operation `Create`; see the header contract for exact behavior.

**Args:**

- `gravityY` (`float gravityY`): Parameter `gravityY`; see the header contract.

**Returns:**

- `GPB_World*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Mundo con gravedad (0, gravityY). NULL si gravityY no es finita.

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_Box`

```c
int GPB_Box(GPB_World* w, float x, float y, float hx, float hy, float density);
```

Public operation `Box`; see the header contract for exact behavior.

**Args:**

- `w` (`GPB_World* w`): Parameter `w`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `hx` (`float hx`): Parameter `hx`; see the header contract.
- `hy` (`float hy`): Parameter `hy`; see the header contract.
- `density` (`float density`): Parameter `density`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Caja DINÁMICA (centro x,y, semi-ancho/alto hx,hy, densidad>0). Devuelve handle >= 0 o -1 si el argumento es inválido o no hay sitio.

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_Plane`

```c
int GPB_Plane(GPB_World* w, float y);
```

Public operation `Plane`; see the header contract for exact behavior.

**Args:**

- `w` (`GPB_World* w`): Parameter `w`; see the header contract.
- `y` (`float y`): Y coordinate.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Plano estático horizontal con SUPERFICIE superior exactamente en y (media caja enterrada 0.5, semiancho 1000). Handle >= 0 o -1.

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_Step`

```c
void GPB_Step(GPB_World* w, float dt);
```

Public operation `Step`; see the header contract for exact behavior.

**Args:**

- `w` (`GPB_World* w`): Parameter `w`; see the header contract.
- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: Paso fijo: dt del host, substeps internos fijos (determinista).

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_GetTransform`

```c
bool GPB_GetTransform(const GPB_World* w, int body, float* x, float* y, float* angle);
```

Gets the requested value or state.

**Args:**

- `w` (`const GPB_World* w`): Parameter `w`; see the header contract.
- `body` (`int body`): Parameter `body`; see the header contract.
- `x` (`float* x`): X coordinate.
- `y` (`float* y`): Y coordinate.
- `angle` (`float* angle`): Parameter `angle`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Lecturas: false si el handle es inválido. angle en radianes.

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_GetVelocity`

```c
bool GPB_GetVelocity(const GPB_World* w, int body, float* vx, float* vy);
```

Gets the requested value or state.

**Args:**

- `w` (`const GPB_World* w`): Parameter `w`; see the header contract.
- `body` (`int body`): Parameter `body`; see the header contract.
- `vx` (`float* vx`): Parameter `vx`; see the header contract.
- `vy` (`float* vy`): Parameter `vy`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gphys/src/gphys_box2d.h`.

##### `GPB_Destroy`

```c
void GPB_Destroy(GPB_World* w);
```

Public operation `Destroy`; see the header contract for exact behavior.

**Args:**

- `w` (`GPB_World* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Techo de cuerpos por mundo (contrato).

Source: `modules/gphys/src/gphys_box2d.h`.

## `gprofile`

### Headers

- `modules/gprofile/src/gprofile.h`

#### Public types

- `GPRFrameStats`
- `GPRGlobalStats`
- `GPRZoneStats`

#### Public macros and constants

- `GPROFILE_VERSION`
- `GPR_MAX_DEPTH`
- `GPR_MAX_FRAME_SAMPLES`
- `GPR_MAX_ZONES`
- `GPR_NAME_MAX`

#### Functions

##### `GPR_Init`

```c
int GPR_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Shutdown`

```c
void GPR_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_SetClock`

```c
void GPR_SetClock(uint64_t (*fn)(void));
```

Sets the requested value or state.

**Args:**

- `fn` (`uint64_t (*fn)(void)`): Parameter `fn`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Reloj inyectado en NANOSEGUNDOS. NULL = reloj nulo (deltas 0).

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Zone`

```c
int GPR_Zone(const char *name);
```

Public operation `Zone`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Registro de zonas (interning): el id es un índice ESTABLE 0..63. -1 si la tabla está llena o el nombre es NULL.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_ZoneBegin`

```c
void GPR_ZoneBegin(int id);
```

Public operation `Zone Begin`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: Par jerárquico: ZoneBegin apila, ZoneEnd desapila y acumula. Begin sin hueco en la pila y End huérfano se cuentan, jamás corrompen.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_ZoneEnd`

```c
void GPR_ZoneEnd(void);
```

Public operation `Zone End`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_BeginFrame`

```c
void GPR_BeginFrame(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Frame explícito: BeginFrame resetea las stats POR FRAME (no los totales globales) y cierra de urgencia las zonas sin cerrar (contadas en unclosed). EndFrame sella; doble EndFrame es no-op.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_EndFrame`

```c
void GPR_EndFrame(void);
```

Ends the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_ZoneCount`

```c
int GPR_ZoneCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Stats`

```c
const GPRZoneStats * GPR_Stats(int id);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const GPRZoneStats *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: stats del frame; NULL id malo

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Top`

```c
int GPR_Top(GPRZoneStats *out, int n);
```

Public operation `Top`; see the header contract for exact behavior.

**Args:**

- `out` (`GPRZoneStats *out`): Output or data buffer.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: selfNs DESC, desempate id ASC

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_ZoneName`

```c
const char * GPR_ZoneName(int id);
```

Public operation `Zone Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si id malo

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Session`

```c
int GPR_Session(int id, uint64_t *sumTotalNs, uint64_t *sumSelfNs, uint32_t *sumCalls);
```

Public operation `Session`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `sumTotalNs` (`uint64_t *sumTotalNs`): Parameter `sumTotalNs`; see the header contract.
- `sumSelfNs` (`uint64_t *sumSelfNs`): Parameter `sumSelfNs`; see the header contract.
- `sumCalls` (`uint32_t *sumCalls`): Parameter `sumCalls`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Totales de SESIÓN (acumulativos, fuera del golden byte a byte). Cualquier puntero NULL se ignora. 0 si id malo.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Dump`

```c
int GPR_Dump(char *buf, int cap);
```

Public operation `Dump`; see the header contract for exact behavior.

**Args:**

- `buf` (`char *buf`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Dump del frame: una línea por zona con calls>0, id ASC: "nombre self total calls max\n" en nanosegundos. Texto parseable línea a línea (contrato telemetry). Devuelve los caracteres escritos (truncado limpio, nunca desborda).

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_Global`

```c
const GPRGlobalStats * GPR_Global(void);
```

Public operation `Global`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GPRGlobalStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_BenchmarkReset`

```c
void GPR_BenchmarkReset(void);
```

Public operation `Benchmark Reset`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_BenchmarkSample`

```c
void GPR_BenchmarkSample(uint64_t frameNs);
```

Public operation `Benchmark Sample`; see the header contract for exact behavior.

**Args:**

- `frameNs` (`uint64_t frameNs`): Parameter `frameNs`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gprofile/src/gprofile.h`.

##### `GPR_BenchmarkStats`

```c
const GPRFrameStats * GPR_BenchmarkStats(void);
```

Public operation `Benchmark Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GPRFrameStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gprofile/src/gprofile.h`.

## `gsave`

### Headers

- `modules/gsave/src/gsave.h`

#### Public types

- `GSvCompress`
- `GSvConfig`
- `GSvIntegrity`
- `GSvKind`
- `GSvMigrator`
- `GSvReader`
- `GSvResult`
- `GSvStats`
- `GSvWriter`

#### Public macros and constants

- `GSAVE_VERSION`
- `GSV_MAX_NAME`

#### Functions

##### `GSv_Init`

```c
GSvResult GSv_Init(const GSvConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GSvConfig* cfg`): Configuration values.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Shutdown`

```c
void GSv_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Tick`

```c
bool GSv_Tick(float deltaSeconds);
```

Advances the module by the supplied time step.

**Args:**

- `deltaSeconds` (`float deltaSeconds`): Parameter `deltaSeconds`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Autosave por presupuesto: solo escribe si hay cambios y pasó el intervalo. Con flag limpio o autosave en 0: coste cero. true = commitó.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_SetInt`

```c
GSvResult GSv_SetInt(const char* key, int64_t v);
```

Sets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `v` (`int64_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetInt`

```c
int64_t GSv_GetInt(const char* key, int64_t defecto);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `defecto` (`int64_t defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `int64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_SetFloat`

```c
GSvResult GSv_SetFloat(const char* key, double v);
```

Sets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `v` (`double v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetFloat`

```c
double GSv_GetFloat(const char* key, double defecto);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `defecto` (`double defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_SetBool`

```c
GSvResult GSv_SetBool(const char* key, bool v);
```

Sets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `v` (`bool v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetBool`

```c
bool GSv_GetBool(const char* key, bool defecto);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `defecto` (`bool defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_SetString`

```c
GSvResult GSv_SetString(const char* key, const char* v);
```

Sets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `v` (`const char* v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetString`

```c
const char* GSv_GetString(const char* key, const char* defecto);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `defecto` (`const char* defecto`): Parameter `defecto`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_SetBytes`

```c
GSvResult GSv_SetBytes(const char* key, const void* data, uint32_t len);
```

Sets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetBytes`

```c
uint32_t GSv_GetBytes(const char* key, void* buf, uint32_t cap);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Copia hasta cap bytes; devuelve cuántos copió (0 = ausente o no cabe).

Source: `modules/gsave/src/gsave.h`.

##### `GSv_HasKey`

```c
bool GSv_HasKey(const char* key);
```

Public operation `Has Key`; see the header contract for exact behavior.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetKind`

```c
GSvKind GSv_GetKind(const char* key);
```

Gets the requested value or state.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `GSvKind`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_DeleteKey`

```c
void GSv_DeleteKey(const char* key);
```

Public operation `Delete Key`; see the header contract for exact behavior.

**Args:**

- `key` (`const char* key`): Parameter `key`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_KeyCount`

```c
int GSv_KeyCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_KeyAt`

```c
const char* GSv_KeyAt(int index);
```

Public operation `Key At`; see the header contract for exact behavior.

**Args:**

- `index` (`int index`): Item index.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Iteración de claves en ORDEN DE INSERCIÓN (volcado/diagnóstico): index 0..GSv_KeyCount()-1; NULL fuera de rango o sin módulo iniciado. El puntero apunta al nombre interno: válido hasta la siguiente operación que modifique el contenedor.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_PutBlock`

```c
GSvResult GSv_PutBlock(const char* name, uint16_t version, const void* data, uint32_t len);
```

Public operation `Put Block`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `version` (`uint16_t version`): Parameter `version`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetBlock`

```c
const void* GSv_GetBlock(const char* name, uint16_t* version, uint32_t* len);
```

Gets the requested value or state.

**Args:**

- `name` (`const char* name`): Name or tag.
- `version` (`uint16_t* version`): Parameter `version`; see the header contract.
- `len` (`uint32_t* len`): Parameter `len`; see the header contract.

**Returns:**

- `const void*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si no existe; version/len pueden ser NULL.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_RegisterMigration`

```c
GSvResult GSv_RegisterMigration(const char* name, uint16_t desdeVersion, GSvMigrator fn);
```

Public operation `Register Migration`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.
- `desdeVersion` (`uint16_t desdeVersion`): Parameter `desdeVersion`; see the header contract.
- `fn` (`GSvMigrator fn`): Parameter `fn`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadU8`

```c
GSvResult GSv_ReadU8(GSvReader* r, uint8_t* out);
```

Public operation `Read U8`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `out` (`uint8_t* out`): Output or data buffer.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Lectura acotada para migradores: toda lectura verifica límites.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadU16`

```c
GSvResult GSv_ReadU16(GSvReader* r, uint16_t* out);
```

Public operation `Read U16`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `out` (`uint16_t* out`): Output or data buffer.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadU32`

```c
GSvResult GSv_ReadU32(GSvReader* r, uint32_t* out);
```

Public operation `Read U32`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `out` (`uint32_t* out`): Output or data buffer.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadU64`

```c
GSvResult GSv_ReadU64(GSvReader* r, uint64_t* out);
```

Public operation `Read U64`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `out` (`uint64_t* out`): Output or data buffer.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadF64`

```c
GSvResult GSv_ReadF64(GSvReader* r, double* out);
```

Public operation `Read F64`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `out` (`double* out`): Output or data buffer.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadStr`

```c
GSvResult GSv_ReadStr(GSvReader* r, char* buf, uint32_t cap);
```

Public operation `Read Str`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `buf` (`char* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_ReadBytes`

```c
GSvResult GSv_ReadBytes(GSvReader* r, void* buf, uint32_t len);
```

Public operation `Read Bytes`; see the header contract for exact behavior.

**Args:**

- `r` (`GSvReader* r`): Parameter `r`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriterCreate`

```c
GSvWriter* GSv_WriterCreate(void);
```

Public operation `Writer Create`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GSvWriter*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Escritura para migradores: buffer dinámico propio del migrador.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteU8`

```c
GSvResult GSv_WriteU8(GSvWriter* w, uint8_t v);
```

Public operation `Write U8`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `v` (`uint8_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteU16`

```c
GSvResult GSv_WriteU16(GSvWriter* w, uint16_t v);
```

Public operation `Write U16`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `v` (`uint16_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteU32`

```c
GSvResult GSv_WriteU32(GSvWriter* w, uint32_t v);
```

Public operation `Write U32`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `v` (`uint32_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteU64`

```c
GSvResult GSv_WriteU64(GSvWriter* w, uint64_t v);
```

Public operation `Write U64`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `v` (`uint64_t v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteF64`

```c
GSvResult GSv_WriteF64(GSvWriter* w, double v);
```

Public operation `Write F64`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `v` (`double v`): Parameter `v`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteStr`

```c
GSvResult GSv_WriteStr(GSvWriter* w, const char* s);
```

Public operation `Write Str`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `s` (`const char* s`): Parameter `s`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriteBytes`

```c
GSvResult GSv_WriteBytes(GSvWriter* w, const void* data, uint32_t len);
```

Public operation `Write Bytes`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.
- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriterData`

```c
const uint8_t* GSv_WriterData(const GSvWriter* w, uint32_t* len);
```

Public operation `Writer Data`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSvWriter* w`): Parameter `w`; see the header contract.
- `len` (`uint32_t* len`): Parameter `len`; see the header contract.

**Returns:**

- `const uint8_t*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_WriterFree`

```c
void GSv_WriterFree(GSvWriter* w);
```

Public operation `Writer Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GSvWriter* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Load`

```c
GSvResult GSv_Load(void);
```

Loads state from the supplied source.

**Args:**

- None.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Commit`

```c
GSvResult GSv_Commit(void);
```

Public operation `Commit`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Clear`

```c
void GSv_Clear(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_IsDirty`

```c
bool GSv_IsDirty(void);
```

Public operation `Is Dirty`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Defrag`

```c
GSvResult GSv_Defrag(uint32_t* bytesReclamados);
```

Public operation `Defrag`; see the header contract for exact behavior.

**Args:**

- `bytesReclamados` (`uint32_t* bytesReclamados`): Parameter `bytesReclamados`; see the header contract.

**Returns:**

- `GSvResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Compactación de la arena a lo vivo EXACTO (tras borrados masivos o sobreescrituras que crecen: la arena bump deja bytes muertos). O(bytes) con memmove en sitio, coste medido en el oráculo. El contenido (claves, valores, orden de inserción) no cambia: no marca dirty. Devuelve en bytesReclamados (si no es NULL) lo recuperado.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_GetStats`

```c
const GSvStats* GSv_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GSvStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gsave/src/gsave.h`.

##### `GSv_Crc32`

```c
uint32_t GSv_Crc32(const void* data, uint32_t len);
```

Public operation `Crc32`; see the header contract for exact behavior.

**Args:**

- `data` (`const void* data`): Output or data buffer.
- `len` (`uint32_t len`): Parameter `len`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: CRC32 IEEE 0xEDB88320 expuesto: el oráculo y los consumidores pueden verificar integridad sin reimplementarlo.

Source: `modules/gsave/src/gsave.h`.

## `gscene`

### Headers

- `modules/gscene/src/gscene.h`

#### Public types

- `GSCCacheEntry`
- `GSCConfig`
- `GSCEventFn`
- `GSCEventType`
- `GSCGestureDirection`
- `GSCGestureResult`
- `GSCInterp`
- `GSCKey`
- `GSCNode`
- `GSCNodeDef`
- `GSCNodeFlags`
- `GSCNodeId`
- `GSCPredictFn`
- `GSCRRender`
- `GSCRect`
- `GSCRedraw`
- `GSCResult`
- `GSCStats`
- `GSCTrack`
- `GSCTrackDef`
- `GSCTrackId`
- `GSCTrackProperty`
- `GSCTransform`
- `GSCTransition`
- `GSCTransitionDef`
- `GSCTransitionId`
- `GSCTransitionSample`
- `GSCTransitionType`
- `GSCUiCamera`
- `GSCUiProjectedVertex`
- `GSCUiQuad`
- `GSCWorld`

#### Public macros and constants

- `GSCENE_VERSION`
- `GSC_INVALID_NODE`
- `GSC_INVALID_TRACK`
- `GSC_INVALID_TRANSITION`
- `GSC_MAX_CACHE`
- `GSC_MAX_GESTURE_STROKES`
- `GSC_MAX_KEYS`
- `GSC_MAX_NAME`
- `GSC_MAX_NODES`
- `GSC_MAX_PREDICT`
- `GSC_MAX_REDRAW`
- `GSC_MAX_TRACKS`
- `GSC_MAX_TRANSITIONS`
- `GSC_UI_QUAD_MAX_SEGMENTS`
- `GSC_UI_QUAD_MAX_VERTICES`

#### Functions

##### `GSC_Init`

```c
GSCResult GSC_Init(GSCWorld* w, const GSCConfig* cfg);
```

Initializes the module or object.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `cfg` (`const GSCConfig* cfg`): Configuration values.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Ciclo de vida: GSCWorld es del host; Init no allocate ni libera.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Shutdown`

```c
void GSC_Shutdown(GSCWorld* w);
```

Releases resources held by the module or object.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetError`

```c
GSCResult GSC_GetError(const GSCWorld* w);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetStats`

```c
const GSCStats* GSC_GetStats(const GSCWorld* w);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `const GSCStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_AddNode`

```c
GSCNodeId GSC_AddNode(GSCWorld* w, const GSCNodeDef* def);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `def` (`const GSCNodeDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: IDs con generación: un ID viejo nunca valida un slot reutilizado.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_DestroyNode`

```c
GSCResult GSC_DestroyNode(GSCWorld* w, GSCNodeId id);
```

Public operation `Destroy Node`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_NodeAlive`

```c
bool GSC_NodeAlive(const GSCWorld* w, GSCNodeId id);
```

Public operation `Node Alive`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_NodeCount`

```c
uint32_t GSC_NodeCount(const GSCWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_NodeAt`

```c
GSCNodeId GSC_NodeAt(const GSCWorld* w, uint32_t index);
```

Public operation `Node At`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `index` (`uint32_t index`): Item index.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_NodeName`

```c
const char* GSC_NodeName(const GSCWorld* w, GSCNodeId id);
```

Public operation `Node Name`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_NodeParent`

```c
GSCNodeId GSC_NodeParent(const GSCWorld* w, GSCNodeId id);
```

Public operation `Node Parent`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_IdentityTransform`

```c
GSCTransform GSC_IdentityTransform(void);
```

Public operation `Identity Transform`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GSCTransform`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Transform2D`

```c
GSCTransform GSC_Transform2D(float x, float y, float rot_z, float scale_xy);
```

Public operation `Transform2 D`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `rot_z` (`float rot_z`): Parameter `rot_z`; see the header contract.
- `scale_xy` (`float scale_xy`): Parameter `scale_xy`; see the header contract.

**Returns:**

- `GSCTransform`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetLocal`

```c
GSCResult GSC_SetLocal(GSCWorld* w, GSCNodeId id, const GSCTransform* t);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `t` (`const GSCTransform* t`): Parameter `t`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetLocal`

```c
GSCResult GSC_GetLocal(const GSCWorld* w, GSCNodeId id, GSCTransform* out);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `out` (`GSCTransform* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetWorld`

```c
GSCResult GSC_GetWorld(const GSCWorld* w, GSCNodeId id, GSCTransform* out);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `out` (`GSCTransform* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetWorldMatrix`

```c
GSCResult GSC_GetWorldMatrix(const GSCWorld* w, GSCNodeId id, GM_Mat4* out);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetInverseWorld`

```c
GSCResult GSC_GetInverseWorld(const GSCWorld* w, GSCNodeId id, GM_Mat4* out);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `out` (`GM_Mat4* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetVisible`

```c
GSCResult GSC_SetVisible(GSCWorld* w, GSCNodeId id, bool visible);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `visible` (`bool visible`): Parameter `visible`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetFocusable`

```c
GSCResult GSC_SetFocusable(GSCWorld* w, GSCNodeId id, bool focusable);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `focusable` (`bool focusable`): Parameter `focusable`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetBounds`

```c
GSCResult GSC_SetBounds(GSCWorld* w, GSCNodeId id, GSCRect bounds);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `bounds` (`GSCRect bounds`): Parameter `bounds`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetAlpha`

```c
GSCResult GSC_SetAlpha(GSCWorld* w, GSCNodeId id, float alpha);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `alpha` (`float alpha`): Parameter `alpha`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetAsset`

```c
GSCResult GSC_SetAsset(GSCWorld* w, GSCNodeId id, uint32_t asset_id, uint32_t asset_version);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `asset_id` (`uint32_t asset_id`): Item identifier.
- `asset_version` (`uint32_t asset_version`): Parameter `asset_version`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Resolve`

```c
GSCResult GSC_Resolve(GSCWorld* w);
```

Public operation `Resolve`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: padres antes que hijos, una pasada

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Tick`

```c
void GSC_Tick(GSCWorld* w, double dt_shown, double dt_anim);
```

Advances the module by the supplied time step.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `dt_shown` (`double dt_shown`): Parameter `dt_shown`; see the header contract.
- `dt_anim` (`double dt_anim`): Parameter `dt_anim`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Dos relojes: dtShown gobierna transiciones/redraw; dtAnim gobierna tracks.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_ShownTime`

```c
double GSC_ShownTime(const GSCWorld* w);
```

Public operation `Shown Time`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_AnimTime`

```c
double GSC_AnimTime(const GSCWorld* w);
```

Public operation `Anim Time`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_ShowNode`

```c
GSCResult GSC_ShowNode(GSCWorld* w, GSCNodeId id, double st, double at);
```

Public operation `Show Node`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `st` (`double st`): Parameter `st`; see the header contract.
- `at` (`double at`): Parameter `at`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Render`

```c
const GSCRRender* GSC_Render(GSCWorld* w, GSCNodeId id, float width, float height, double st, double at);
```

Public operation `Render`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `width` (`float width`): Parameter `width`; see the header contract.
- `height` (`float height`): Parameter `height`; see the header contract.
- `st` (`double st`): Parameter `st`; see the header contract.
- `at` (`double at`): Parameter `at`; see the header contract.

**Returns:**

- `const GSCRRender*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Caché de render: misma node+dimensiones+bases+revisión = mismo entry.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Invalidate`

```c
GSCResult GSC_Invalidate(GSCWorld* w, GSCNodeId id);
```

Public operation `Invalidate`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_InvalidateAsset`

```c
GSCResult GSC_InvalidateAsset(GSCWorld* w, uint32_t asset_id, uint32_t new_version);
```

Public operation `Invalidate Asset`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `asset_id` (`uint32_t asset_id`): Item identifier.
- `new_version` (`uint32_t new_version`): Parameter `new_version`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Redraw`

```c
GSCResult GSC_Redraw(GSCWorld* w, GSCNodeId id, double delay);
```

Public operation `Redraw`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `delay` (`double delay`): Parameter `delay`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_PopRedraw`

```c
uint32_t GSC_PopRedraw(GSCWorld* w, GSCNodeId* out, uint32_t cap);
```

Public operation `Pop Redraw`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `out` (`GSCNodeId* out`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_AddTrack`

```c
GSCTrackId GSC_AddTrack(GSCWorld* w, const GSCTrackDef* def);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `def` (`const GSCTrackDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GSCTrackId`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Tracks ATL-like: keys copiadas; evaluate inmediato y en GSC_Tick.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_StopTrack`

```c
GSCResult GSC_StopTrack(GSCWorld* w, GSCTrackId id);
```

Stops the requested operation.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTrackId id`): Item identifier.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_PauseTrack`

```c
GSCResult GSC_PauseTrack(GSCWorld* w, GSCTrackId id, bool paused);
```

Public operation `Pause Track`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTrackId id`): Item identifier.
- `paused` (`bool paused`): Parameter `paused`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SeekTrack`

```c
GSCResult GSC_SeekTrack(GSCWorld* w, GSCTrackId id, double time);
```

Public operation `Seek Track`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTrackId id`): Item identifier.
- `time` (`double time`): Parameter `time`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_TrackActive`

```c
bool GSC_TrackActive(const GSCWorld* w, GSCTrackId id);
```

Public operation `Track Active`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTrackId id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_TrackValue`

```c
GSCResult GSC_TrackValue(const GSCWorld* w, GSCTrackId id, float out[4]);
```

Public operation `Track Value`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTrackId id`): Item identifier.
- `out` (`float out[4]`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Pick2D`

```c
GSCNodeId GSC_Pick2D(GSCWorld* w, float x, float y);
```

Public operation `Pick2 D`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Fokus y eventos: picking inverso z-order y coordenadas locales.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_PickRay`

```c
GSCNodeId GSC_PickRay(GSCWorld* w, const GM_Ray* ray);
```

Public operation `Pick Ray`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `ray` (`const GM_Ray* ray`): Parameter `ray`; see the header contract.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SendEvent`

```c
bool GSC_SendEvent(GSCWorld* w, GSCNodeId id, GSCEventType type, float x, float y);
```

Public operation `Send Event`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.
- `type` (`GSCEventType type`): Mode, kind, or flags.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Pointer`

```c
GSCNodeId GSC_Pointer(GSCWorld* w, float x, float y, bool pressed);
```

Public operation `Pointer`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `pressed` (`bool pressed`): Parameter `pressed`; see the header contract.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SetFocus`

```c
GSCResult GSC_SetFocus(GSCWorld* w, GSCNodeId id);
```

Sets the requested value or state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCNodeId id`): Item identifier.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GetFocus`

```c
GSCNodeId GSC_GetFocus(const GSCWorld* w);
```

Gets the requested value or state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_FocusOrdered`

```c
GSCResult GSC_FocusOrdered(GSCWorld* w, int delta);
```

Public operation `Focus Ordered`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `delta` (`int delta`): Time step or interval.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_FocusNearest`

```c
GSCResult GSC_FocusNearest(GSCWorld* w, float dx, float dy);
```

Public operation `Focus Nearest`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `dx` (`float dx`): Parameter `dx`; see the header contract.
- `dy` (`float dy`): Parameter `dy`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GestureStart`

```c
void GSC_GestureStart(GSCWorld* w, float x, float y);
```

Public operation `Gesture Start`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `void`: No return value.

> Header contract: Gestos de 8 direcciones, umbrales en píxeles.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GesturePoint`

```c
void GSC_GesturePoint(GSCWorld* w, float x, float y);
```

Public operation `Gesture Point`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `void`: No return value.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GestureFinish`

```c
GSCResult GSC_GestureFinish(GSCWorld* w, GSCGestureResult* out);
```

Public operation `Gesture Finish`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `out` (`GSCGestureResult* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_GestureCancel`

```c
void GSC_GestureCancel(GSCWorld* w);
```

Public operation `Gesture Cancel`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_StartTransition`

```c
GSCTransitionId GSC_StartTransition(GSCWorld* w, const GSCTransitionDef* def);
```

Public operation `Start Transition`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `def` (`const GSCTransitionDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `GSCTransitionId`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Transiciones old/new: el backend consume pesos y render de ambos roots.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_StopTransition`

```c
GSCResult GSC_StopTransition(GSCWorld* w, GSCTransitionId id);
```

Stops the requested operation.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTransitionId id`): Item identifier.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_TransitionSample`

```c
GSCResult GSC_TransitionSample(const GSCWorld* w, GSCTransitionId id, GSCTransitionSample* out);
```

Public operation `Transition Sample`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTransitionId id`): Item identifier.
- `out` (`GSCTransitionSample* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_TransitionRender`

```c
GSCResult GSC_TransitionRender(GSCWorld* w, GSCTransitionId id, float width, float height, const GSCRRender** old_render, const GSCRRender** new_render);
```

Public operation `Transition Render`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `id` (`GSCTransitionId id`): Item identifier.
- `width` (`float width`): Parameter `width`; see the header contract.
- `height` (`float height`): Parameter `height`; see the header contract.
- `old_render` (`const GSCRRender** old_render`): Parameter `old_render`; see the header contract.
- `new_render` (`const GSCRRender** new_render`): Parameter `new_render`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_SnapshotSize`

```c
size_t GSC_SnapshotSize(const GSCWorld* w);
```

Captures a snapshot of the requested state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `size_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Snapshot de estado vivo (no de definiciones/callbacks): bytes deterministas.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Snapshot`

```c
GSCResult GSC_Snapshot(const GSCWorld* w, uint8_t* out, size_t cap);
```

Captures a snapshot of the requested state.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `out` (`uint8_t* out`): Output or data buffer.
- `cap` (`size_t cap`): Count, capacity, or limit.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Restore`

```c
GSCResult GSC_Restore(GSCWorld* w, const uint8_t* data, size_t len);
```

Restores the requested state.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `data` (`const uint8_t* data`): Output or data buffer.
- `len` (`size_t len`): Parameter `len`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSC_Predict`

```c
uint32_t GSC_Predict(GSCWorld* w, GSCPredictFn fn, void* userdata);
```

Public operation `Predict`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `fn` (`GSCPredictFn fn`): Parameter `fn`; see the header contract.
- `userdata` (`void* userdata`): Parameter `userdata`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadInit`

```c
GSCResult GSCUiQuadInit(GSCUiQuad* quad, GSCNodeId node, GSCRect bounds, uint32_t segments);
```

Public operation `GSCUi Quad Init`; see the header contract for exact behavior.

**Args:**

- `quad` (`GSCUiQuad* quad`): Parameter `quad`; see the header contract.
- `node` (`GSCNodeId node`): Parameter `node`; see the header contract.
- `bounds` (`GSCRect bounds`): Parameter `bounds`; see the header contract.
- `segments` (`uint32_t segments`): Parameter `segments`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadSpawn`

```c
GSCNodeId GSCUiQuadSpawn(GSCWorld* w, const GSCNodeDef* def, uint32_t segments, GSCUiQuad* quad);
```

Public operation `GSCUi Quad Spawn`; see the header contract for exact behavior.

**Args:**

- `w` (`GSCWorld* w`): Parameter `w`; see the header contract.
- `def` (`const GSCNodeDef* def`): Parameter `def`; see the header contract.
- `segments` (`uint32_t segments`): Parameter `segments`; see the header contract.
- `quad` (`GSCUiQuad* quad`): Parameter `quad`; see the header contract.

**Returns:**

- `GSCNodeId`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadSetVertex`

```c
GSCResult GSCUiQuadSetVertex(GSCUiQuad* quad, uint32_t col, uint32_t row, GM_Vec3 position);
```

Public operation `GSCUi Quad Set Vertex`; see the header contract for exact behavior.

**Args:**

- `quad` (`GSCUiQuad* quad`): Parameter `quad`; see the header contract.
- `col` (`uint32_t col`): Parameter `col`; see the header contract.
- `row` (`uint32_t row`): Parameter `row`; see the header contract.
- `position` (`GM_Vec3 position`): Parameter `position`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadGetVertex`

```c
GSCResult GSCUiQuadGetVertex(const GSCUiQuad* quad, uint32_t col, uint32_t row, GM_Vec3* out);
```

Public operation `GSCUi Quad Get Vertex`; see the header contract for exact behavior.

**Args:**

- `quad` (`const GSCUiQuad* quad`): Parameter `quad`; see the header contract.
- `col` (`uint32_t col`): Parameter `col`; see the header contract.
- `row` (`uint32_t row`): Parameter `row`; see the header contract.
- `out` (`GM_Vec3* out`): Output or data buffer.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadReset`

```c
void GSCUiQuadReset(GSCUiQuad* quad);
```

Public operation `GSCUi Quad Reset`; see the header contract for exact behavior.

**Args:**

- `quad` (`GSCUiQuad* quad`): Parameter `quad`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadVertexCount`

```c
uint32_t GSCUiQuadVertexCount(const GSCUiQuad* quad);
```

Returns the number of tracked items.

**Args:**

- `quad` (`const GSCUiQuad* quad`): Parameter `quad`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadTriangleCount`

```c
uint32_t GSCUiQuadTriangleCount(const GSCUiQuad* quad);
```

Returns the number of tracked items.

**Args:**

- `quad` (`const GSCUiQuad* quad`): Parameter `quad`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadTriangle`

```c
GSCResult GSCUiQuadTriangle(const GSCUiQuad* quad, uint32_t triangle, uint32_t indices[3]);
```

Public operation `GSCUi Quad Triangle`; see the header contract for exact behavior.

**Args:**

- `quad` (`const GSCUiQuad* quad`): Parameter `quad`; see the header contract.
- `triangle` (`uint32_t triangle`): Parameter `triangle`; see the header contract.
- `indices` (`uint32_t indices[3]`): Parameter `indices`; see the header contract.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

##### `GSCUiQuadProject`

```c
GSCResult GSCUiQuadProject(const GSCWorld* w, const GSCUiQuad* quad, const GSCUiCamera* camera, uint32_t width, uint32_t height, GSCUiProjectedVertex* out, uint32_t* count);
```

Public operation `GSCUi Quad Project`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSCWorld* w`): Parameter `w`; see the header contract.
- `quad` (`const GSCUiQuad* quad`): Parameter `quad`; see the header contract.
- `camera` (`const GSCUiCamera* camera`): Parameter `camera`; see the header contract.
- `width` (`uint32_t width`): Parameter `width`; see the header contract.
- `height` (`uint32_t height`): Parameter `height`; see the header contract.
- `out` (`GSCUiProjectedVertex* out`): Output or data buffer.
- `count` (`uint32_t* count`): Count, capacity, or limit.

**Returns:**

- `GSCResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gscene/src/gscene.h`.

## `gscript`

### Headers

- `modules/gscript/src/gscript.h`
- `modules/gscript/src/gscript_world.h`

#### Public types

- `GSCR`
- `GSCRW_Slot`
- `GSCR_PrintFn`

#### Public macros and constants

- `GSCRIPT_VERSION`
- `GSCRW_VERSION`

#### Functions

##### `GSCR_New`

```c
GSCR* GSCR_New(GSCR_PrintFn print_fn, void* user);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `print_fn` (`GSCR_PrintFn print_fn`): Parameter `print_fn`; see the header contract.
- `user` (`void* user`): Parameter `user`; see the header contract.

**Returns:**

- `GSCR*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Crea el estado sandbox. NULL print_fn = print descartado.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_Free`

```c
void GSCR_Free(GSCR* s);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_RegisterFn`

```c
int GSCR_RegisterFn(GSCR* s, const char* name, lua_CFunction fn);
```

Public operation `Register Fn`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `fn` (`lua_CFunction fn`): Parameter `fn`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Registra una función C GLOBAL (nombre simple, p.ej. "motor.mover" no: para tablas usa GSCR_Table). 0 = OK.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_Table`

```c
int GSCR_Table(GSCR* s, const char* name, const luaL_Reg* fns);
```

Public operation `Table`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `fns` (`const luaL_Reg* fns`): Parameter `fns`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Crea una tabla global con funciones C (patrón luaL_Reg, NULL-terminal).

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_DoString`

```c
int GSCR_DoString(GSCR* s, const char* chunk, char* err, size_t err_cap);
```

Public operation `Do String`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `chunk` (`const char* chunk`): Parameter `chunk`; see the header contract.
- `err` (`char* err`): Parameter `err`; see the header contract.
- `err_cap` (`size_t err_cap`): Parameter `err_cap`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Ejecuta un chunk (string o fichero). 0 = OK; -1 = error de sintaxis o de ejecución: err lleva mensaje + traceback; el estado queda usable.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_DoFile`

```c
int GSCR_DoFile(GSCR* s, const char* path, char* err, size_t err_cap);
```

Public operation `Do File`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `path` (`const char* path`): File path or name.
- `err` (`char* err`): Parameter `err`; see the header contract.
- `err_cap` (`size_t err_cap`): Parameter `err_cap`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_Call`

```c
int GSCR_Call(GSCR* s, const char* fn, const double* args, int nargs, double* rets, int ret_cap, int* ret_n, char* err, size_t err_cap);
```

Public operation `Call`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `fn` (`const char* fn`): Parameter `fn`; see the header contract.
- `args` (`const double* args`): Parameter `args`; see the header contract.
- `nargs` (`int nargs`): Parameter `nargs`; see the header contract.
- `rets` (`double* rets`): Parameter `rets`; see the header contract.
- `ret_cap` (`int ret_cap`): Parameter `ret_cap`; see the header contract.
- `ret_n` (`int* ret_n`): Parameter `ret_n`; see the header contract.
- `err` (`char* err`): Parameter `err`; see the header contract.
- `err_cap` (`size_t err_cap`): Parameter `err_cap`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Llama la función global fn(args...). Los resultados double van a rets (hasta ret_cap; *ret_n = cuántos hubo). 0 = OK, -1 = error de ejecución (err con traceback), -2 = fn no existe o no es función.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_GetNumber`

```c
int GSCR_GetNumber(GSCR* s, const char* name, double* out);
```

Gets the requested value or state.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `out` (`double* out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Lee un global numérico: 0 = OK, -1 = ausente o no numérico.

Source: `modules/gscript/src/gscript.h`.

##### `GSCR_Lua`

```c
lua_State* GSCR_Lua(GSCR* s);
```

Public operation `Lua`; see the header contract for exact behavior.

**Args:**

- `s` (`GSCR* s`): Parameter `s`; see the header contract.

**Returns:**

- `lua_State*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Escape hatch documentado: el host puede usar la API de Lua directamente (respetando el sandbox: nada de abrir io/os).

Source: `modules/gscript/src/gscript.h`.

## `gsprite`

### Headers

- `modules/gsprite/src/gsb.h`
- `modules/gsprite/src/gsb_raylib.h`

#### Public types

- `GSB_Batch`
- `GSB_Batcher`
- `GSB_RaylibGhost`
- `GSB_Sprite`

#### Public macros and constants

- `GSB_MAX_LAYERS`
- `GSB_MAX_SPRITES`
- `GSB_MAX_TEXTURES`
- `GSB_VERSION`

#### Functions

##### `GSB_Init`

```c
void GSB_Init(GSB_Batcher *b);
```

Initializes the module or object.

**Args:**

- `b` (`GSB_Batcher *b`): Parameter `b`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Inicializa (max efectivo = GSB_MAX_SPRITES).

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_Begin`

```c
void GSB_Begin(GSB_Batcher *b);
```

Begins the requested operation.

**Args:**

- `b` (`GSB_Batcher *b`): Parameter `b`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Descarta los sprites del frame anterior y arma lotes nuevos.

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_Add`

```c
int GSB_Add(GSB_Batcher *b, const GSB_Sprite *s);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `b` (`GSB_Batcher *b`): Parameter `b`; see the header contract.
- `s` (`const GSB_Sprite *s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Añade un sprite al frame. Devuelve su índice de inserción, -1 si lleno o argumentos malos. No ordena: End lo hace una sola vez.

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_End`

```c
void GSB_End(GSB_Batcher *b);
```

Ends the requested operation.

**Args:**

- `b` (`GSB_Batcher *b`): Parameter `b`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Ordena (capa asc, textura asc, inserción asc — estable, counting sort O(n)) y arma los lotes contiguos. Idempotente por frame.

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_BatchCount`

```c
int GSB_BatchCount(const GSB_Batcher *b);
```

Returns the number of tracked items.

**Args:**

- `b` (`const GSB_Batcher *b`): Parameter `b`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Número de lotes y acceso por índice (NULL si fuera de rango).

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_BatchAt`

```c
const GSB_Batch * GSB_BatchAt(const GSB_Batcher *b, int i);
```

Public operation `Batch At`; see the header contract for exact behavior.

**Args:**

- `b` (`const GSB_Batcher *b`): Parameter `b`; see the header contract.
- `i` (`int i`): Item index.

**Returns:**

- `const GSB_Batch *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gsprite/src/gsb.h`.

##### `GSB_SpriteAt`

```c
const GSB_Sprite * GSB_SpriteAt(const GSB_Batcher *b, int orderedIdx);
```

Public operation `Sprite At`; see the header contract for exact behavior.

**Args:**

- `b` (`const GSB_Batcher *b`): Parameter `b`; see the header contract.
- `orderedIdx` (`int orderedIdx`): Parameter `orderedIdx`; see the header contract.

**Returns:**

- `const GSB_Sprite *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Sprite en posición ORDENADA del último End (para dibujar en orden).

Source: `modules/gsprite/src/gsb.h`.

## `gstream`

### Headers

- `modules/gstream/src/gstream.h`

#### Public types

- `GSTCamera`
- `GSTConfig`
- `GSTSection`
- `GSTSectionDesc`
- `GSTWorld`

#### Public macros and constants

- `GSTREAM_VERSION`
- `GST_MAX_LODS`

#### Functions

##### `GST_New`

```c
GSTWorld* GST_New(const GSTConfig* cfg);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GSTConfig* cfg`): Configuration values.

**Returns:**

- `GSTWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

##### `GST_Free`

```c
void GST_Free(GSTWorld* w);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gstream/src/gstream.h`.

##### `GST_AddSection`

```c
GSTSection* GST_AddSection(GSTWorld* w, const GSTSectionDesc* d);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GSTWorld* w`): Parameter `w`; see the header contract.
- `d` (`const GSTSectionDesc* d`): Parameter `d`; see the header contract.

**Returns:**

- `GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

##### `GST_RemoveSection`

```c
void GST_RemoveSection(GSTWorld* w, GSTSection* s);
```

Removes the requested item.

**Args:**

- `w` (`GSTWorld* w`): Parameter `w`; see the header contract.
- `s` (`GSTSection* s`): Parameter `s`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: swap-remove

Source: `modules/gstream/src/gstream.h`.

##### `GST_SectionCount`

```c
uint32_t GST_SectionCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gstream/src/gstream.h`.

##### `GST_SectionAt`

```c
GSTSection* GST_SectionAt(GSTWorld* w, uint32_t i);
```

Public operation `Section At`; see the header contract for exact behavior.

**Args:**

- `w` (`GSTWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: índice vivo actual

Source: `modules/gstream/src/gstream.h`.

##### `GST_Tick`

```c
void GST_Tick(GSTWorld* w, const GSTCamera* cam);
```

Advances the module by the supplied time step.

**Args:**

- `w` (`GSTWorld* w`): Parameter `w`; see the header contract.
- `cam` (`const GSTCamera* cam`): Parameter `cam`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: el tick del director: una llamada por frame con la cámara

Source: `modules/gstream/src/gstream.h`.

##### `GST_VisibleCount`

```c
uint32_t GST_VisibleCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gstream/src/gstream.h`.

##### `GST_VisibleAt`

```c
const GSTSection* GST_VisibleAt(const GSTWorld* w, uint32_t i);
```

Public operation `Visible At`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

##### `GST_LoadedCount`

```c
uint32_t GST_LoadedCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gstream/src/gstream.h`.

##### `GST_JustLoadedCount`

```c
uint32_t GST_JustLoadedCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: este tick

Source: `modules/gstream/src/gstream.h`.

##### `GST_JustLoadedAt`

```c
const GSTSection* GST_JustLoadedAt(const GSTWorld* w, uint32_t i);
```

Public operation `Just Loaded At`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

##### `GST_JustUnloadedCount`

```c
uint32_t GST_JustUnloadedCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: este tick

Source: `modules/gstream/src/gstream.h`.

##### `GST_JustUnloadedAt`

```c
const GSTSection* GST_JustUnloadedAt(const GSTWorld* w, uint32_t i);
```

Public operation `Just Unloaded At`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

##### `GST_SectionDist`

```c
float GST_SectionDist(const GSTWorld* w, const GSTSection* s);
```

Public operation `Section Dist`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.
- `s` (`const GSTSection* s`): Parameter `s`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: distancia de la cámara al AABB de la sección (0 si dentro)

Source: `modules/gstream/src/gstream.h`.

##### `GST_IoLeft`

```c
uint32_t GST_IoLeft(const GSTWorld* w);
```

Public operation `Io Left`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: F0: presupuesto de IO y cola (orden de PRIORIDAD, no de llegada)

Source: `modules/gstream/src/gstream.h`.

##### `GST_QueueCount`

```c
uint32_t GST_QueueCount(const GSTWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gstream/src/gstream.h`.

##### `GST_QueueAt`

```c
const GSTSection* GST_QueueAt(const GSTWorld* w, uint32_t i);
```

Public operation `Queue At`; see the header contract for exact behavior.

**Args:**

- `w` (`const GSTWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `const GSTSection*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gstream/src/gstream.h`.

## `gtest`

### Headers

- `modules/gtest/src/gtest.h`

#### Public types

- `GTFuzzFn`
- `GTTester`

#### Functions

##### `GT_New`

```c
GTTester* GT_New(const char* name);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `GTTester*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Free`

```c
void GT_Free(GTTester* t);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Check`

```c
void GT_Check(GTTester* t, bool cond, const char* fmt, ...);
```

Public operation `Check`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `cond` (`bool cond`): Parameter `cond`; see the header contract.
- `fmt` (`const char* fmt`): Parameter `fmt`; see the header contract.
- `arg4` (`...`): Parameter `arg4`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: genérico: fmt estilo printf describe qué se esperaba

Source: `modules/gtest/src/gtest.h`.

##### `GT_CheckEqU64`

```c
void GT_CheckEqU64(GTTester* t, uint64_t got, uint64_t want, const char* message);
```

Public operation `Check Eq U64`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `got` (`uint64_t got`): Parameter `got`; see the header contract.
- `want` (`uint64_t want`): Parameter `want`; see the header contract.
- `message` (`const char* message`): Parameter `message`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtest/src/gtest.h`.

##### `GT_CheckEqI64`

```c
void GT_CheckEqI64(GTTester* t, int64_t got, int64_t want, const char* message);
```

Public operation `Check Eq I64`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `got` (`int64_t got`): Parameter `got`; see the header contract.
- `want` (`int64_t want`): Parameter `want`; see the header contract.
- `message` (`const char* message`): Parameter `message`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtest/src/gtest.h`.

##### `GT_CheckEqF64`

```c
void GT_CheckEqF64(GTTester* t, double got, double want, double eps, const char* message);
```

Public operation `Check Eq F64`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `got` (`double got`): Parameter `got`; see the header contract.
- `want` (`double want`): Parameter `want`; see the header contract.
- `eps` (`double eps`): Parameter `eps`; see the header contract.
- `message` (`const char* message`): Parameter `message`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: near SOLO para float y SIEMPRE con eps explícito

Source: `modules/gtest/src/gtest.h`.

##### `GT_CheckBytes`

```c
void GT_CheckBytes(GTTester* t, const void* got, const void* want, size_t n, const char* message);
```

Public operation `Check Bytes`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `got` (`const void* got`): Parameter `got`; see the header contract.
- `want` (`const void* want`): Parameter `want`; see the header contract.
- `n` (`size_t n`): Count, capacity, or limit.
- `message` (`const char* message`): Parameter `message`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: memcmp exacto byte a byte

Source: `modules/gtest/src/gtest.h`.

##### `GT_Golden`

```c
void GT_Golden(GTTester* t, const char* path, const void* data, size_t n);
```

Public operation `Golden`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `path` (`const char* path`): File path or name.
- `data` (`const void* data`): Output or data buffer.
- `n` (`size_t n`): Count, capacity, or limit.

**Returns:**

- `void`: No return value.

> Header contract: GT_UPDATE_GOLDEN=1 en el entorno: escribe el archivo y pasa. Sin la variable: compara byte a byte; difiere = fallo con el primer offset divergente.

Source: `modules/gtest/src/gtest.h`.

##### `GT_GoldenText`

```c
void GT_GoldenText(GTTester* t, const char* path, const char* text);
```

Public operation `Golden Text`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `path` (`const char* path`): File path or name.
- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: mismo protocolo para reportes de texto (sin NUL final en la comparación: se compara lo emitido)

Source: `modules/gtest/src/gtest.h`.

##### `GT_Fuzz`

```c
void GT_Fuzz(GTTester* t, const char* name, uint32_t seed, uint32_t iteraciones, GTFuzzFn fn, void* ud);
```

Public operation `Fuzz`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.
- `iteraciones` (`uint32_t iteraciones`): Parameter `iteraciones`; see the header contract.
- `fn` (`GTFuzzFn fn`): Parameter `fn`; see the header contract.
- `ud` (`void* ud`): Parameter `ud`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtest/src/gtest.h`.

##### `GT_NowMs`

```c
double GT_NowMs(void);
```

Public operation `Now Ms`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: SOLO para medir (CLOCK_MONOTONIC); jamás en la lógica verificada.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Budget`

```c
void GT_Budget(GTTester* t, const char* name, double measured_ms, double limite_ms);
```

Public operation `Budget`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `measured_ms` (`double measured_ms`): Parameter `measured_ms`; see the header contract.
- `limite_ms` (`double limite_ms`): Parameter `limite_ms`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: medido > limite => check fallido (el presupuesto es un test).

Source: `modules/gtest/src/gtest.h`.

##### `GT_Hash`

```c
uint64_t GT_Hash(const void* data, size_t n);
```

Public operation `Hash`; see the header contract for exact behavior.

**Args:**

- `data` (`const void* data`): Output or data buffer.
- `n` (`size_t n`): Count, capacity, or limit.

**Returns:**

- `uint64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: FNV-1a 64: hash del estado serializado de una run; dos runs con el mismo hash y mismo tamaño son la misma run a efectos de la casa.

Source: `modules/gtest/src/gtest.h`.

##### `GT_CheckEqHash`

```c
void GT_CheckEqHash(GTTester* t, uint64_t h1, uint64_t h2, const char* message);
```

Public operation `Check Eq Hash`; see the header contract for exact behavior.

**Args:**

- `t` (`GTTester* t`): Parameter `t`; see the header contract.
- `h1` (`uint64_t h1`): Parameter `h1`; see the header contract.
- `h2` (`uint64_t h2`): Parameter `h2`; see the header contract.
- `message` (`const char* message`): Parameter `message`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Passed`

```c
uint32_t GT_Passed(const GTTester* t);
```

Public operation `Passed`; see the header contract for exact behavior.

**Args:**

- `t` (`const GTTester* t`): Parameter `t`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Failed`

```c
uint32_t GT_Failed(const GTTester* t);
```

Public operation `Failed`; see the header contract for exact behavior.

**Args:**

- `t` (`const GTTester* t`): Parameter `t`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtest/src/gtest.h`.

##### `GT_Summary`

```c
void GT_Summary(const GTTester* t);
```

Public operation `Summary`; see the header contract for exact behavior.

**Args:**

- `t` (`const GTTester* t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: línea canónica del reporte unificado: "<nombre>: <passed> checks, <failed> fallos"

Source: `modules/gtest/src/gtest.h`.

##### `GT_ExitCode`

```c
int GT_ExitCode(const GTTester* t);
```

Public operation `Exit Code`; see the header contract for exact behavior.

**Args:**

- `t` (`const GTTester* t`): Parameter `t`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 verde, 1 con fallos

Source: `modules/gtest/src/gtest.h`.

## `gtiles`

### Headers

- `modules/gtiles/src/gtiles.h`
- `modules/gtiles/src/gtiles_tiled.h`

#### Public types

- `GTLConfig`
- `GTLQuad`
- `GTLRect`
- `GTLRegion`
- `GTLStats`
- `GTLTile`
- `GTLWorld`

#### Public macros and constants

- `GTLD1_MAGIC`
- `GTL_BLOCK_X`
- `GTL_BLOCK_Y`
- `GTL_EMPTY`
- `GTL_FLIP_V`
- `GTL_MAX_ANIM`
- `GTL_MAX_TILES`
- `GTL_REGION`
- `GTL_ROT90`

#### Functions

##### `GTL_New`

```c
GTLWorld* GTL_New(const GTLConfig* cfg);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GTLConfig* cfg`): Configuration values.

**Returns:**

- `GTLWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Free`

```c
void GTL_Free(GTLWorld* w);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_AddTile`

```c
uint16_t GTL_AddTile(GTLWorld* w, int16_t atlasX, int16_t atlasY);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `atlasX` (`int16_t atlasX`): Parameter `atlasX`; see the header contract.
- `atlasY` (`int16_t atlasY`): Parameter `atlasY`; see the header contract.

**Returns:**

- `uint16_t`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Tile`

```c
const GTLTile* GTL_Tile(GTLWorld* w, uint16_t tile);
```

Public operation `Tile`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.

**Returns:**

- `const GTLTile*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SetSolid`

```c
void GTL_SetSolid(GTLWorld* w, uint16_t tile, bool solid, bool oneWay);
```

Sets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `solid` (`bool solid`): Item identifier.
- `oneWay` (`bool oneWay`): Parameter `oneWay`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SetCustom`

```c
void GTL_SetCustom(GTLWorld* w, uint16_t tile, int32_t custom);
```

Sets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `custom` (`int32_t custom`): Parameter `custom`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SetTerrain`

```c
void GTL_SetTerrain(GTLWorld* w, uint16_t tile, uint8_t terrain, uint8_t pattern);
```

Sets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `terrain` (`uint8_t terrain`): Parameter `terrain`; see the header contract.
- `pattern` (`uint8_t pattern`): Parameter `pattern`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SetAnim`

```c
void GTL_SetAnim(GTLWorld* w, uint16_t tile, float fps, const uint16_t* frames, uint8_t count);
```

Sets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `fps` (`float fps`): Parameter `fps`; see the header contract.
- `frames` (`const uint16_t* frames`): Parameter `frames`; see the header contract.
- `count` (`uint8_t count`): Count, capacity, or limit.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SetTile`

```c
void GTL_SetTile(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y, uint16_t tile, uint8_t mask);
```

Sets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x` (`uint16_t x`): X coordinate.
- `y` (`uint16_t y`): Y coordinate.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `mask` (`uint8_t mask`): Parameter `mask`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_TileAt`

```c
uint16_t GTL_TileAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
```

Public operation `Tile At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x` (`uint16_t x`): X coordinate.
- `y` (`uint16_t y`): Y coordinate.

**Returns:**

- `uint16_t`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_MaskAt`

```c
uint8_t GTL_MaskAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
```

Public operation `Mask At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x` (`uint16_t x`): X coordinate.
- `y` (`uint16_t y`): Y coordinate.

**Returns:**

- `uint8_t`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Fill`

```c
void GTL_Fill(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t tile, uint8_t mask);
```

Public operation `Fill`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x0` (`uint16_t x0`): Parameter `x0`; see the header contract.
- `y0` (`uint16_t y0`): Parameter `y0`; see the header contract.
- `x1` (`uint16_t x1`): Parameter `x1`; see the header contract.
- `y1` (`uint16_t y1`): Parameter `y1`; see the header contract.
- `tile` (`uint16_t tile`): Parameter `tile`; see the header contract.
- `mask` (`uint8_t mask`): Parameter `mask`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Autotile`

```c
int GTL_Autotile(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t terrain);
```

Public operation `Autotile`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x0` (`uint16_t x0`): Parameter `x0`; see the header contract.
- `y0` (`uint16_t y0`): Parameter `y0`; see the header contract.
- `x1` (`uint16_t x1`): Parameter `x1`; see the header contract.
- `y1` (`uint16_t y1`): Parameter `y1`; see the header contract.
- `terrain` (`uint8_t terrain`): Parameter `terrain`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: autotiling: rellena el rect con tiles del terreno dado; cada celda elige el tile cuyo `pattern` casa con los vecinos (fuera del mapa = casa, para bordes sin costura). Devuelve celdas pintadas.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SolidAt`

```c
bool GTL_SolidAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
```

Public operation `Solid At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x` (`uint16_t x`): X coordinate.
- `y` (`uint16_t y`): Y coordinate.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_OneWayAt`

```c
bool GTL_OneWayAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y);
```

Public operation `One Way At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `x` (`uint16_t x`): X coordinate.
- `y` (`uint16_t y`): Y coordinate.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_SolidRect`

```c
bool GTL_SolidRect(GTLWorld* w, uint8_t layer, const GTLRect* r);
```

Public operation `Solid Rect`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `r` (`const GTLRect* r`): Parameter `r`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: ¿algún tile sólido solapa este rect del MUNDO (píxeles)?

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_QuerySolids`

```c
int GTL_QuerySolids(GTLWorld* w, uint8_t layer, const GTLRect* r, GTLRect* out, int max);
```

Public operation `Query Solids`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `r` (`const GTLRect* r`): Parameter `r`; see the header contract.
- `out` (`GTLRect* out`): Output or data buffer.
- `max` (`int max`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: AABBs de los tiles sólidos solapados (recorrido fila a fila).

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_OneWayRect`

```c
bool GTL_OneWayRect(GTLWorld* w, uint8_t layer, const GTLRect* r);
```

Public operation `One Way Rect`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `r` (`const GTLRect* r`): Parameter `r`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: ¿algún tile ONE-WAY solapa este rect del MUNDO (píxeles)?

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_MoveBox`

```c
uint8_t GTL_MoveBox(GTLWorld* w, uint8_t layer, const GTLRect* r, float dx, float dy, float* outX, float* outY);
```

Public operation `Move Box`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `r` (`const GTLRect* r`): Parameter `r`; see the header contract.
- `dx` (`float dx`): Parameter `dx`; see the header contract.
- `dy` (`float dy`): Parameter `dy`; see the header contract.
- `outX` (`float* outX`): Output parameter.
- `outY` (`float* outY`): Output parameter.

**Returns:**

- `uint8_t`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Movimiento de caja con resolución POR EJES (v0.2), determinista: primero X y luego Y (orden fijo); un eje bloqueado conserva su posición y se marca en el retorno (GTL_BLOCK_X / GTL_BLOCK_Y). NO recorta al mapa: fuera de mapa no hay sólidos (lo decide el host). one-way NO bloquea aquí (es aterrizaje, lo decide el host). Posición final sin penetrar en *outX/*outY (si no son NULL).

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Cull`

```c
int GTL_Cull(GTLWorld* w, uint8_t layer, const GTLRect* view, double time, GTLQuad* out, int max);
```

Public operation `Cull`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `layer` (`uint8_t layer`): Parameter `layer`; see the header contract.
- `view` (`const GTLRect* view`): Parameter `view`; see the header contract.
- `time` (`double time`): Parameter `time`; see the header contract.
- `out` (`GTLQuad* out`): Output or data buffer.
- `max` (`int max`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Culling por cámara: quads VISIBLES de la capa, fila a fila. `time` (s) resuelve el frame de animación. Devuelve cuántos escribió.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Save`

```c
int GTL_Save(const GTLWorld* w, void* buf, uint32_t cap, uint32_t* sizeOut);
```

Saves state to the supplied destination.

**Args:**

- `w` (`const GTLWorld* w`): Parameter `w`; see the header contract.
- `buf` (`void* buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.
- `sizeOut` (`uint32_t* sizeOut`): Parameter `sizeOut`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Formato GTLD1 (little-endian, sin padding): cabecera con la config y el número de tiles usados, definiciones del tileset (solo las usadas) y celdas tile+mask por capa, fila a fila. GTL_Load exige un mundo con la MISMA config (mapW/mapH/layerCount) y sobreescribe tileset y celdas; deja las regiones limpias. 0 = ok, -1 = args, -2 = buffer pequeño, -3 = tamaño/formato inválido.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_Load`

```c
int GTL_Load(GTLWorld* w, const void* buf, uint32_t size);
```

Loads state from the supplied source.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `buf` (`const void* buf`): Output or data buffer.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_DirtyRegions`

```c
int GTL_DirtyRegions(GTLWorld* w, GTLRegion* out, int max);
```

Public operation `Dirty Regions`; see the header contract for exact behavior.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `out` (`GTLRegion* out`): Output or data buffer.
- `max` (`int max`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_ClearDirty`

```c
void GTL_ClearDirty(GTLWorld* w);
```

Clears the requested state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_GetStats`

```c
void GTL_GetStats(GTLWorld* w, GTLStats* out);
```

Gets the requested value or state.

**Args:**

- `w` (`GTLWorld* w`): Parameter `w`; see the header contract.
- `out` (`GTLStats* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/gtiles/src/gtiles.h`.

##### `GTL_FromTiledJson`

```c
GTLWorld* GTL_FromTiledJson(const char* text, size_t len, char* err, size_t errcap);
```

Public operation `From Tiled Json`; see the header contract for exact behavior.

**Args:**

- `text` (`const char* text`): Parameter `text`; see the header contract.
- `len` (`size_t len`): Parameter `len`; see the header contract.
- `err` (`char* err`): Parameter `err`; see the header contract.
- `errcap` (`size_t errcap`): Parameter `errcap`; see the header contract.

**Returns:**

- `GTLWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Parsea un mapa JSON exportado por Tiled (formato .tmj/.json) y construye un GTLWorld equivalente: capas tilelayer (gids + flips mapeados a las máscaras del módulo), tileset → tiles locales con coords de atlas calculadas (margin/spacing/columns) y propiedades "solid"/"oneway". Solo se toma el PRIMER tileset (contrato: una textura por mundo); los objectgroup/imagelayer se descartan. Sin I/O: el host

Source: `modules/gtiles/src/gtiles_tiled.h`.

## `gtime`

### Headers

- `modules/gtime/src/gtime.h`

#### Public types

- `GTMCallback`
- `GTMConfig`
- `GTMEase`
- `GTMStats`
- `GTMWorld`

#### Public macros and constants

- `GTM_ALARM_SLOTS`
- `GTM_MAX_LAYERS`

#### Functions

##### `GTM_New`

```c
GTMWorld* GTM_New(const GTMConfig* cfg);
```

Public operation `New`; see the header contract for exact behavior.

**Args:**

- `cfg` (`const GTMConfig* cfg`): Configuration values.

**Returns:**

- `GTMWorld*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_Free`

```c
void GTM_Free(GTMWorld* w);
```

Public operation `Free`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_Tick`

```c
void GTM_Tick(GTMWorld* w, double realDt);
```

Advances the module by the supplied time step.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `realDt` (`double realDt`): Parameter `realDt`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Un frame: recibe el tiempo real transcurrido (s, >=0). Avanza el acumulador de pasos fijos y alimenta capas, timers, alarms y tweens.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TickCount`

```c
uint64_t GTM_TickCount(GTMWorld* w);
```

Advances the module by the supplied time step.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: pasos fijos consumidos

Source: `modules/gtime/src/gtime.h`.

##### `GTM_Time`

```c
double GTM_Time(GTMWorld* w);
```

Public operation `Time`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: tiempo de juego (pasos*fixedDt)

Source: `modules/gtime/src/gtime.h`.

##### `GTM_RealTime`

```c
double GTM_RealTime(GTMWorld* w);
```

Public operation `Real Time`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: tiempo real acumulado

Source: `modules/gtime/src/gtime.h`.

##### `GTM_StepsThisFrame`

```c
uint32_t GTM_StepsThisFrame(GTMWorld* w);
```

Public operation `Steps This Frame`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_Alpha`

```c
double GTM_Alpha(GTMWorld* w);
```

Public operation `Alpha`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: interpolación del frame 0..1

Source: `modules/gtime/src/gtime.h`.

##### `GTM_FixedDt`

```c
double GTM_FixedDt(GTMWorld* w);
```

Public operation `Fixed Dt`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_SetTimeScale`

```c
void GTM_SetTimeScale(GTMWorld* w, double scale);
```

Sets the requested value or state.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `scale` (`double scale`): Parameter `scale`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: = capa master

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimeScale`

```c
double GTM_TimeScale(GTMWorld* w);
```

Public operation `Time Scale`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_AddLayer`

```c
int GTM_AddLayer(GTMWorld* w, const char* name, double scale);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.
- `scale` (`double scale`): Parameter `scale`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: La capa 0 ("master") existe siempre: su escala ES la escala global. El resto son capas con escala propia (0 = congelada, 2 = doble, etc.).

Source: `modules/gtime/src/gtime.h`.

##### `GTM_LayerByName`

```c
int GTM_LayerByName(GTMWorld* w, const char* name);
```

Public operation `Layer By Name`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no existe

Source: `modules/gtime/src/gtime.h`.

##### `GTM_SetLayerScale`

```c
void GTM_SetLayerScale(GTMWorld* w, int layer, double scale);
```

Sets the requested value or state.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `scale` (`double scale`): Parameter `scale`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_LayerScale`

```c
double GTM_LayerScale(GTMWorld* w, int layer);
```

Public operation `Layer Scale`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_SetLayerPaused`

```c
bool GTM_SetLayerPaused(GTMWorld* w, int layer, bool paused);
```

Sets the requested value or state.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `paused` (`bool paused`): Parameter `paused`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Pausa POR CAPA (v0.2): una capa pausada no avanza su tiempo continuo ni sus timers, alarms ni tweens; el reloj maestro y el resto de capas siguen. La capa 0 (maestra) no se puede pausar (es el paso fijo). Determinista; false si args malos.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_LayerPaused`

```c
bool GTM_LayerPaused(GTMWorld* w, int layer);
```

Public operation `Layer Paused`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_LayerTime`

```c
double GTM_LayerTime(GTMWorld* w, int layer);
```

Public operation `Layer Time`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: tiempo continuo de capa

Source: `modules/gtime/src/gtime.h`.

##### `GTM_LayerName`

```c
const char* GTM_LayerName(GTMWorld* w, int layer);
```

Public operation `Layer Name`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerStart`

```c
uint32_t GTM_TimerStart(GTMWorld* w, int layer, double seconds, int32_t repeats);
```

Public operation `Timer Start`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `seconds` (`double seconds`): Parameter `seconds`; see the header contract.
- `repeats` (`int32_t repeats`): Parameter `repeats`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerActive`

```c
bool GTM_TimerActive(GTMWorld* w, uint32_t handle);
```

Public operation `Timer Active`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerRemaining`

```c
double GTM_TimerRemaining(GTMWorld* w, uint32_t handle);
```

Public operation `Timer Remaining`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerDuration`

```c
double GTM_TimerDuration(GTMWorld* w, uint32_t handle);
```

Public operation `Timer Duration`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerRepeats`

```c
int32_t GTM_TimerRepeats(GTMWorld* w, uint32_t handle);
```

Public operation `Timer Repeats`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `int32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerCancel`

```c
void GTM_TimerCancel(GTMWorld* w, uint32_t handle);
```

Public operation `Timer Cancel`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimerSetCallback`

```c
void GTM_TimerSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);
```

Public operation `Timer Set Callback`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `h` (`uint32_t h`): Parameter `h`; see the header contract.
- `cb` (`GTMCallback cb`): Parameter `cb`; see the header contract.
- `ud` (`void* ud`): Parameter `ud`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimersFiredCount`

```c
uint32_t GTM_TimersFiredCount(GTMWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Disparos de ESTE frame (lista del tick, como las listas de gstream).

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TimersFiredAt`

```c
uint32_t GTM_TimersFiredAt(GTMWorld* w, uint32_t i);
```

Public operation `Timers Fired At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_AlarmSet`

```c
bool GTM_AlarmSet(GTMWorld* w, uint32_t owner, int slot, double seconds);
```

Public operation `Alarm Set`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `owner` (`uint32_t owner`): Parameter `owner`; see the header contract.
- `slot` (`int slot`): Parameter `slot`; see the header contract.
- `seconds` (`double seconds`): Parameter `seconds`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: Banco de alarmas por dueño (entidad), estilo GameMaker: 8 slots, segundos < 0 o set con valor <= 0 = apagada. Consumen la capa master.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_AlarmRemaining`

```c
double GTM_AlarmRemaining(GTMWorld* w, uint32_t owner, int slot);
```

Public operation `Alarm Remaining`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `owner` (`uint32_t owner`): Parameter `owner`; see the header contract.
- `slot` (`int slot`): Parameter `slot`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: -1 off

Source: `modules/gtime/src/gtime.h`.

##### `GTM_AlarmFired`

```c
bool GTM_AlarmFired(GTMWorld* w, uint32_t owner, int slot);
```

Public operation `Alarm Fired`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `owner` (`uint32_t owner`): Parameter `owner`; see the header contract.
- `slot` (`int slot`): Parameter `slot`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: frame

Source: `modules/gtime/src/gtime.h`.

##### `GTM_AlarmFiredMask`

```c
uint8_t GTM_AlarmFiredMask(GTMWorld* w, uint32_t owner);
```

Public operation `Alarm Fired Mask`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `owner` (`uint32_t owner`): Parameter `owner`; see the header contract.

**Returns:**

- `uint8_t`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: frame

Source: `modules/gtime/src/gtime.h`.

##### `GTM_Ease`

```c
double GTM_Ease(GTMEase e, double t);
```

Public operation `Ease`; see the header contract for exact behavior.

**Args:**

- `e` (`GTMEase e`): Parameter `e`; see the header contract.
- `t` (`double t`): Parameter `t`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: Función de easing pura: f(0)=0, f(1)=1 salvo back/elastic (overshoot).

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenStart`

```c
uint32_t GTM_TweenStart(GTMWorld* w, int layer, double from, double to, double seconds, GTMEase ease);
```

Public operation `Tween Start`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `layer` (`int layer`): Parameter `layer`; see the header contract.
- `from` (`double from`): Parameter `from`; see the header contract.
- `to` (`double to`): Parameter `to`; see the header contract.
- `seconds` (`double seconds`): Parameter `seconds`; see the header contract.
- `ease` (`GTMEase ease`): Parameter `ease`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenActive`

```c
bool GTM_TweenActive(GTMWorld* w, uint32_t handle);
```

Public operation `Tween Active`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenValue`

```c
double GTM_TweenValue(GTMWorld* w, uint32_t handle);
```

Public operation `Tween Value`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenBind`

```c
void GTM_TweenBind(GTMWorld* w, uint32_t handle, float* target);
```

Public operation `Tween Bind`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.
- `target` (`float* target`): Parameter `target`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenCancel`

```c
void GTM_TweenCancel(GTMWorld* w, uint32_t handle);
```

Public operation `Tween Cancel`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `handle` (`uint32_t handle`): Parameter `handle`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweenSetCallback`

```c
void GTM_TweenSetCallback(GTMWorld* w, uint32_t h, GTMCallback cb, void* ud);
```

Public operation `Tween Set Callback`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `h` (`uint32_t h`): Parameter `h`; see the header contract.
- `cb` (`GTMCallback cb`): Parameter `cb`; see the header contract.
- `ud` (`void* ud`): Parameter `ud`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweensFinishedCount`

```c
uint32_t GTM_TweensFinishedCount(GTMWorld* w);
```

Returns the number of tracked items.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_TweensFinishedAt`

```c
uint32_t GTM_TweensFinishedAt(GTMWorld* w, uint32_t i);
```

Public operation `Tweens Finished At`; see the header contract for exact behavior.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `i` (`uint32_t i`): Item index.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gtime/src/gtime.h`.

##### `GTM_GetStats`

```c
void GTM_GetStats(GTMWorld* w, GTMStats* out);
```

Gets the requested value or state.

**Args:**

- `w` (`GTMWorld* w`): Parameter `w`; see the header contract.
- `out` (`GTMStats* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/gtime/src/gtime.h`.

## `gui`

### Headers

- `modules/gui/src/gui.h`
- `modules/gui/src/gui_sdf.h`

#### Public types

- `GUICanvas3D`
- `GUIConfig`
- `GUIDef`
- `GUIEase`
- `GUIFont`
- `GUILine`
- `GUIRect`
- `GUIResult`
- `GUISdfFn`
- `GUIStats`
- `GUIVec3`

#### Public macros and constants

- `GUI_MAX_KEY`
- `GUI_VERSION`

#### Functions

##### `GUI_Init`

```c
GUIResult GUI_Init(const GUIConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GUIConfig* cfg`): Configuration values.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_Shutdown`

```c
void GUI_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gui/src/gui.h`.

##### `GUI_Define`

```c
int GUI_Define(const GUIDef* def);
```

Public operation `Define`; see the header contract for exact behavior.

**Args:**

- `def` (`const GUIDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1 (GUI_GetError)

Source: `modules/gui/src/gui.h`.

##### `GUI_DefineAll`

```c
int GUI_DefineAll(const GUIDef* defs, int n);
```

Public operation `Define All`; see the header contract for exact behavior.

**Args:**

- `defs` (`const GUIDef* defs`): Parameter `defs`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: primer id o -1

Source: `modules/gui/src/gui.h`.

##### `GUI_Id`

```c
int GUI_Id(const char* name);
```

Public operation `Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no declarado

Source: `modules/gui/src/gui.h`.

##### `GUI_Name`

```c
const char* GUI_Name(int id);
```

Public operation `Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gui/src/gui.h`.

##### `GUI_Parent`

```c
int GUI_Parent(int id);
```

Public operation `Parent`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gui/src/gui.h`.

##### `GUI_Count`

```c
int GUI_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gui/src/gui.h`.

##### `GUI_Rect`

```c
GUIRect GUI_Rect(int id);
```

Public operation `Rect`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `GUIRect`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: rect resuelto; {0} si mal id

Source: `modules/gui/src/gui.h`.

##### `GUI_SetVisible`

```c
GUIResult GUI_SetVisible(int id, bool visible);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `visible` (`bool visible`): Parameter `visible`; see the header contract.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_Visible`

```c
bool GUI_Visible(int id);
```

Public operation `Visible`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gui/src/gui.h`.

##### `GUI_Resolve`

```c
void GUI_Resolve(float viewportW, float viewportH);
```

Public operation `Resolve`; see the header contract for exact behavior.

**Args:**

- `viewportW` (`float viewportW`): Parameter `viewportW`; see the header contract.
- `viewportH` (`float viewportH`): Parameter `viewportH`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: UNA pasada de padres a hijos. Raíces relativas al viewport (pantalla).

Source: `modules/gui/src/gui.h`.

##### `GUI_Pointer`

```c
void GUI_Pointer(float x, float y, bool pressed);
```

Public operation `Pointer`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `pressed` (`bool pressed`): Parameter `pressed`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gui/src/gui.h`.

##### `GUI_Tick`

```c
void GUI_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: tweens + estado de hover/click

Source: `modules/gui/src/gui.h`.

##### `GUI_Hover`

```c
bool GUI_Hover(const char* name);
```

Public operation `Hover`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: el puntero está encima (visible)

Source: `modules/gui/src/gui.h`.

##### `GUI_Down`

```c
bool GUI_Down(const char* name);
```

Public operation `Down`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: hover + botón apretado

Source: `modules/gui/src/gui.h`.

##### `GUI_Clicked`

```c
bool GUI_Clicked(const char* name);
```

Public operation `Clicked`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: hover + click de este frame

Source: `modules/gui/src/gui.h`.

##### `GUI_NineSlice`

```c
int GUI_NineSlice(GUIRect r, float border, GUIRect out[9]);
```

Public operation `Nine Slice`; see the header contract for exact behavior.

**Args:**

- `r` (`GUIRect r`): Parameter `r`; see the header contract.
- `border` (`float border`): Parameter `border`; see the header contract.
- `out` (`GUIRect out[9]`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 9 rects destino: esquinas fijas, bordes estirados, centro estirado. out debe caber 9; devuelve 9 o 0 si border inválido.

Source: `modules/gui/src/gui.h`.

##### `GUI_AtlasRect`

```c
GUIRect GUI_AtlasRect(int cols, int rows, int i);
```

Public operation `Atlas Rect`; see the header contract for exact behavior.

**Args:**

- `cols` (`int cols`): Parameter `cols`; see the header contract.
- `rows` (`int rows`): Parameter `rows`; see the header contract.
- `i` (`int i`): Item index.

**Returns:**

- `GUIRect`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: UV normalizado del índice i en una rejilla cols×rows del atlas.

Source: `modules/gui/src/gui.h`.

##### `GUI_SetFont`

```c
void GUI_SetFont(const GUIFont* f);
```

Sets the requested value or state.

**Args:**

- `f` (`const GUIFont* f`): Parameter `f`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: NULL = fuente por defecto monospace

Source: `modules/gui/src/gui.h`.

##### `GUI_MeasureText`

```c
float GUI_MeasureText(const char* s, float* outHeight);
```

Public operation `Measure Text`; see the header contract for exact behavior.

**Args:**

- `s` (`const char* s`): Parameter `s`; see the header contract.
- `outHeight` (`float* outHeight`): Output parameter.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: ancho en px

Source: `modules/gui/src/gui.h`.

##### `GUI_WrapText`

```c
int GUI_WrapText(const char* s, float maxW, GUILine* outLines, int cap);
```

Public operation `Wrap Text`; see the header contract for exact behavior.

**Args:**

- `s` (`const char* s`): Parameter `s`; see the header contract.
- `maxW` (`float maxW`): Parameter `maxW`; see the header contract.
- `outLines` (`GUILine* outLines`): Output parameter.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Parte por palabras respetando '\n' y maxW. outLines puede ser NULL para solo contar. Devuelve el número de líneas (o -1 si no hay fuente).

Source: `modules/gui/src/gui.h`.

##### `GUI_Ease`

```c
float GUI_Ease(GUIEase e, float t);
```

Public operation `Ease`; see the header contract for exact behavior.

**Args:**

- `e` (`GUIEase e`): Parameter `e`; see the header contract.
- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: t 0..1 -> 0..1

Source: `modules/gui/src/gui.h`.

##### `GUI_Tween`

```c
int GUI_Tween(float from, float to, float durSec, GUIEase e);
```

Public operation `Tween`; see the header contract for exact behavior.

**Args:**

- `from` (`float from`): Parameter `from`; see the header contract.
- `to` (`float to`): Parameter `to`; see the header contract.
- `durSec` (`float durSec`): Parameter `durSec`; see the header contract.
- `e` (`GUIEase e`): Parameter `e`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1

Source: `modules/gui/src/gui.h`.

##### `GUI_TweenValue`

```c
float GUI_TweenValue(int tweenId);
```

Public operation `Tween Value`; see the header contract for exact behavior.

**Args:**

- `tweenId` (`int tweenId`): Item identifier.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: valor interpolado (avanza en Tick)

Source: `modules/gui/src/gui.h`.

##### `GUI_TweenDone`

```c
bool GUI_TweenDone(int tweenId);
```

Public operation `Tween Done`; see the header contract for exact behavior.

**Args:**

- `tweenId` (`int tweenId`): Item identifier.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gui/src/gui.h`.

##### `GUI_TweenKill`

```c
GUIResult GUI_TweenKill(int tweenId);
```

Public operation `Tween Kill`; see the header contract for exact behavior.

**Args:**

- `tweenId` (`int tweenId`): Item identifier.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_PlaneTransform`

```c
void GUI_PlaneTransform(int index, float t, float* outOffsetX, float* outScale);
```

Public operation `Plane Transform`; see the header contract for exact behavior.

**Args:**

- `index` (`int index`): Item index.
- `t` (`float t`): Parameter `t`; see the header contract.
- `outOffsetX` (`float* outOffsetX`): Output parameter.
- `outScale` (`float* outScale`): Output parameter.

**Returns:**

- `void`: No return value.

> Header contract: Plan apilado index: durante una transición t (0..1), la capa `index` (0 = delante) se desplaza y escala con perspectiva falsa.

Source: `modules/gui/src/gui.h`.

##### `GUI_PushClip`

```c
GUIResult GUI_PushClip(GUIRect r);
```

Public operation `Push Clip`; see the header contract for exact behavior.

**Args:**

- `r` (`GUIRect r`): Parameter `r`; see the header contract.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: intersecta con el clip actual

Source: `modules/gui/src/gui.h`.

##### `GUI_PopClip`

```c
GUIResult GUI_PopClip(void);
```

Public operation `Pop Clip`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_ClipRect`

```c
GUIRect GUI_ClipRect(void);
```

Public operation `Clip Rect`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GUIRect`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: clip vigente (viewport si vacía)

Source: `modules/gui/src/gui.h`.

##### `GUI_Canvas3DProject`

```c
GUIVec3 GUI_Canvas3DProject(const GUICanvas3D* c, float px, float py);
```

Public operation `Canvas3 DProject`; see the header contract for exact behavior.

**Args:**

- `c` (`const GUICanvas3D* c`): Parameter `c`; see the header contract.
- `px` (`float px`): Parameter `px`; see the header contract.
- `py` (`float py`): Parameter `py`; see the header contract.

**Returns:**

- `GUIVec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_Canvas3DUnproject`

```c
bool GUI_Canvas3DUnproject(const GUICanvas3D* c, GUIVec3 world, float* outPx, float* outPy);
```

Public operation `Canvas3 DUnproject`; see the header contract for exact behavior.

**Args:**

- `c` (`const GUICanvas3D* c`): Parameter `c`; see the header contract.
- `world` (`GUIVec3 world`): Parameter `world`; see the header contract.
- `outPx` (`float* outPx`): Output parameter.
- `outPy` (`float* outPy`): Output parameter.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/gui/src/gui.h`.

##### `GUI_LocAdd`

```c
GUIResult GUI_LocAdd(const char* locale, const char* clave, const char* text);
```

Public operation `Loc Add`; see the header contract for exact behavior.

**Args:**

- `locale` (`const char* locale`): Parameter `locale`; see the header contract.
- `clave` (`const char* clave`): Parameter `clave`; see the header contract.
- `text` (`const char* text`): Parameter `text`; see the header contract.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_LocSet`

```c
GUIResult GUI_LocSet(const char* locale);
```

Public operation `Loc Set`; see the header contract for exact behavior.

**Args:**

- `locale` (`const char* locale`): Parameter `locale`; see the header contract.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: NULL = defecto

Source: `modules/gui/src/gui.h`.

##### `GUI_Loc`

```c
const char* GUI_Loc(const char* clave);
```

Public operation `Loc`; see the header contract for exact behavior.

**Args:**

- `clave` (`const char* clave`): Parameter `clave`; see the header contract.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: fallback al defecto

Source: `modules/gui/src/gui.h`.

##### `GUI_LocMissing`

```c
uint32_t GUI_LocMissing(void);
```

Public operation `Loc Missing`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gui/src/gui.h`.

##### `GUI_GetError`

```c
GUIResult GUI_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `GUIResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gui/src/gui.h`.

##### `GUI_GetStats`

```c
const GUIStats* GUI_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GUIStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gui/src/gui.h`.

##### `GUISdfRaster`

```c
int GUISdfRaster(uint32_t size, const float color[3], float glowRate, GUISdfFn sdf, void *ctx, uint8_t *outRgba, uint32_t cap);
```

Public operation `GUISdf Raster`; see the header contract for exact behavior.

**Args:**

- `size` (`uint32_t size`): Parameter `size`; see the header contract.
- `color` (`const float color[3]`): Parameter `color`; see the header contract.
- `glowRate` (`float glowRate`): Parameter `glowRate`; see the header contract.
- `sdf` (`GUISdfFn sdf`): Parameter `sdf`; see the header contract.
- `ctx` (`void *ctx`): Parameter `ctx`; see the header contract.
- `outRgba` (`uint8_t *outRgba`): Output parameter.
- `cap` (`uint32_t cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: size 1..256; cap >= size*size*4. Devuelve 0 en éxito, -1 en error. No escribe nada si el buffer es insuficiente o los argumentos son inválidos. Mismo SDF + color + glowRate → mismos bytes.

Source: `modules/gui/src/gui_sdf.h`.

## `gvfx`

### Headers

- `modules/gvfx/src/gvfx.h`

#### Public types

- `GVColor`
- `GVDecal`
- `GVDecalView`
- `GVFlash`
- `GVFlashView`
- `GVFx`
- `GVTrail`
- `GVTrailView`
- `GVView`

#### Public macros and constants

- `GV_MAX_DECALS`
- `GV_MAX_FLASHES`
- `GV_MAX_TRAILS`
- `GV_TRAIL_POINTS`

#### Functions

##### `GV_Init`

```c
int GV_Init(GVFx* fx);
```

Initializes the module or object.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_Clear`

```c
void GV_Clear(GVFx* fx);
```

Clears the requested state.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_Decal`

```c
int GV_Decal(GVFx* fx, const float pos[3], const float normal[3], float size, GVColor color, float ttl);
```

Public operation `Decal`; see the header contract for exact behavior.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.
- `normal` (`const float normal[3]`): Parameter `normal`; see the header contract.
- `size` (`float size`): Parameter `size`; see the header contract.
- `color` (`GVColor color`): Parameter `color`; see the header contract.
- `ttl` (`float ttl`): Parameter `ttl`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 ok | -1 error (nulos, ttl/size/radio ≤ 0, cola llena). Sin efecto parcial en error.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_Flash`

```c
int GV_Flash(GVFx* fx, const float pos[3], float radius, GVColor color, float ttl);
```

Public operation `Flash`; see the header contract for exact behavior.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`GVColor color`): Parameter `color`; see the header contract.
- `ttl` (`float ttl`): Parameter `ttl`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_TrailPoint`

```c
int GV_TrailPoint(GVFx* fx, uint32_t id, const float pos[3], float ttl);
```

Public operation `Trail Point`; see the header contract for exact behavior.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.
- `id` (`uint32_t id`): Item identifier.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.
- `ttl` (`float ttl`): Parameter `ttl`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_Tick`

```c
int GV_Tick(GVFx* fx, float dt);
```

Advances the module by the supplied time step.

**Args:**

- `fx` (`GVFx* fx`): Parameter `fx`; see the header contract.
- `dt` (`float dt`): Time step or interval.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Envejece y compacta estable (orden de supervivientes intacto). dt < 0 = -1 sin efecto; dt = 0 válido.

Source: `modules/gvfx/src/gvfx.h`.

##### `GV_View`

```c
void GV_View(const GVFx* fx, GVView* out);
```

Public operation `View`; see the header contract for exact behavior.

**Args:**

- `fx` (`const GVFx* fx`): Parameter `fx`; see the header contract.
- `out` (`GVView* out`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: Solo lectura; deriva alpha/intensidad con las fórmulas canónicas.

Source: `modules/gvfx/src/gvfx.h`.

## `gworld`

### Headers

- `modules/gworld/src/gworld.h`

#### Public types

- `GWCompType`
- `GWConfig`
- `GWEntity`
- `GWResult`
- `GWStats`

#### Public macros and constants

- `GWLD1_MAGIC`
- `GWLD2_MAGIC`
- `GWORLD_VERSION`
- `GW_ALIVE_NO`

#### Functions

##### `GW_Init`

```c
int GW_Init(const GWConfig *cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GWConfig *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Vida del mundo

Source: `modules/gworld/src/gworld.h`.

##### `GW_Shutdown`

```c
void GW_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/gworld/src/gworld.h`.

##### `GW_RegisterType`

```c
int GW_RegisterType(const GWCompType *t);
```

Public operation `Register Type`; see the header contract for exact behavior.

**Args:**

- `t` (`const GWCompType *t`): Parameter `t`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id >= 0 o error

Source: `modules/gworld/src/gworld.h`.

##### `GW_Spawn`

```c
GWEntity GW_Spawn(void);
```

Public operation `Spawn`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: 0 si mundo lleno

Source: `modules/gworld/src/gworld.h`.

##### `GW_Destroy`

```c
int GW_Destroy(GWEntity e);
```

Public operation `Destroy`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: lápida; OK / NOT_FOUND

Source: `modules/gworld/src/gworld.h`.

##### `GW_Alive`

```c
int GW_Alive(GWEntity e);
```

Public operation `Alive`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gworld/src/gworld.h`.

##### `GW_Generation`

```c
uint32_t GW_Generation(GWEntity e);
```

Public operation `Generation`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gworld/src/gworld.h`.

##### `GW_Attach`

```c
int GW_Attach(GWEntity e, int typeId, const void *data);
```

Public operation `Attach`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.
- `typeId` (`int typeId`): Item identifier.
- `data` (`const void *data`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: data opcional si slotSize=0

Source: `modules/gworld/src/gworld.h`.

##### `GW_Detach`

```c
int GW_Detach(GWEntity e, int typeId);
```

Public operation `Detach`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.
- `typeId` (`int typeId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/gworld/src/gworld.h`.

##### `GW_Get`

```c
void * GW_Get(GWEntity e, int typeId);
```

Gets the requested value or state.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.
- `typeId` (`int typeId`): Item identifier.

**Returns:**

- `void *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL si muerto o sin componente

Source: `modules/gworld/src/gworld.h`.

##### `GW_Has`

```c
int GW_Has(GWEntity e, int typeId);
```

Public operation `Has`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.
- `typeId` (`int typeId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 1/0, o <0 si handle malo

Source: `modules/gworld/src/gworld.h`.

##### `GW_QueryFirst`

```c
GWEntity GW_QueryFirst(int typeId);
```

Public operation `Query First`; see the header contract for exact behavior.

**Args:**

- `typeId` (`int typeId`): Item identifier.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Query por tipo: iteración en orden de índice (determinista). Uso: for (GWEntity e = GW_QueryFirst(t); e; e = GW_QueryNext(t, e))

Source: `modules/gworld/src/gworld.h`.

##### `GW_QueryNext`

```c
GWEntity GW_QueryNext(int typeId, GWEntity prev);
```

Public operation `Query Next`; see the header contract for exact behavior.

**Args:**

- `typeId` (`int typeId`): Item identifier.
- `prev` (`GWEntity prev`): Parameter `prev`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gworld/src/gworld.h`.

##### `GW_SetParent`

```c
int GW_SetParent(GWEntity e, GWEntity parent);
```

Sets the requested value or state.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.
- `parent` (`GWEntity parent`): Parameter `parent`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: OK/ARG/NOT_FOUND

Source: `modules/gworld/src/gworld.h`.

##### `GW_Parent`

```c
GWEntity GW_Parent(GWEntity e);
```

Public operation `Parent`; see the header contract for exact behavior.

**Args:**

- `e` (`GWEntity e`): Parameter `e`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: 0 = sin padre

Source: `modules/gworld/src/gworld.h`.

##### `GW_ChildFirst`

```c
GWEntity GW_ChildFirst(GWEntity parent);
```

Public operation `Child First`; see the header contract for exact behavior.

**Args:**

- `parent` (`GWEntity parent`): Parameter `parent`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: índice ascendente

Source: `modules/gworld/src/gworld.h`.

##### `GW_ChildNext`

```c
GWEntity GW_ChildNext(GWEntity parent, GWEntity prev);
```

Public operation `Child Next`; see the header contract for exact behavior.

**Args:**

- `parent` (`GWEntity parent`): Parameter `parent`; see the header contract.
- `prev` (`GWEntity prev`): Parameter `prev`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gworld/src/gworld.h`.

##### `GW_Query2First`

```c
GWEntity GW_Query2First(int typeIdA, int typeIdB);
```

Public operation `Query2 First`; see the header contract for exact behavior.

**Args:**

- `typeIdA` (`int typeIdA`): Parameter `typeIdA`; see the header contract.
- `typeIdB` (`int typeIdB`): Parameter `typeIdB`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Query multi-tipo (v0.3): intersección de DOS tipos, mismo orden determinista. typeIdB < 0 = solo A.

Source: `modules/gworld/src/gworld.h`.

##### `GW_Query2Next`

```c
GWEntity GW_Query2Next(int typeIdA, int typeIdB, GWEntity prev);
```

Public operation `Query2 Next`; see the header contract for exact behavior.

**Args:**

- `typeIdA` (`int typeIdA`): Parameter `typeIdA`; see the header contract.
- `typeIdB` (`int typeIdB`): Parameter `typeIdB`; see the header contract.
- `prev` (`GWEntity prev`): Parameter `prev`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gworld/src/gworld.h`.

##### `GW_QueryMaskFirst`

```c
GWEntity GW_QueryMaskFirst(uint32_t typeMask);
```

Public operation `Query Mask First`; see the header contract for exact behavior.

**Args:**

- `typeMask` (`uint32_t typeMask`): Parameter `typeMask`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Iterador por MÁSCARA de tipos (v0.5): entidades vivas con TODOS los tipos cuyo bit (typeId, 0..31) esté a 1 en typeMask, en índice ascendente (determinista). Máscara 0 o con un bit fuera de rango (>= tipos registrados) retorna 0 (sin resultados). Uso: for (GWEntity e = GW_QueryMaskFirst(m); e; e = GW_QueryMaskNext(m, e))

Source: `modules/gworld/src/gworld.h`.

##### `GW_QueryMaskNext`

```c
GWEntity GW_QueryMaskNext(uint32_t typeMask, GWEntity prev);
```

Public operation `Query Mask Next`; see the header contract for exact behavior.

**Args:**

- `typeMask` (`uint32_t typeMask`): Parameter `typeMask`; see the header contract.
- `prev` (`GWEntity prev`): Parameter `prev`; see the header contract.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/gworld/src/gworld.h`.

##### `GW_EntityAt`

```c
GWEntity GW_EntityAt(uint32_t index);
```

Public operation `Entity At`; see the header contract for exact behavior.

**Args:**

- `index` (`uint32_t index`): Item index.

**Returns:**

- `GWEntity`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: 0 si fuera de rango o muerta

Source: `modules/gworld/src/gworld.h`.

##### `GW_Save`

```c
int GW_Save(void *buf, uint32_t cap, uint32_t *sizeOut);
```

Saves state to the supplied destination.

**Args:**

- `buf` (`void *buf`): Output or data buffer.
- `cap` (`uint32_t cap`): Count, capacity, or limit.
- `sizeOut` (`uint32_t *sizeOut`): Parameter `sizeOut`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: OK o FULL

Source: `modules/gworld/src/gworld.h`.

##### `GW_Load`

```c
int GW_Load(const void *buf, uint32_t size);
```

Loads state from the supplied source.

**Args:**

- `buf` (`const void *buf`): Output or data buffer.
- `size` (`uint32_t size`): Parameter `size`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: OK o ARG

Source: `modules/gworld/src/gworld.h`.

##### `GW_Stats`

```c
const GWStats * GW_Stats(void);
```

Public operation `Stats`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const GWStats *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gworld/src/gworld.h`.

##### `GW_GetError`

```c
const char * GW_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const char *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/gworld/src/gworld.h`.

## `hooks`

### Headers

- `modules/hooks/src/hooks.h`

#### Public types

- `GHAttachDef`
- `GHConfig`
- `GHDef`
- `GHQuat`
- `GHResult`
- `GHScale`
- `GHSmooth`
- `GHStats`
- `GHTransform`
- `GHVec3`

#### Public macros and constants

- `GH_MAX_NAME`
- `HOOKS_VERSION`

#### Functions

##### `GH_Init`

```c
GHResult GH_Init(const GHConfig* cfg);
```

Initializes the module or object.

**Args:**

- `cfg` (`const GHConfig* cfg`): Configuration values.

**Returns:**

- `GHResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_Shutdown`

```c
void GH_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/hooks/src/hooks.h`.

##### `GH_Define`

```c
int GH_Define(const GHDef* def);
```

Public operation `Define`; see the header contract for exact behavior.

**Args:**

- `def` (`const GHDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1 (GH_GetError)

Source: `modules/hooks/src/hooks.h`.

##### `GH_DefineAll`

```c
int GH_DefineAll(const GHDef* defs, int n);
```

Public operation `Define All`; see the header contract for exact behavior.

**Args:**

- `defs` (`const GHDef* defs`): Parameter `defs`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: primer id o -1; define n

Source: `modules/hooks/src/hooks.h`.

##### `GH_Id`

```c
int GH_Id(const char* name);
```

Public operation `Id`; see the header contract for exact behavior.

**Args:**

- `name` (`const char* name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si no declarado

Source: `modules/hooks/src/hooks.h`.

##### `GH_Name`

```c
const char* GH_Name(int id);
```

Public operation `Name`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const char*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/hooks/src/hooks.h`.

##### `GH_Parent`

```c
int GH_Parent(int id);
```

Public operation `Parent`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si raíz

Source: `modules/hooks/src/hooks.h`.

##### `GH_Count`

```c
int GH_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/hooks/src/hooks.h`.

##### `GH_GetLocal`

```c
const GHTransform* GH_GetLocal(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const GHTransform*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Transformada LOCAL de un ancla (lectura y ajuste en caliente).

Source: `modules/hooks/src/hooks.h`.

##### `GH_SetLocal`

```c
GHResult GH_SetLocal(int id, const GHTransform* t);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `t` (`const GHTransform* t`): Parameter `t`; see the header contract.

**Returns:**

- `GHResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_SetHostTransform`

```c
GHResult GH_SetHostTransform(int hostId, const GHTransform* world);
```

Sets the requested value or state.

**Args:**

- `hostId` (`int hostId`): Item identifier.
- `world` (`const GHTransform* world`): Parameter `world`; see the header contract.

**Returns:**

- `GHResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Hospedadores (anclas raíz): el motor alimenta esto CADA FRAME, antes de GH_Resolve. Sin llamada, el hospedador queda en identidad.

Source: `modules/hooks/src/hooks.h`.

##### `GH_Attach`

```c
int GH_Attach(const GHAttachDef* def);
```

Public operation `Attach`; see the header contract for exact behavior.

**Args:**

- `def` (`const GHAttachDef* def`): Parameter `def`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id o -1 (GH_GetError)

Source: `modules/hooks/src/hooks.h`.

##### `GH_Detach`

```c
GHResult GH_Detach(int attachId);
```

Public operation `Detach`; see the header contract for exact behavior.

**Args:**

- `attachId` (`int attachId`): Item identifier.

**Returns:**

- `GHResult`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_AttachmentsOf`

```c
int GH_AttachmentsOf(int anchorId, int* outIds, int cap);
```

Public operation `Attachments Of`; see the header contract for exact behavior.

**Args:**

- `anchorId` (`int anchorId`): Item identifier.
- `outIds` (`int* outIds`): Output parameter.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: cuántos

Source: `modules/hooks/src/hooks.h`.

##### `GH_Resolve`

```c
void GH_Resolve(float deltaSeconds);
```

Public operation `Resolve`; see the header contract for exact behavior.

**Args:**

- `deltaSeconds` (`float deltaSeconds`): Parameter `deltaSeconds`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: UNA pasada por frame: anclas en orden de declaración (padres primero), luego acoplamientos (rígido exacto; smooth damp hacia su objetivo). Llamar DESPUÉS de alimentar los hospedadores. Coste O(n+m).

Source: `modules/hooks/src/hooks.h`.

##### `GH_GetWorld`

```c
const GHTransform* GH_GetWorld(int anchorId);
```

Gets the requested value or state.

**Args:**

- `anchorId` (`int anchorId`): Item identifier.

**Returns:**

- `const GHTransform*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: ancla

Source: `modules/hooks/src/hooks.h`.

##### `GH_GetAttachWorld`

```c
const GHTransform* GH_GetAttachWorld(int attachId);
```

Gets the requested value or state.

**Args:**

- `attachId` (`int attachId`): Item identifier.

**Returns:**

- `const GHTransform*`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: acoplamiento

Source: `modules/hooks/src/hooks.h`.

##### `GH_Get2D`

```c
void GH_Get2D(int anchorId, float* outX, float* outY, float* outRot, float* outScaleXY);
```

Gets the requested value or state.

**Args:**

- `anchorId` (`int anchorId`): Item identifier.
- `outX` (`float* outX`): Output parameter.
- `outY` (`float* outY`): Output parameter.
- `outRot` (`float* outRot`): Output parameter.
- `outScaleXY` (`float* outScaleXY`): Output parameter.

**Returns:**

- `void`: No return value.

> Header contract: Salida 2D del mismo núcleo: proyección plana (z ignorado, rotación Z, escala XY). outPos/outRot/outScale pueden ser NULL.

Source: `modules/hooks/src/hooks.h`.

##### `GH_QuatFromAxisAngle`

```c
GHQuat GH_QuatFromAxisAngle(GHVec3 axis, float rad);
```

Public operation `Quat From Axis Angle`; see the header contract for exact behavior.

**Args:**

- `axis` (`GHVec3 axis`): Parameter `axis`; see the header contract.
- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GHQuat`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Matemáticas públicas (por si otra capa las reutiliza).

Source: `modules/hooks/src/hooks.h`.

##### `GH_QuatMul`

```c
GHQuat GH_QuatMul(GHQuat a, GHQuat b);
```

Public operation `Quat Mul`; see the header contract for exact behavior.

**Args:**

- `a` (`GHQuat a`): Parameter `a`; see the header contract.
- `b` (`GHQuat b`): Parameter `b`; see the header contract.

**Returns:**

- `GHQuat`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_QuatRotate`

```c
GHVec3 GH_QuatRotate(GHQuat q, GHVec3 v);
```

Public operation `Quat Rotate`; see the header contract for exact behavior.

**Args:**

- `q` (`GHQuat q`): Parameter `q`; see the header contract.
- `v` (`GHVec3 v`): Parameter `v`; see the header contract.

**Returns:**

- `GHVec3`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_QuatFromZRot`

```c
GHQuat GH_QuatFromZRot(float rad);
```

Public operation `Quat From ZRot`; see the header contract for exact behavior.

**Args:**

- `rad` (`float rad`): Parameter `rad`; see the header contract.

**Returns:**

- `GHQuat`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/hooks/src/hooks.h`.

##### `GH_QuatToZRot`

```c
float GH_QuatToZRot(GHQuat q);
```

Public operation `Quat To ZRot`; see the header contract for exact behavior.

**Args:**

- `q` (`GHQuat q`): Parameter `q`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: componente Z en radianes

Source: `modules/hooks/src/hooks.h`.

##### `GH_GetError`

```c
GHResult GH_GetError(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `GHResult`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: último error (para id -1)

Source: `modules/hooks/src/hooks.h`.

##### `GH_GetStats`

```c
const GHStats* GH_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const GHStats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/hooks/src/hooks.h`.

## `particles`

### Headers

- `modules/particles/src/rlpt.h`
- `modules/particles/src/rlpt_raylib.h`

#### Public types

- `RLPT_Affector`
- `RLPT_Attractor`
- `RLPT_Emitter`
- `RLPT_Particle`
- `RLPT_Plane`
- `RLPT_RaylibGhost`

#### Public macros and constants

- `RLPT_FIXED_DT`
- `RLPT_MAX_AFFECTORS`
- `RLPT_MAX_ATTRACTORS`
- `RLPT_MAX_EMITTERS`
- `RLPT_MAX_PARTICLES`
- `RLPT_MAX_PLANES`

#### Functions

##### `RLPT_SetAffector`

```c
int RLPT_SetAffector(int emitter, int slot, const RLPT_Affector *a);
```

Sets the requested value or state.

**Args:**

- `emitter` (`int emitter`): Parameter `emitter`; see the header contract.
- `slot` (`int slot`): Parameter `slot`; see the header contract.
- `a` (`const RLPT_Affector *a`): Parameter `a`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: slot 0..RLPT_MAX_AFFECTORS-1; a = NULL limpia el slot. 0 = OK, -1 arg.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_AffectorCount`

```c
int RLPT_AffectorCount(int emitter);
```

Returns the number of tracked items.

**Args:**

- `emitter` (`int emitter`): Parameter `emitter`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 si el emisor no existe

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetPlane`

```c
int RLPT_SetPlane(int slot, const RLPT_Plane *pl);
```

Sets the requested value or state.

**Args:**

- `slot` (`int slot`): Parameter `slot`; see the header contract.
- `pl` (`const RLPT_Plane *pl`): Parameter `pl`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: NULL limpia; 0 = OK

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_PlaneCount`

```c
int RLPT_PlaneCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetAttractor`

```c
int RLPT_SetAttractor(int slot, const RLPT_Attractor *a);
```

Sets the requested value or state.

**Args:**

- `slot` (`int slot`): Parameter `slot`; see the header contract.
- `a` (`const RLPT_Attractor *a`): Parameter `a`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: slot 0..RLPT_MAX_ATTRACTORS-1; a = NULL desactiva el slot. 0 = OK.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_AttractorCount`

```c
int RLPT_AttractorCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Init`

```c
void RLPT_Init(unsigned seed);
```

Initializes the module or object.

**Args:**

- `seed` (`unsigned seed`): Random seed for deterministic behavior.

**Returns:**

- `void`: No return value.

> Header contract: semilla inyectable: determinismo

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Shutdown`

```c
void RLPT_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_AddEmitter`

```c
int RLPT_AddEmitter(const RLPT_Emitter *e);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `e` (`const RLPT_Emitter *e`): Parameter `e`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id >= 0, -1 si lleno

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_RemoveEmitter`

```c
void RLPT_RemoveEmitter(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetEmitterPos`

```c
void RLPT_SetEmitterPos(int id, const float pos[3]);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`const float pos[3]`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_EmitterCount`

```c
int RLPT_EmitterCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Burst`

```c
void RLPT_Burst(int id);
```

Public operation `Burst`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: emite e->burst ya (para impactos)

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Tick`

```c
void RLPT_Tick(float dt);
```

Advances the module by the supplied time step.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: mismo guion -> misma simulacion, sin importar como llegue el dt.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_ParticleCount`

```c
int RLPT_ParticleCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_GetParticle`

```c
const RLPT_Particle * RLPT_GetParticle(int i);
```

Gets the requested value or state.

**Args:**

- `i` (`int i`): Item index.

**Returns:**

- `const RLPT_Particle *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: NULL fuera de rango

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_ParticleT`

```c
float RLPT_ParticleT(const RLPT_Particle *p);
```

Public operation `Particle T`; see the header contract for exact behavior.

**Args:**

- `p` (`const RLPT_Particle *p`): Parameter `p`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: edad normalizada 0..1 y curvas evaluadas (por si el dibujo las quiere)

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_ParticleSize`

```c
void RLPT_ParticleSize(const RLPT_Particle *p, float *size);
```

Public operation `Particle Size`; see the header contract for exact behavior.

**Args:**

- `p` (`const RLPT_Particle *p`): Parameter `p`; see the header contract.
- `size` (`float *size`): Parameter `size`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_ParticleColor`

```c
void RLPT_ParticleColor(const RLPT_Particle *p, float rgba[4]);
```

Public operation `Particle Color`; see the header contract for exact behavior.

**Args:**

- `p` (`const RLPT_Particle *p`): Parameter `p`; see the header contract.
- `rgba` (`float rgba[4]`): Parameter `rgba`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetQuality`

```c
void RLPT_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..3 escala caudal y techo (25..100%)

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Quality`

```c
int RLPT_Quality(void);
```

Public operation `Quality`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetGlobalBudget`

```c
void RLPT_SetGlobalBudget(int maxParticles);
```

Sets the requested value or state.

**Args:**

- `maxParticles` (`int maxParticles`): Parameter `maxParticles`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: techo del pool vivo

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_LiveCount`

```c
int RLPT_LiveCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_SetDropped`

```c
void RLPT_SetDropped(int on);
```

Sets the requested value or state.

**Args:**

- `on` (`int on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: telemetria propia: cuenta descartes

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_Dropped`

```c
int RLPT_Dropped(void);
```

Public operation `Dropped`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_ReSeed`

```c
void RLPT_ReSeed(unsigned seed);
```

Public operation `Re Seed`; see the header contract for exact behavior.

**Args:**

- `seed` (`unsigned seed`): Random seed for deterministic behavior.

**Returns:**

- `void`: No return value.

> Header contract: determinismo: resembrar en marcha (../../../test/particles/)

Source: `modules/particles/src/rlpt.h`.

##### `RLPT_DebugState`

```c
int RLPT_DebugState(void *buf, int cap);
```

Public operation `Debug State`; see the header contract for exact behavior.

**Args:**

- `buf` (`void *buf`): Output or data buffer.
- `cap` (`int cap`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Devuelve bytes escritos, -1 si cap no alcanza. Solo verificacion.

Source: `modules/particles/src/rlpt.h`.

## `postfx`

### Headers

- `modules/postfx/src/rlp.h`
- `modules/postfx/src/rlp_raylib.h`
- `modules/postfx/src/rlpf.h`

#### Public types

- `RLPF_Hook`
- `RLPF_Res`
- `RLPF_Stats`
- `RLPF_ToneCfg`
- `RLPF_ToneCurve`
- `RLPP`
- `RLP_Eff`

#### Public macros and constants

- `RLPF_VERSION`
- `RLP_MAX_EFFECTS`

#### Functions

##### `RLP_Init`

```c
void RLP_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp.h`.

##### `RLP_Shutdown`

```c
void RLP_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp.h`.

##### `RLP_Add`

```c
int RLP_Add(int type, float intensity, int priority);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `type` (`int type`): Mode, kind, or flags.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.
- `priority` (`int priority`): Parameter `priority`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/postfx/src/rlp.h`.

##### `RLP_SetIntensity`

```c
void RLP_SetIntensity(int eff, float v);
```

Sets the requested value or state.

**Args:**

- `eff` (`int eff`): Parameter `eff`; see the header contract.
- `v` (`float v`): Parameter `v`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp.h`.

##### `RLP_SetActive`

```c
void RLP_SetActive(int eff, int on);
```

Sets the requested value or state.

**Args:**

- `eff` (`int eff`): Parameter `eff`; see the header contract.
- `on` (`int on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: toggle EN VIVO (M3-4)

Source: `modules/postfx/src/rlp.h`.

##### `RLP_SetWeight`

```c
void RLP_SetWeight(int eff, float weight);
```

Sets the requested value or state.

**Args:**

- `eff` (`int eff`): Parameter `eff`; see the header contract.
- `weight` (`float weight`): Parameter `weight`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: coste declarado del pase

Source: `modules/postfx/src/rlp.h`.

##### `RLP_SetBudget`

```c
void RLP_SetBudget(float weightSum);
```

Sets the requested value or state.

**Args:**

- `weightSum` (`float weightSum`): Parameter `weightSum`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = sin presupuesto (todo corre)

Source: `modules/postfx/src/rlp.h`.

##### `RLP_SetQuality`

```c
void RLP_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: escalon 0-3: presets de subconjunto

Source: `modules/postfx/src/rlp.h`.

##### `RLP_Tick`

```c
void RLP_Tick(void);
```

Advances the module by the supplied time step.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: decide la cadena activa segun presupuesto

Source: `modules/postfx/src/rlp.h`.

##### `RLP_N`

```c
int RLP_N(void);
```

Public operation `N`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: efectos declarados

Source: `modules/postfx/src/rlp.h`.

##### `RLP_Get`

```c
int RLP_Get(int i, RLP_Eff *out);
```

Gets the requested value or state.

**Args:**

- `i` (`int i`): Item index.
- `out` (`RLP_Eff *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: ranura de TIPO (compat)

Source: `modules/postfx/src/rlp.h`.

##### `RLP_GetAt`

```c
int RLP_GetAt(int pos, RLP_Eff *out);
```

Gets the requested value or state.

**Args:**

- `pos` (`int pos`): Parameter `pos`; see the header contract.
- `out` (`RLP_Eff *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: POSICION en la cadena (backend)

Source: `modules/postfx/src/rlp.h`.

##### `RLP_Reorder`

```c
int RLP_Reorder(int type, int pos);
```

Public operation `Reorder`; see the header contract for exact behavior.

**Args:**

- `type` (`int type`): Mode, kind, or flags.
- `pos` (`int pos`): Parameter `pos`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: orden en DATOS (default canonico)

Source: `modules/postfx/src/rlp.h`.

##### `RLP_ActiveN`

```c
int RLP_ActiveN(void);
```

Public operation `Active N`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: activos este frame

Source: `modules/postfx/src/rlp.h`.

##### `RLP_BudgetUsed`

```c
float RLP_BudgetUsed(void);
```

Public operation `Budget Used`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: suma de pesos activos

Source: `modules/postfx/src/rlp.h`.

##### `RLP_BudgetSum`

```c
float RLP_BudgetSum(void);
```

Public operation `Budget Sum`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: presupuesto declarado

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_Start`

```c
int RLPX_Start(int type, int dur_frames);
```

Public operation `Start`; see the header contract for exact behavior.

**Args:**

- `type` (`int type`): Mode, kind, or flags.
- `dur_frames` (`int dur_frames`): Parameter `dur_frames`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = OK, -1 arg invalido

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_Tick`

```c
void RLPX_Tick(void);
```

Advances the module by the supplied time step.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: UNA llamada por frame

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_AlphaQ8`

```c
int RLPX_AlphaQ8(void);
```

Public operation `Alpha Q8`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0..255 del overlay

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_Active`

```c
int RLPX_Active(void);
```

Public operation `Active`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_Type`

```c
int RLPX_Type(void);
```

Public operation `Type`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: RLPX_* vigente (NONE si no)

Source: `modules/postfx/src/rlp.h`.

##### `RLPX_Cancel`

```c
void RLPX_Cancel(void);
```

Public operation `Cancel`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp.h`.

##### `RLPP_LoadFS`

```c
static inline Shader RLPP_LoadFS(const char *fs);
```

Loads state from the supplied source.

**Args:**

- `fs` (`const char *fs`): Parameter `fs`; see the header contract.

**Returns:**

- `Shader`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_Escala`

```c
static inline float RLPP_Escala(void);
```

Public operation `Escala`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Media resolucion por defecto (0.5): cada pase fullscreen cuesta 4x menos fill-rate y el look retro del neon lo admite bien. Override con la variable de entorno PONG_FXSCALE (0.25..1.0).

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_EnsureRT`

```c
static inline void RLPP_EnsureRT(int w, int h);
```

Public operation `Ensure RT`; see the header contract for exact behavior.

**Args:**

- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_Load`

```c
static inline void RLPP_Load(void);
```

Loads state from the supplied source.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_Unload`

```c
static inline void RLPP_Unload(void);
```

Public operation `Unload`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_BeginScene`

```c
static inline void RLPP_BeginScene(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_ApplyPass`

```c
static inline void RLPP_ApplyPass(Shader sh, Texture2D src, RenderTexture2D dst, float intensity);
```

Public operation `Apply Pass`; see the header contract for exact behavior.

**Args:**

- `sh` (`Shader sh`): Parameter `sh`; see the header contract.
- `src` (`Texture2D src`): Parameter `src`; see the header contract.
- `dst` (`RenderTexture2D dst`): Parameter `dst`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: aplica UN efecto activo de entrada src a dst (ping-pong)

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_Bloom`

```c
static inline Texture2D RLPP_Bloom(Texture2D src, float intensity);
```

Public operation `Bloom`; see the header contract for exact behavior.

**Args:**

- `src` (`Texture2D src`): Parameter `src`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.

**Returns:**

- `Texture2D`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: bloom: bright → blur H → blur V sobre los RT quarter-res

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPP_EndScene`

```c
static inline void RLPP_EndScene(void);
```

Ends the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlp_raylib.h`.

##### `RLPF_Assign`

```c
void RLPF_Assign(int rlp_type, RLPF_Hook hook);
```

Public operation `Assign`; see the header contract for exact behavior.

**Args:**

- `rlp_type` (`int rlp_type`): Parameter `rlp_type`; see the header contract.
- `hook` (`RLPF_Hook hook`): Parameter `hook`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Asignación: efecto (tipo RLP_*) → hook. Default: RLPF_FINAL.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_HookOf`

```c
RLPF_Hook RLPF_HookOf(int rlp_type);
```

Public operation `Hook Of`; see the header contract for exact behavior.

**Args:**

- `rlp_type` (`int rlp_type`): Parameter `rlp_type`; see the header contract.

**Returns:**

- `RLPF_Hook`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_SetNeeds`

```c
void RLPF_SetNeeds(int rlp_type, unsigned res_mask);
```

Sets the requested value or state.

**Args:**

- `rlp_type` (`int rlp_type`): Parameter `rlp_type`; see the header contract.
- `res_mask` (`unsigned res_mask`): Parameter `res_mask`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Recursos que NECESITA el tipo de efecto (default 0).

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_NeedsOf`

```c
unsigned RLPF_NeedsOf(int rlp_type);
```

Public operation `Needs Of`; see the header contract for exact behavior.

**Args:**

- `rlp_type` (`int rlp_type`): Parameter `rlp_type`; see the header contract.

**Returns:**

- `unsigned`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_SetTonemap`

```c
void RLPF_SetTonemap(const RLPF_ToneCfg* cfg);
```

Sets the requested value or state.

**Args:**

- `cfg` (`const RLPF_ToneCfg* cfg`): Configuration values.

**Returns:**

- `void`: No return value.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_TonemapCfg`

```c
const RLPF_ToneCfg* RLPF_TonemapCfg(void);
```

Public operation `Tonemap Cfg`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const RLPF_ToneCfg*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_BeginFrame`

```c
void RLPF_BeginFrame(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Inicio de frame: limpia materializaciones y contadores del frame.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_RunHook`

```c
void RLPF_RunHook(RLPF_Hook hook);
```

Public operation `Run Hook`; see the header contract for exact behavior.

**Args:**

- `hook` (`RLPF_Hook hook`): Parameter `hook`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Ejecuta los efectos ACTIVOS (según RLP) asignados a este hook, en orden de la cadena: marca recursos on-demand, cuenta blits y permuta el ping-pong (lee screen, escribe el otro lado).

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_ApplyTonemap`

```c
void RLPF_ApplyTonemap(unsigned char* rgba, int w, int h);
```

Public operation `Apply Tonemap`; see the header contract for exact behavior.

**Args:**

- `rgba` (`unsigned char* rgba`): Parameter `rgba`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Etapa FINAL fija: aplica la curva de tonemap al buffer (w*h RGBA8). Determinista: matemática entera Q8, sin floats.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_EndFrame`

```c
void RLPF_EndFrame(unsigned char* screen_rgba, int w, int h);
```

Ends the requested operation.

**Args:**

- `screen_rgba` (`unsigned char* screen_rgba`): Parameter `screen_rgba`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Frame completo: BeginFrame → RunHook(PRE_OPAQUE) → RunHook( POST_OPAQUE) → RunHook(PRE_TRANSPARENT) → RunHook(POST_TRANSPARENT) → RunHook(FINAL) + tonemap. El host llama a RLP_Tick() ANTES para que el presupuesto decida la cadena activa.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_GridLineWidth`

```c
float RLPF_GridLineWidth(float distToCamera, float pixelScale);
```

Public operation `Grid Line Width`; see the header contract for exact behavior.

**Args:**

- `distToCamera` (`float distToCamera`): Parameter `distToCamera`; see the header contract.
- `pixelScale` (`float pixelScale`): Parameter `pixelScale`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Grid procedural anti-aliased en unidades de mundo (code-first). Sin estado ni reloj: la misma entrada produce la misma salida.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_GridMask`

```c
float RLPF_GridMask(float worldCoord, float lineWidth, float gridSize);
```

Public operation `Grid Mask`; see the header contract for exact behavior.

**Args:**

- `worldCoord` (`float worldCoord`): Parameter `worldCoord`; see the header contract.
- `lineWidth` (`float lineWidth`): Parameter `lineWidth`; see the header contract.
- `gridSize` (`float gridSize`): Parameter `gridSize`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_GridMask2`

```c
float RLPF_GridMask2(float x, float z, float lineWidth, float gridSize);
```

Public operation `Grid Mask2`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `z` (`float z`): Z coordinate.
- `lineWidth` (`float lineWidth`): Parameter `lineWidth`; see the header contract.
- `gridSize` (`float gridSize`): Parameter `gridSize`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_GetStats`

```c
const RLPF_Stats* RLPF_GetStats(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `const RLPF_Stats*`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/postfx/src/rlpf.h`.

##### `RLPF_ToneLuma`

```c
unsigned char RLPF_ToneLuma(unsigned char luma, RLPF_ToneCurve c, unsigned exposure_q8);
```

Public operation `Tone Luma`; see the header contract for exact behavior.

**Args:**

- `luma` (`unsigned char luma`): Parameter `luma`; see the header contract.
- `c` (`RLPF_ToneCurve c`): Parameter `c`; see the header contract.
- `exposure_q8` (`unsigned exposure_q8`): Parameter `exposure_q8`; see the header contract.

**Returns:**

- `unsigned char`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: utilidad de curva, expuesta para el oráculo: luma Q8 → luma Q8

Source: `modules/postfx/src/rlpf.h`.

## `procedural`

### Headers

- `modules/procedural/src/rlpg.h`

#### Public types

- `RLPG_Biome`
- `RLPG_BiomeTable`
- `RLPG_CavesCfg`
- `RLPG_Dungeon`
- `RLPG_DungeonCfg`
- `RLPG_Pair`
- `RLPG_Prop`
- `RLPG_Rng`
- `RLPG_Room`
- `RLPG_WfcTile`

#### Public macros and constants

- `RLPG_CAVES_MAX`
- `RLPG_MAX_GRID`
- `RLPG_MAX_ROOMS`
- `RLPG_PROP_CHEST`
- `RLPG_PROP_ENEMY`
- `RLPG_SEED_CODE_LEN`
- `RLPG_WFC_MAX_TILES`

#### Functions

##### `RLPG_Seed`

```c
void RLPG_Seed(RLPG_Rng *rng, uint64_t seed);
```

Public operation `Seed`; see the header contract for exact behavior.

**Args:**

- `rng` (`RLPG_Rng *rng`): Parameter `rng`; see the header contract.
- `seed` (`uint64_t seed`): Random seed for deterministic behavior.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_NextU32`

```c
uint32_t RLPG_NextU32(RLPG_Rng *rng);
```

Public operation `Next U32`; see the header contract for exact behavior.

**Args:**

- `rng` (`RLPG_Rng *rng`): Parameter `rng`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 32 bits uniformes

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_NextFloat`

```c
float RLPG_NextFloat(RLPG_Rng *rng);
```

Public operation `Next Float`; see the header contract for exact behavior.

**Args:**

- `rng` (`RLPG_Rng *rng`): Parameter `rng`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: [0,1) determinista

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_NextRange`

```c
int RLPG_NextRange(RLPG_Rng *rng, int lo, int hi);
```

Public operation `Next Range`; see the header contract for exact behavior.

**Args:**

- `rng` (`RLPG_Rng *rng`): Parameter `rng`; see the header contract.
- `lo` (`int lo`): Parameter `lo`; see the header contract.
- `hi` (`int hi`): Parameter `hi`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: [lo,hi] entero

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Stream`

```c
void RLPG_Stream(RLPG_Rng *rng, uint64_t masterSeed, uint32_t id);
```

Public operation `Stream`; see the header contract for exact behavior.

**Args:**

- `rng` (`RLPG_Rng *rng`): Parameter `rng`; see the header contract.
- `masterSeed` (`uint64_t masterSeed`): Parameter `masterSeed`; see the header contract.
- `id` (`uint32_t id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: Deriva un stream independiente del maestro: RLPG_Stream(&rng, seed, id). Consumir este stream NO afecta a otro con distinto id.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_PairInit`

```c
void RLPG_PairInit(RLPG_Pair *p, uint64_t masterSeed);
```

Public operation `Pair Init`; see the header contract for exact behavior.

**Args:**

- `p` (`RLPG_Pair *p`): Parameter `p`; see the header contract.
- `masterSeed` (`uint64_t masterSeed`): Parameter `masterSeed`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_LayoutNext`

```c
uint32_t RLPG_LayoutNext(RLPG_Pair *p);
```

Public operation `Layout Next`; see the header contract for exact behavior.

**Args:**

- `p` (`RLPG_Pair *p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_PaintNext`

```c
uint32_t RLPG_PaintNext(RLPG_Pair *p);
```

Public operation `Paint Next`; see the header contract for exact behavior.

**Args:**

- `p` (`RLPG_Pair *p`): Parameter `p`; see the header contract.

**Returns:**

- `uint32_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Noise2`

```c
float RLPG_Noise2(uint64_t seed, float x, float y);
```

Public operation `Noise2`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Value noise entero (hash + smoothstep), 2D y 3D: [0,1).

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Noise3`

```c
float RLPG_Noise3(uint64_t seed, float x, float y, float z);
```

Public operation `Noise3`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Fbm2`

```c
float RLPG_Fbm2(uint64_t seed, float x, float y, int octaves, float pers);
```

Public operation `Fbm2`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `octaves` (`int octaves`): Parameter `octaves`; see the header contract.
- `pers` (`float pers`): Parameter `pers`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: fBm: octavas oct, persistencia pers (cada octava aporta pers^i).

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Fbm2Field`

```c
void RLPG_Fbm2Field(uint64_t seed, float ox, float oy, float scale, int octaves, float pers, float *out, int w, int h);
```

Public operation `Fbm2 Field`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `ox` (`float ox`): Parameter `ox`; see the header contract.
- `oy` (`float oy`): Parameter `oy`; see the header contract.
- `scale` (`float scale`): Parameter `scale`; see the header contract.
- `octaves` (`int octaves`): Parameter `octaves`; see the header contract.
- `pers` (`float pers`): Parameter `pers`; see the header contract.
- `out` (`float *out`): Output or data buffer.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Fbm2Warped`

```c
float RLPG_Fbm2Warped(uint64_t seed, float x, float y, int octaves, float pers, float warpAmp, float warpScale);
```

Public operation `Fbm2 Warped`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `octaves` (`int octaves`): Parameter `octaves`; see the header contract.
- `pers` (`float pers`): Parameter `pers`; see the header contract.
- `warpAmp` (`float warpAmp`): Parameter `warpAmp`; see the header contract.
- `warpScale` (`float warpScale`): Parameter `warpScale`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: flow noise: fBm con warping de dominio (Iñigo Quilez moderno + el truco de la época de desplazar la lookup con otro ruido barato). warpAmp 0 = fBm plano. Tres evaluaciones de fBm por punto (dos de warp a 3 octavas).

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Fbm2WarpedField`

```c
void RLPG_Fbm2WarpedField(uint64_t seed, float ox, float oy, float scale, int octaves, float pers, float warpAmp, float warpScale, float *out, int w, int h);
```

Public operation `Fbm2 Warped Field`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `ox` (`float ox`): Parameter `ox`; see the header contract.
- `oy` (`float oy`): Parameter `oy`; see the header contract.
- `scale` (`float scale`): Parameter `scale`; see the header contract.
- `octaves` (`int octaves`): Parameter `octaves`; see the header contract.
- `pers` (`float pers`): Parameter `pers`; see the header contract.
- `warpAmp` (`float warpAmp`): Parameter `warpAmp`; see the header contract.
- `warpScale` (`float warpScale`): Parameter `warpScale`; see the header contract.
- `out` (`float *out`): Output or data buffer.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_BiomeDefault`

```c
void RLPG_BiomeDefault(RLPG_BiomeTable *t);
```

Public operation `Biome Default`; see the header contract for exact behavior.

**Args:**

- `t` (`RLPG_BiomeTable *t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_BiomeAt`

```c
RLPG_Biome RLPG_BiomeAt(const RLPG_BiomeTable *t, float height, float temp, float humid);
```

Public operation `Biome At`; see the header contract for exact behavior.

**Args:**

- `t` (`const RLPG_BiomeTable *t`): Parameter `t`; see the header contract.
- `height` (`float height`): Parameter `height`; see the header contract.
- `temp` (`float temp`): Parameter `temp`; see the header contract.
- `humid` (`float humid`): Item identifier.

**Returns:**

- `RLPG_Biome`: Requested value or status; see the header contract for ownership and error handling.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_BiomeField`

```c
void RLPG_BiomeField(const RLPG_BiomeTable *t, const float *height, const float *temp, const float *humid, uint8_t *out, int w, int h);
```

Public operation `Biome Field`; see the header contract for exact behavior.

**Args:**

- `t` (`const RLPG_BiomeTable *t`): Parameter `t`; see the header contract.
- `height` (`const float *height`): Parameter `height`; see the header contract.
- `temp` (`const float *temp`): Parameter `temp`; see the header contract.
- `humid` (`const float *humid`): Item identifier.
- `out` (`uint8_t *out`): Output or data buffer.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_DungeonGen`

```c
int RLPG_DungeonGen(uint64_t seed, const RLPG_DungeonCfg *cfg, RLPG_Dungeon *out);
```

Public operation `Dungeon Gen`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `cfg` (`const RLPG_DungeonCfg *cfg`): Configuration values.
- `out` (`RLPG_Dungeon *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Genera el mazo. Devuelve el nº de salas colocadas (0 = fallo).

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_DungeonConnected`

```c
bool RLPG_DungeonConnected(const RLPG_Dungeon *d);
```

Public operation `Dungeon Connected`; see the header contract for exact behavior.

**Args:**

- `d` (`const RLPG_Dungeon *d`): Parameter `d`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: BFS: true si TODAS las salas estan conectadas por grid>0.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_Populate`

```c
int RLPG_Populate(const RLPG_Dungeon *d, uint64_t seed, int chestsPerRoom, int enemiesPerRoom, RLPG_Prop *out, int max);
```

Public operation `Populate`; see the header contract for exact behavior.

**Args:**

- `d` (`const RLPG_Dungeon *d`): Parameter `d`; see the header contract.
- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `chestsPerRoom` (`int chestsPerRoom`): Parameter `chestsPerRoom`; see the header contract.
- `enemiesPerRoom` (`int enemiesPerRoom`): Parameter `enemiesPerRoom`; see the header contract.
- `out` (`RLPG_Prop *out`): Output or data buffer.
- `max` (`int max`): Count, capacity, or limit.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_WfcRun`

```c
int RLPG_WfcRun(const RLPG_WfcTile *tiles, int nTiles, int w, int h, uint64_t seed, uint8_t *out);
```

Public operation `Wfc Run`; see the header contract for exact behavior.

**Args:**

- `tiles` (`const RLPG_WfcTile *tiles`): Parameter `tiles`; see the header contract.
- `nTiles` (`int nTiles`): Parameter `nTiles`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `out` (`uint8_t *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_CavesDefault`

```c
void RLPG_CavesDefault(RLPG_CavesCfg *c);
```

Public operation `Caves Default`; see the header contract for exact behavior.

**Args:**

- `c` (`RLPG_CavesCfg *c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_CavesGen`

```c
void RLPG_CavesGen(uint64_t seed, const RLPG_CavesCfg *cfg, uint8_t *out);
```

Public operation `Caves Gen`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `cfg` (`const RLPG_CavesCfg *cfg`): Configuration values.
- `out` (`uint8_t *out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_SeedEncode`

```c
void RLPG_SeedEncode(uint64_t seed, char *out);
```

Public operation `Seed Encode`; see the header contract for exact behavior.

**Args:**

- `seed` (`uint64_t seed`): Random seed for deterministic behavior.
- `out` (`char *out`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: Epoca: codigos cortos en mayusculas de los shareware/roguelike, que se copiaban a mano y por voz. Moderno: alfabeto Crockford base32 (sin I/L/O/U para no confundir con 1/0 al dictar). Fusion: base32 Crockford en grupos 5-4-4 ("T4XXX-XXXX-XXXX"), 13 chars = 64 bits exactos. RLPG_SeedEncode: escribe el codigo canonico + NUL (out >= 17 bytes). RLPG_SeedDecode: acepta el canonico con guiones opcionale

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_SeedDecode`

```c
int RLPG_SeedDecode(const char *code, uint64_t *out);
```

Public operation `Seed Decode`; see the header contract for exact behavior.

**Args:**

- `code` (`const char *code`): Parameter `code`; see the header contract.
- `out` (`uint64_t *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

##### `RLPG_SeedFromText`

```c
uint64_t RLPG_SeedFromText(const char *text);
```

Public operation `Seed From Text`; see the header contract for exact behavior.

**Args:**

- `text` (`const char *text`): Parameter `text`; see the header contract.

**Returns:**

- `uint64_t`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/procedural/src/rlpg.h`.

## `repr3d`

### Headers

- `modules/repr3d/src/rlr3.h`

#### Public types

- `RLR3_TerrainCfg`

#### Public macros and constants

- `RLR3_MAX_IDX`
- `RLR3_MAX_MESHES`
- `RLR3_MAX_ROUTES`
- `RLR3_MAX_ROUTE_PTS`
- `RLR3_MAX_VERTS`

#### Functions

##### `RLR3_Init`

```c
int RLR3_Init(uint32_t seed);
```

Initializes the module or object.

**Args:**

- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_Shutdown`

```c
void RLR3_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_TerrainFromHeight`

```c
int RLR3_TerrainFromHeight(const float *heights, int w, int h, const RLR3_TerrainCfg *cfg);
```

Public operation `Terrain From Height`; see the header contract for exact behavior.

**Args:**

- `heights` (`const float *heights`): Parameter `heights`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `cfg` (`const RLR3_TerrainCfg *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: heights: w*h floats (fila por fila). Genera vertices+normales. Devuelve meshId >= 0, -1 si no cabe (LOD reducido tambien cuenta: con step>1 el numero de vertices baja).

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_TerrainFromBytes`

```c
int RLR3_TerrainFromBytes(const uint8_t *bytes, int w, int h, const RLR3_TerrainCfg *cfg);
```

Public operation `Terrain From Bytes`; see the header contract for exact behavior.

**Args:**

- `bytes` (`const uint8_t *bytes`): Parameter `bytes`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `cfg` (`const RLR3_TerrainCfg *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Igual, desde bytes 0..255 (una imagen grayscale SON estos datos).

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_HeightmapProcedural`

```c
int RLR3_HeightmapProcedural(float *heights, int w, int h, float base, float amp, float frec, int octavas, int ridg, uint32_t seed);
```

Public operation `Heightmap Procedural`; see the header contract for exact behavior.

**Args:**

- `heights` (`float *heights`): Parameter `heights`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `base` (`float base`): Parameter `base`; see the header contract.
- `amp` (`float amp`): Parameter `amp`; see the header contract.
- `frec` (`float frec`): Parameter `frec`; see the header contract.
- `octavas` (`int octavas`): Parameter `octavas`; see the header contract.
- `ridg` (`int ridg`): Parameter `ridg`; see the header contract.
- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Heightmap PROCEDURAL determinista (value noise fBm, sin malloc, sin dependencias): llena heights (w*h floats, fila por fila) con ruido suave de 'octavas' capas. base + amp*[-1..1]. frec = celdas por nodo de la octava base (2 = muy grande, 8 = colinas). ridg != 0 crea crestas afiladas (1 - |2n-1|), tipo cordillera. Igual semilla -> mismo mapa, bit a bit. Devuelve 0 ok, -1 en argumentos malos.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_MeshVerts`

```c
const float * RLR3_MeshVerts(int meshId, int *count);
```

Public operation `Mesh Verts`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `count` (`int *count`): Count, capacity, or limit.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: Consulta de la malla generada (buffers vivos).

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_MeshNormals`

```c
const float * RLR3_MeshNormals(int meshId);
```

Public operation `Mesh Normals`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_MeshIndices`

```c
int RLR3_MeshIndices(int meshId, const uint32_t **out);
```

Public operation `Mesh Indices`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `out` (`const uint32_t **out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Indices de triangulos (v0.2): 3 por tri, 2 tri por celda, winding CCW visto desde +Y (malla lista para Draw con material del consumidor). Devuelve el NUMERO de indices (o -1); *out apunta al buffer interno. Epoca: listas de indices de PS2/GameCube (memoria/2). Moderno: mismo index buffer que esperaria raylib rlgl o cualquier GPU. Se regenera con SetLOD.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_MeshGrid`

```c
int RLR3_MeshGrid(int meshId, int *gw, int *gh);
```

Public operation `Mesh Grid`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `gw` (`int *gw`): Parameter `gw`; see the header contract.
- `gh` (`int *gh`): Parameter `gh`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: rejilla efectiva

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_SetLOD`

```c
void RLR3_SetLOD(int meshId, int step);
```

Sets the requested value or state.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `step` (`int step`): Parameter `step`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: regenerar con otro LOD

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_AddRoute`

```c
int RLR3_AddRoute(const float *waypoints, int n, int samples);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `waypoints` (`const float *waypoints`): Parameter `waypoints`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.
- `samples` (`int samples`): Parameter `samples`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Catmull-Rom por los waypoints (3 floats c/u), remuestreado a samples puntos. Devuelve routeId >= 0, -1 si no cabe.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_RoutePts`

```c
const float * RLR3_RoutePts(int routeId, int *count);
```

Public operation `Route Pts`; see the header contract for exact behavior.

**Args:**

- `routeId` (`int routeId`): Item identifier.
- `count` (`int *count`): Count, capacity, or limit.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkedTerrain`

```c
int RLR3_ChunkedTerrain(const float *heights, int w, int h, const RLR3_TerrainCfg *cfg, int chunkSize);
```

Public operation `Chunked Terrain`; see the header contract for exact behavior.

**Args:**

- `heights` (`const float *heights`): Parameter `heights`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `cfg` (`const RLR3_TerrainCfg *cfg`): Configuration values.
- `chunkSize` (`int chunkSize`): Parameter `chunkSize`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Divide UN heightmap grande en chunks (sub-rejillas) y gestiona el LOD de cada uno por distancia a la camara. Epoca: streaming de chunks de TES II/Minecraft (piezas del mundo que se cargan/recortan solas). Moderno: LOD continuo por distancia (step interpolado entre near y far) con reconstruccion SOLO al cambiar de escalon. Un grupo de chunks por mundo: llamar de nuevo reemplaza el grupo (determinis

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkCount`

```c
int RLR3_ChunkCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkVerts`

```c
const float * RLR3_ChunkVerts(int chunkId, int *count);
```

Public operation `Chunk Verts`; see the header contract for exact behavior.

**Args:**

- `chunkId` (`int chunkId`): Item identifier.
- `count` (`int *count`): Count, capacity, or limit.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkNormals`

```c
const float * RLR3_ChunkNormals(int chunkId);
```

Public operation `Chunk Normals`; see the header contract for exact behavior.

**Args:**

- `chunkId` (`int chunkId`): Item identifier.

**Returns:**

- `const float *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkGrid`

```c
int RLR3_ChunkGrid(int chunkId, int *gw, int *gh);
```

Public operation `Chunk Grid`; see the header contract for exact behavior.

**Args:**

- `chunkId` (`int chunkId`): Item identifier.
- `gw` (`int *gw`): Parameter `gw`; see the header contract.
- `gh` (`int *gh`): Parameter `gh`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkIndices`

```c
int RLR3_ChunkIndices(int chunkId, const uint32_t **out);
```

Public operation `Chunk Indices`; see the header contract for exact behavior.

**Args:**

- `chunkId` (`int chunkId`): Item identifier.
- `out` (`const uint32_t **out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkStep`

```c
int RLR3_ChunkStep(int chunkId);
```

Public operation `Chunk Step`; see the header contract for exact behavior.

**Args:**

- `chunkId` (`int chunkId`): Item identifier.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: LOD vigente (1 = todo)

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_ChunkLOD`

```c
void RLR3_ChunkLOD(float camX, float camZ, int stepNear, int stepFar, float distNear, float distFar);
```

Public operation `Chunk LOD`; see the header contract for exact behavior.

**Args:**

- `camX` (`float camX`): Parameter `camX`; see the header contract.
- `camZ` (`float camZ`): Parameter `camZ`; see the header contract.
- `stepNear` (`int stepNear`): Parameter `stepNear`; see the header contract.
- `stepFar` (`int stepFar`): Parameter `stepFar`; see the header contract.
- `distNear` (`float distNear`): Parameter `distNear`; see the header contract.
- `distFar` (`float distFar`): Parameter `distFar`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: LOD por distancia: d = dist(cam, centro del chunk) en unidades de mundo. d <= distNear -> stepNear; d >= distFar -> stepFar; entre medias el step se interpola lineal (redondeado hacia abajo, min 1). Solo reconstruye los chunks cuyo escalon cambia. Orden fijo = determinista.

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_SetQuality`

```c
void RLR3_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..3 (reservado; LOD es el escalon real)

Source: `modules/repr3d/src/rlr3.h`.

##### `RLR3_VoxelRender`

```c
void RLR3_VoxelRender(int meshId, uint8_t *out, int w, int h, float camX, float camZ, float camH, float pitch, float fov);
```

Public operation `Voxel Render`; see the header contract for exact behavior.

**Args:**

- `meshId` (`int meshId`): Item identifier.
- `out` (`uint8_t *out`): Output or data buffer.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.
- `camX` (`float camX`): Parameter `camX`; see the header contract.
- `camZ` (`float camZ`): Parameter `camZ`; see the header contract.
- `camH` (`float camH`): Parameter `camH`; see the header contract.
- `pitch` (`float pitch`): Parameter `pitch`; see the header contract.
- `fov` (`float fov`): Parameter `fov`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Representacion alternativa del MISMO heightmap: para cada columna de pantalla se marcha por el rayo (z creciente), se consulta la altura y con un y-buffer se pinta el span vertical (lo mas alto tapa a lo de atras). Epoca: Comanche Voxel Space — sin GPUs, un y-buffer por columna. Moderno: el mismo truco que usan los canvas 2D baratos de hoy cuando no hay depth buffer. Nucleo puro: out RGBA w*h (w<=

Source: `modules/repr3d/src/rlr3.h`.

## `rlight`

### Headers

- `modules/rlight/src/rlight2d.h`
- `modules/rlight/src/rlight3d.h`
- `modules/rlight/src/rlight_core.h`

#### Public types

- `RL3DFrameStats`
- `RLCVisCache`
- `RLC_SplatInfo`
- `RLGrid`
- `RLLight`
- `RLLightType`

#### Public macros and constants

- `RL2D_GLOW`
- `RL3D_BLOOM_RADIUS`
- `RL3D_BLOOM_THRESHOLD`
- `RL3D_GLOW`
- `RL3D_GLOW_RADIUS`
- `RL3D_MAX_SHADOWS`
- `RL3D_MAX_SHADOW_PTS`
- `RL3D_MAX_WALLS`
- `RL3D_PENUMBRA_MAX`
- `RL3D_POOL_GAIN`
- `RL3D_VEIL`
- `RL3D_VLIGHT_GAIN`
- `RL3D_WALL_EPS`
- `RLIGHT_VERSION`
- `RL_GRAD_SIZE`
- `RL_MAX_LIGHTS`
- `RL_STYLE_CANDLE`
- `RL_STYLE_FAST_STROBE`
- `RL_STYLE_FLICKER`
- `RL_STYLE_FLICKER2`
- `RL_STYLE_FLUORESCENT`
- `RL_STYLE_GENTLE_PULSE`
- `RL_STYLE_NORMAL`
- `RL_STYLE_SLOW_PULSE`
- `RL_STYLE_SLOW_STROBE`

#### Functions

##### `RL2D_Init`

```c
void RL2D_Init(int screenW, int screenH, float scale, Color ambient);
```

Initializes the module or object.

**Args:**

- `screenW` (`int screenW`): Parameter `screenW`; see the header contract.
- `screenH` (`int screenH`): Parameter `screenH`; see the header contract.
- `scale` (`float scale`): Parameter `scale`; see the header contract.
- `ambient` (`Color ambient`): Parameter `ambient`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Ver docs/ENGINE.md y docs/ANALYSIS-RETRO.md.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_Shutdown`

```c
void RL2D_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetAmbient`

```c
void RL2D_SetAmbient(Color c);
```

Sets the requested value or state.

**Args:**

- `c` (`Color c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetQuality`

```c
void RL2D_SetQuality(int levels);
```

Sets the requested value or state.

**Args:**

- `levels` (`int levels`): Parameter `levels`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = suave; n = n escalones retro

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetSmooth`

```c
void RL2D_SetSmooth(bool on);
```

Sets the requested value or state.

**Args:**

- `on` (`bool on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: lightmap bilinear (defecto) o bloques retro

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetTrail`

```c
void RL2D_SetTrail(float persistence);
```

Sets the requested value or state.

**Args:**

- `persistence` (`float persistence`): Parameter `persistence`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = sin estela (defecto); 0.9 = larga

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_AddLight`

```c
int RL2D_AddLight(Vector2 pos, float radius, Color color, float intensity);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `pos` (`Vector2 pos`): Parameter `pos`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`Color color`): Parameter `color`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_AddTorch`

```c
int RL2D_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `pos` (`Vector2 pos`): Parameter `pos`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`Color color`): Parameter `color`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.
- `flicker` (`float flicker`): Parameter `flicker`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_RemoveLight`

```c
void RL2D_RemoveLight(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_ClearLights`

```c
void RL2D_ClearLights(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_Get`

```c
RLLight * RL2D_Get(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `RLLight *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_Move`

```c
void RL2D_Move(int id, Vector2 pos);
```

Public operation `Move`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`Vector2 pos`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: componentes de la luz

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_Fade`

```c
void RL2D_Fade(int id, float target, float dur);
```

Public operation `Fade`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `target` (`float target`): Parameter `target`; see the header contract.
- `dur` (`float dur`): Parameter `dur`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: subir/bajar con fade

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_PlayStyle`

```c
void RL2D_PlayStyle(int id, const char *style, float fps);
```

Starts playback or an operation.

**Args:**

- `id` (`int id`): Item identifier.
- `style` (`const char *style`): Parameter `style`; see the header contract.
- `fps` (`float fps`): Parameter `fps`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: estilo Quake

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetSpot`

```c
void RL2D_SetSpot(int id, Vector2 dir, float apertureRad);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `dir` (`Vector2 dir`): Parameter `dir`; see the header contract.
- `apertureRad` (`float apertureRad`): Parameter `apertureRad`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: convertir a spot

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetPoint`

```c
void RL2D_SetPoint(int id);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: volver a punto

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetOwner`

```c
void RL2D_SetOwner(int id, int owner);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `owner` (`int owner`): Parameter `owner`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: emisor dueño (metadata)

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_SetBlocked`

```c
void RL2D_SetBlocked(int id, bool blocked);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `blocked` (`bool blocked`): Parameter `blocked`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: sombras sobre esta luz

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_CarveOccluder`

```c
void RL2D_CarveOccluder(Rectangle r);
```

Public operation `Carve Occluder`; see the header contract for exact behavior.

**Args:**

- `r` (`Rectangle r`): Parameter `r`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: oclusores (proyectan sombras en el velo); en pixeles de pantalla

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_ClearOccluders`

```c
void RL2D_ClearOccluders(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_ApplyDarkness`

```c
void RL2D_ApplyDarkness(void);
```

Public operation `Apply Darkness`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: velo de oscuridad con sombras

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_ApplyGlows`

```c
void RL2D_ApplyGlows(void);
```

Public operation `Apply Glows`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: brillo aditivo de color

Source: `modules/rlight/src/rlight2d.h`.

##### `RL2D_Composite`

```c
void RL2D_Composite(void);
```

Public operation `Composite`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: ApplyDarkness + ApplyGlows

Source: `modules/rlight/src/rlight2d.h`.

##### `RL3D_Init`

```c
void RL3D_Init(float minX, float minZ, float maxX, float maxZ, int cells, Color ambient);
```

Initializes the module or object.

**Args:**

- `minX` (`float minX`): Parameter `minX`; see the header contract.
- `minZ` (`float minZ`): Parameter `minZ`; see the header contract.
- `maxX` (`float maxX`): Parameter `maxX`; see the header contract.
- `maxZ` (`float maxZ`): Parameter `maxZ`; see the header contract.
- `cells` (`int cells`): Parameter `cells`; see the header contract.
- `ambient` (`Color ambient`): Parameter `ambient`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Rectangulo de mundo cubierto por la rejilla del suelo (y = 0).

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Shutdown`

```c
void RL3D_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetAmbient`

```c
void RL3D_SetAmbient(Color c);
```

Sets the requested value or state.

**Args:**

- `c` (`Color c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetQuality`

```c
void RL3D_SetQuality(int levels);
```

Sets the requested value or state.

**Args:**

- `levels` (`int levels`): Parameter `levels`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = suave; n = n escalones retro

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetSmooth`

```c
void RL3D_SetSmooth(bool on);
```

Sets the requested value or state.

**Args:**

- `on` (`bool on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: lightmap bilinear (defecto) o bloques retro

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetVeil`

```c
void RL3D_SetVeil(float frac);
```

Sets the requested value or state.

**Args:**

- `frac` (`float frac`): Parameter `frac`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: fraccion de oscuridad del velo (defecto 0.5)

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetTrail`

```c
void RL3D_SetTrail(float persistence);
```

Sets the requested value or state.

**Args:**

- `persistence` (`float persistence`): Parameter `persistence`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = sin estela (defecto); 0.9 = larga

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddLight`

```c
int RL3D_AddLight(Vector3 pos, float radius, Color color, float intensity);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `pos` (`Vector3 pos`): Parameter `pos`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`Color color`): Parameter `color`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddTorch`

```c
int RL3D_AddTorch(Vector3 pos, float radius, Color color, float intensity, float flicker);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `pos` (`Vector3 pos`): Parameter `pos`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`Color color`): Parameter `color`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.
- `flicker` (`float flicker`): Parameter `flicker`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddAreaLight`

```c
int RL3D_AddAreaLight(Vector3 a, Vector3 b, float radius, Color color, float intensity, float flicker);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `a` (`Vector3 a`): Parameter `a`; see the header contract.
- `b` (`Vector3 b`): Parameter `b`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.
- `color` (`Color color`): Parameter `color`; see the header contract.
- `intensity` (`float intensity`): Parameter `intensity`; see the header contract.
- `flicker` (`float flicker`): Parameter `flicker`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: y ocupa 1 slot del budget. Sin sombras de suelo por ahora (fase 4).

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_RemoveLight`

```c
void RL3D_RemoveLight(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ClearLights`

```c
void RL3D_ClearLights(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Get`

```c
RLLight * RL3D_Get(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `RLLight *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Move`

```c
void RL3D_Move(int id, Vector3 pos);
```

Public operation `Move`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `pos` (`Vector3 pos`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: componentes de la luz

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Fade`

```c
void RL3D_Fade(int id, float target, float dur);
```

Public operation `Fade`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `target` (`float target`): Parameter `target`; see the header contract.
- `dur` (`float dur`): Parameter `dur`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_PlayStyle`

```c
void RL3D_PlayStyle(int id, const char *style, float fps);
```

Starts playback or an operation.

**Args:**

- `id` (`int id`): Item identifier.
- `style` (`const char *style`): Parameter `style`; see the header contract.
- `fps` (`float fps`): Parameter `fps`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetSpot`

```c
void RL3D_SetSpot(int id, Vector3 dir, float apertureRad);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `dir` (`Vector3 dir`): Parameter `dir`; see the header contract.
- `apertureRad` (`float apertureRad`): Parameter `apertureRad`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: dir en XZ

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetPoint`

```c
void RL3D_SetPoint(int id);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetOwner`

```c
void RL3D_SetOwner(int id, int owner);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `owner` (`int owner`): Parameter `owner`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetBlocked`

```c
void RL3D_SetBlocked(int id, bool blocked);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `blocked` (`bool blocked`): Parameter `blocked`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetLightBudget`

```c
void RL3D_SetLightBudget(int nFull, int nMid);
```

Sets the requested value or state.

**Args:**

- `nFull` (`int nFull`): Parameter `nFull`; see the header contract.
- `nMid` (`int nMid`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: completo, comportamiento v0.7). El orden se recalcula 1 vez por frame.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetReceiver`

```c
void RL3D_SetReceiver(Vector3 pos);
```

Sets the requested value or state.

**Args:**

- `pos` (`Vector3 pos`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: ella, el centro de la rejilla). Un juego top-down puede pasar al jugador.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Room`

```c
void RL3D_Room(float minX, float minZ, float maxX, float maxZ);
```

Public operation `Room`; see the header contract for exact behavior.

**Args:**

- `minX` (`float minX`): Parameter `minX`; see the header contract.
- `minZ` (`float minZ`): Parameter `minZ`; see the header contract.
- `maxX` (`float maxX`): Parameter `maxX`; see the header contract.
- `maxZ` (`float maxZ`): Parameter `maxZ`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: RL3D_ClearRoom() la quita. Salas NO apilan: cada llamada sustituye.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ClearRoom`

```c
void RL3D_ClearRoom(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_GetFrameStats`

```c
void RL3D_GetFrameStats(RL3DFrameStats *out);
```

Gets the requested value or state.

**Args:**

- `out` (`RL3DFrameStats *out`): Output or data buffer.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetFixedTime`

```c
void RL3D_SetFixedTime(float t);
```

Sets the requested value or state.

**Args:**

- `t` (`float t`): Parameter `t`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: flicker al instante dado.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Attach`

```c
void RL3D_Attach(int id, const Vector3 *tracked, Vector3 offset);
```

Public operation `Attach`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.
- `tracked` (`const Vector3 *tracked`): Parameter `tracked`; see the header contract.
- `offset` (`Vector3 offset`): Parameter `offset`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: RL3D_Detach la deja libre en su ultima posicion.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Detach`

```c
void RL3D_Detach(int id);
```

Public operation `Detach`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetStatic`

```c
void RL3D_SetStatic(int id, bool on);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `on` (`bool on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: parpadeo dinamico no aplica a lo horneado). Re-hornear tras cambiarlas.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_BakeStatics`

```c
void RL3D_BakeStatics(void);
```

Public operation `Bake Statics`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_RebakeStatic`

```c
void RL3D_RebakeStatic(int id);
```

Public operation `Rebake Static`; see the header contract for exact behavior.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: GI/AO si ya estaban horneadas.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_BakeAO`

```c
void RL3D_BakeAO(float strength);
```

Public operation `Bake AO`; see the header contract for exact behavior.

**Args:**

- `strength` (`float strength`): Parameter `strength`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: de Doom tambien vivia en el lightmap estatico).

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_BakeGI`

```c
void RL3D_BakeGI(float strength);
```

Public operation `Bake GI`; see the header contract for exact behavior.

**Args:**

- `strength` (`float strength`): Parameter `strength`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: no rebotan.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_DebugStaticCell`

```c
unsigned char RL3D_DebugStaticCell(int gx, int gz);
```

Public operation `Debug Static Cell`; see the header contract for exact behavior.

**Args:**

- `gx` (`int gx`): Parameter `gx`; see the header contract.
- `gz` (`int gz`): Parameter `gz`; see the header contract.

**Returns:**

- `unsigned char`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: SOLO verificacion (tests): nivel estatico horneado de una celda (0..255).

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_Sample`

```c
unsigned char RL3D_Sample(float x, float z);
```

Public operation `Sample`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `z` (`float z`): Z coordinate.

**Returns:**

- `unsigned char`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: nivel del suelo

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SampleColor`

```c
void RL3D_SampleColor(float x, float z, Color *out);
```

Public operation `Sample Color`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `z` (`float z`): Z coordinate.
- `out` (`Color *out`): Output or data buffer.

**Returns:**

- `void`: No return value.

> Header contract: tinte del campo

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_CarveColumn`

```c
void RL3D_CarveColumn(float x, float z, float w, float d);
```

Public operation `Carve Column`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `z` (`float z`): Z coordinate.
- `w` (`float w`): Parameter `w`; see the header contract.
- `d` (`float d`): Parameter `d`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: oclusores: huella XZ de un obstaculo (columna, muro) que proyecta sombra

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ClearOccluders`

```c
void RL3D_ClearOccluders(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ClearShadows`

```c
void RL3D_ClearShadows(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: proyecta una elipse), nitida a resolucion de pantalla.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddShadowBox`

```c
void RL3D_AddShadowBox(Vector3 center, Vector3 half);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `center` (`Vector3 center`): Parameter `center`; see the header contract.
- `half` (`Vector3 half`): Parameter `half`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddShadowSphere`

```c
void RL3D_AddShadowSphere(Vector3 center, float radius);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `center` (`Vector3 center`): Parameter `center`; see the header contract.
- `radius` (`float radius`): Parameter `radius`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddShadowPoints`

```c
void RL3D_AddShadowPoints(const Vector3 *pts, int n);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `pts` (`const Vector3 *pts`): Parameter `pts`; see the header contract.
- `n` (`int n`): Count, capacity, or limit.

**Returns:**

- `void`: No return value.

> Header contract: Copia los puntos; puedes reutilizar/liberar el arreglo tras llamar.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddShadowModel`

```c
void RL3D_AddShadowModel(Model model, Vector3 pos);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `model` (`Model model`): Parameter `model`; see the header contract.
- `pos` (`Vector3 pos`): Parameter `pos`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: -> caja proyectora en 1 call (torres, pilares, props importados)

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ApplyFloor`

```c
void RL3D_ApplyFloor(void);
```

Public operation `Apply Floor`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: dentro de BeginMode3D, tras la escena

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ApplyShadows`

```c
void RL3D_ApplyShadows(Camera cam);
```

Public operation `Apply Shadows`; see the header contract for exact behavior.

**Args:**

- `cam` (`Camera cam`): Parameter `cam`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: tick de luces del frame; llamar ANTES de

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ApplyGlows`

```c
void RL3D_ApplyGlows(Camera cam);
```

Public operation `Apply Glows`; see the header contract for exact behavior.

**Args:**

- `cam` (`Camera cam`): Parameter `cam`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: dentro de BeginMode3D, tras ApplyFloor

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ApplyVeil`

```c
void RL3D_ApplyVeil(void);
```

Public operation `Apply Veil`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: fuera de BeginMode3D (pantalla)

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_AddWall`

```c
void RL3D_AddWall(Vector3 a, Vector3 b, float h);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `a` (`Vector3 a`): Parameter `a`; see the header contract.
- `b` (`Vector3 b`): Parameter `b`; see the header contract.
- `h` (`float h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: a,b = extremos de la base (y=0), h = altura.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ClearWalls`

```c
void RL3D_ClearWalls(void);
```

Clears the requested state.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_ApplyWalls`

```c
void RL3D_ApplyWalls(void);
```

Public operation `Apply Walls`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: Requiere que ApplyShadows o ApplyFloor se hayan llamado antes este frame.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetWallDepthTest`

```c
void RL3D_SetWallDepthTest(bool on);
```

Sets the requested value or state.

**Args:**

- `on` (`bool on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: cercanos al muro).

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_VertexLight`

```c
void RL3D_VertexLight(Mesh *mesh, Matrix transform);
```

Public operation `Vertex Light`; see the header contract for exact behavior.

**Args:**

- `mesh` (`Mesh *mesh`): Parameter `mesh`; see the header contract.
- `transform` (`Matrix transform`): Parameter `transform`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: nVertices x nLuces, trivial en meshes low-poly.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_SetVertexOcclusion`

```c
void RL3D_SetVertexOcclusion(bool on);
```

Sets the requested value or state.

**Args:**

- `on` (`bool on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: oclusor tambien se bloquea.

Source: `modules/rlight/src/rlight3d.h`.

##### `RL3D_DebugShadowCell`

```c
unsigned char RL3D_DebugShadowCell(int gx, int gz);
```

Public operation `Debug Shadow Cell`; see the header contract for exact behavior.

**Args:**

- `gx` (`int gx`): Parameter `gx`; see the header contract.
- `gz` (`int gz`): Parameter `gz`; see the header contract.

**Returns:**

- `unsigned char`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: suelo (255 = sin sombra). No usar en juego.

Source: `modules/rlight/src/rlight3d.h`.

##### `RLC_Flicker`

```c
float RLC_Flicker(const RLLight *l, float time);
```

Public operation `Flicker`; see the header contract for exact behavior.

**Args:**

- `l` (`const RLLight *l`): Parameter `l`; see the header contract.
- `time` (`float time`): Parameter `time`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Factor de parpadeo analogico (1 = sin cambio)

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_StyleLevel`

```c
float RLC_StyleLevel(const char *style, float time, float fps);
```

Public operation `Style Level`; see the header contract for exact behavior.

**Args:**

- `style` (`const char *style`): Parameter `style`; see the header contract.
- `time` (`float time`): Parameter `time`; see the header contract.
- `fps` (`float fps`): Parameter `fps`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Nivel de un light style de Quake en el instante time (0..1)

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_Effective`

```c
float RLC_Effective(const RLLight *l, float time);
```

Public operation `Effective`; see the header contract for exact behavior.

**Args:**

- `l` (`const RLLight *l`): Parameter `l`; see the header contract.
- `time` (`float time`): Parameter `time`; see the header contract.

**Returns:**

- `float`: Numeric result; see the header contract for units and error handling.

> Header contract: Intensidad efectiva: base (o fade en curso) x estilo/flicker, 0..1

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_LightTick`

```c
void RLC_LightTick(RLLight *l, float dt);
```

Public operation `Light Tick`; see the header contract for exact behavior.

**Args:**

- `l` (`RLLight *l`): Parameter `l`; see the header contract.
- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: Avanza el reloj de fade de la luz (llamar 1 vez por frame)

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_Fade`

```c
void RLC_Fade(RLLight *l, float target, float dur, float time);
```

Public operation `Fade`; see the header contract for exact behavior.

**Args:**

- `l` (`RLLight *l`): Parameter `l`; see the header contract.
- `target` (`float target`): Parameter `target`; see the header contract.
- `dur` (`float dur`): Parameter `dur`; see the header contract.
- `time` (`float time`): Parameter `time`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Lanza un fade de la intensidad actual hacia target en dur segundos

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_InitGrid`

```c
void RLC_InitGrid(RLGrid *g, int w, int h);
```

Initializes the module or object.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_FreeGrid`

```c
void RLC_FreeGrid(RLGrid *g);
```

Public operation `Free Grid`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_Frame`

```c
void RLC_Frame(RLGrid *g);
```

Public operation `Frame`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: frame anterior) o limpia si decay = 0.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_SetOcc`

```c
void RLC_SetOcc(RLGrid *g, int cx, int cy, int value);
```

Sets the requested value or state.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `cx` (`int cx`): Parameter `cx`; see the header contract.
- `cy` (`int cy`): Parameter `cy`; see the header contract.
- `value` (`int value`): Parameter `value`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Oclusion (sombras). Marcar celdas bloqueadas antes de splattear.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_ClearOcc`

```c
void RLC_ClearOcc(RLGrid *g);
```

Clears the requested state.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_Splat`

```c
void RLC_Splat(RLGrid *g, const RLC_SplatInfo *si);
```

Public operation `Splat`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `si` (`const RLC_SplatInfo *si`): Parameter `si`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: con dilatacion de 1 celda) y, si es spot, el cono.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_Quantize`

```c
void RLC_Quantize(RLGrid *g, int levels);
```

Public operation `Quantize`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `levels` (`int levels`): Parameter `levels`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Cuantiza los niveles en 'levels' escalones (0 = suave). Look retro.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_QuantizeRect`

```c
void RLC_QuantizeRect(RLGrid *g, int levels, int x0, int y0, int x1, int y1);
```

Public operation `Quantize Rect`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `levels` (`int levels`): Parameter `levels`; see the header contract.
- `x0` (`int x0`): Parameter `x0`; see the header contract.
- `y0` (`int y0`): Parameter `y0`; see the header contract.
- `x1` (`int x1`): Parameter `x1`; see the header contract.
- `y1` (`int y1`): Parameter `y1`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_PackVeil`

```c
void RLC_PackVeil(RLGrid *g, Color ambient, unsigned char *rgba);
```

Public operation `Pack Veil`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `ambient` (`Color ambient`): Parameter `ambient`; see the header contract.
- `rgba` (`unsigned char *rgba`): Parameter `rgba`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: a = nivel). gain > 1 para que el charco atraviese el velo.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_PackGlow`

```c
void RLC_PackGlow(RLGrid *g, unsigned char *rgba, float gain);
```

Public operation `Pack Glow`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `rgba` (`unsigned char *rgba`): Parameter `rgba`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_PackGlowRect`

```c
void RLC_PackGlowRect(RLGrid *g, unsigned char *rgba, float gain, int x0, int y0, int x1, int y1);
```

Public operation `Pack Glow Rect`; see the header contract for exact behavior.

**Args:**

- `g` (`RLGrid *g`): Parameter `g`; see the header contract.
- `rgba` (`unsigned char *rgba`): Parameter `rgba`; see the header contract.
- `gain` (`float gain`): Parameter `gain`; see the header contract.
- `x0` (`int x0`): Parameter `x0`; see the header contract.
- `y0` (`int y0`): Parameter `y0`; see the header contract.
- `x1` (`int x1`): Parameter `x1`; see the header contract.
- `y1` (`int y1`): Parameter `y1`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/rlight/src/rlight_core.h`.

##### `RLC_GenGradient`

```c
Texture2D RLC_GenGradient(int quality);
```

Public operation `Gen Gradient`; see the header contract for exact behavior.

**Args:**

- `quality` (`int quality`): Parameter `quality`; see the header contract.

**Returns:**

- `Texture2D`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: Degradado radial 256x256 para el brillo aditivo (generar UNA vez).

Source: `modules/rlight/src/rlight_core.h`.

## `telemetry`

### Headers

- `modules/telemetry/src/rld.h`
- `modules/telemetry/src/rld_raylib.h`
- `modules/telemetry/src/rlt.h`
- `modules/telemetry/src/rlt_raylib.h`

#### Public types

- `RLD_Prim`
- `RLD_PrimGhost`
- `RLTO_State`
- `RLT_Channel`
- `RLT_ClockFn`
- `RLT_Info`
- `RLT_Zone`

#### Public macros and constants

- `RLD_MAX_PRIMS`
- `RLD_VERSION`
- `RLTO_BAR_W`
- `RLTO_MAX_ROWS`
- `RLT_CAP_PER_FRAME`
- `RLT_CAP_SUMMARY`
- `RLT_ENDZ`
- `RLT_HISTORY`
- `RLT_MAX_CHANNELS`
- `RLT_MAX_DEPTH`
- `RLT_NAME_MAX`
- `RLT_SCOPE`

#### Functions

##### `RLD_ColorRGB`

```c
int RLD_ColorRGB(int color_index);
```

Public operation `Color RGB`; see the header contract for exact behavior.

**Args:**

- `color_index` (`int color_index`): Parameter `color_index`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0xRRGGBB o -1 si índice inválido

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Init`

```c
void RLD_Init(void);
```

Initializes the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: paleta y contadores; lista vacía

Source: `modules/telemetry/src/rld.h`.

##### `RLD_BeginFrame`

```c
void RLD_BeginFrame(void);
```

Begins the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: decae la persistencia; purga muertas

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Line2`

```c
bool RLD_Line2(float x0, float y0, float x1, float y1, int color, int persist);
```

Public operation `Line2`; see the header contract for exact behavior.

**Args:**

- `x0` (`float x0`): Parameter `x0`; see the header contract.
- `y0` (`float y0`): Parameter `y0`; see the header contract.
- `x1` (`float x1`): Parameter `x1`; see the header contract.
- `y1` (`float y1`): Parameter `y1`; see the header contract.
- `color` (`int color`): Parameter `color`; see the header contract.
- `persist` (`int persist`): Parameter `persist`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Circle2`

```c
bool RLD_Circle2(float cx, float cy, float r, int color, int persist);
```

Public operation `Circle2`; see the header contract for exact behavior.

**Args:**

- `cx` (`float cx`): Parameter `cx`; see the header contract.
- `cy` (`float cy`): Parameter `cy`; see the header contract.
- `r` (`float r`): Parameter `r`; see the header contract.
- `color` (`int color`): Parameter `color`; see the header contract.
- `persist` (`int persist`): Parameter `persist`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Box2`

```c
bool RLD_Box2(float x0, float y0, float x1, float y1, int color, int persist);
```

Public operation `Box2`; see the header contract for exact behavior.

**Args:**

- `x0` (`float x0`): Parameter `x0`; see the header contract.
- `y0` (`float y0`): Parameter `y0`; see the header contract.
- `x1` (`float x1`): Parameter `x1`; see the header contract.
- `y1` (`float y1`): Parameter `y1`; see the header contract.
- `color` (`int color`): Parameter `color`; see the header contract.
- `persist` (`int persist`): Parameter `persist`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Line3`

```c
bool RLD_Line3(const float p0[3], const float p1[3], int color, int persist);
```

Public operation `Line3`; see the header contract for exact behavior.

**Args:**

- `p0` (`const float p0[3]`): Parameter `p0`; see the header contract.
- `p1` (`const float p1[3]`): Parameter `p1`; see the header contract.
- `color` (`int color`): Parameter `color`; see the header contract.
- `persist` (`int persist`): Parameter `persist`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Box3`

```c
bool RLD_Box3(const float mn[3], const float mx[3], int color, int persist);
```

Public operation `Box3`; see the header contract for exact behavior.

**Args:**

- `mn` (`const float mn[3]`): Parameter `mn`; see the header contract.
- `mx` (`const float mx[3]`): Parameter `mx`; see the header contract.
- `color` (`int color`): Parameter `color`; see the header contract.
- `persist` (`int persist`): Parameter `persist`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Count`

```c
int RLD_Count(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Get`

```c
bool RLD_Get(int index, RLD_Prim* out);
```

Gets the requested value or state.

**Args:**

- `index` (`int index`): Item index.
- `out` (`RLD_Prim* out`): Output or data buffer.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

> Header contract: orden de emisión, estable

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Added`

```c
int RLD_Added(void);
```

Adds an item and returns its identifier or a status code.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: primitivas admitidas desde Init

Source: `modules/telemetry/src/rld.h`.

##### `RLD_Dropped`

```c
int RLD_Dropped(void);
```

Public operation `Dropped`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: primitivas descartadas por presupuesto

Source: `modules/telemetry/src/rld.h`.

##### `RLD_ByType`

```c
int RLD_ByType(int type);
```

Public operation `By Type`; see the header contract for exact behavior.

**Args:**

- `type` (`int type`): Mode, kind, or flags.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: vivas por tipo, o -1 si tipo inválido

Source: `modules/telemetry/src/rld.h`.

##### `RLD_ColorOf`

```c
static inline Color RLD_ColorOf(const RLD_Prim* p);
```

Public operation `Color Of`; see the header contract for exact behavior.

**Args:**

- `p` (`const RLD_Prim* p`): Parameter `p`; see the header contract.

**Returns:**

- `Color`: Requested value or status; see the header contract for ownership and error handling.

> Header contract: rld_raylib.h — capa fina de dibujo del debug draw (P-08, módulo 14). SOLO DIBUJA lo que el núcleo rld decidió: recorre las primitivas vivas y las traduce a llamadas raylib. No decide nada (S2/S5: la capa aplica). Header-only: incluye "raylib.h" ANTES que este archivo (real o stub). El núcleo rld no depende de raylib. RLD_Draw2D(void) → LINE2/CIRCLE2/BOX2 (modo 2D, tras EndMode2D no) RLD_Draw3D(voi

Source: `modules/telemetry/src/rld_raylib.h`.

##### `RLD_Draw2D`

```c
static inline void RLD_Draw2D(void);
```

Draws the requested primitive or entity.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rld_raylib.h`.

##### `RLD_Draw3D`

```c
static inline void RLD_Draw3D(void);
```

Draws the requested primitive or entity.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rld_raylib.h`.

##### `RLT_Init`

```c
void RLT_Init(double frameBudgetMs);
```

Initializes the module or object.

**Args:**

- `frameBudgetMs` (`double frameBudgetMs`): Parameter `frameBudgetMs`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0 = sin presupuesto global

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Shutdown`

```c
void RLT_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_SetClock`

```c
void RLT_SetClock(RLT_ClockFn fn, void *user);
```

Sets the requested value or state.

**Args:**

- `fn` (`RLT_ClockFn fn`): Parameter `fn`; see the header contract.
- `user` (`void *user`): Parameter `user`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: defecto: monotonic del sistema

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_SetEnabled`

```c
void RLT_SetEnabled(int on);
```

Sets the requested value or state.

**Args:**

- `on` (`int on`): Parameter `on`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: soft-toggle en runtime (defecto 1)

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_FrameBegin`

```c
void RLT_FrameBegin(void);
```

Public operation `Frame Begin`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_FrameEnd`

```c
void RLT_FrameEnd(void);
```

Public operation `Frame End`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: cierra scopes colgados, agrega, captura

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Begin`

```c
int RLT_Begin(const char *name);
```

Begins the requested operation.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: devuelve id de canal (-1 si lleno/off)

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_End`

```c
void RLT_End(void);
```

Ends the requested operation.

**Args:**

- None.

**Returns:**

- `void`: No return value.

> Header contract: cierra el scope abierto mas reciente

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Count`

```c
int RLT_Count(const char *name, int delta);
```

Returns the number of tracked items.

**Args:**

- `name` (`const char *name`): Name or tag.
- `delta` (`int delta`): Time step or interval.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Gauge`

```c
int RLT_Gauge(const char *name, double value);
```

Public operation `Gauge`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.
- `value` (`double value`): Parameter `value`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Budget`

```c
void RLT_Budget(const char *name, double ms);
```

Public operation `Budget`; see the header contract for exact behavior.

**Args:**

- `name` (`const char *name`): Name or tag.
- `ms` (`double ms`): Parameter `ms`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: presupuesto por canal

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_N`

```c
int RLT_N(void);
```

Public operation `N`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: canales creados

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Get`

```c
int RLT_Get(int index, RLT_Info *out);
```

Gets the requested value or state.

**Args:**

- `index` (`int index`): Item index.
- `out` (`RLT_Info *out`): Output or data buffer.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_Find`

```c
int RLT_Find(const char *name);
```

Finds an item and returns its identifier or a not-found value.

**Args:**

- `name` (`const char *name`): Name or tag.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id de canal o -1

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_FrameMs`

```c
double RLT_FrameMs(void);
```

Public operation `Frame Ms`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `double`: Numeric result; see the header contract for units and error handling.

> Header contract: duracion medida del ultimo frame

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_FrameOverBudget`

```c
int RLT_FrameOverBudget(void);
```

Public operation `Frame Over Budget`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 1 si el frame paso el presupuesto global

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_CaptureStart`

```c
void RLT_CaptureStart(FILE *f, int mode);
```

Captures the requested state or frame.

**Args:**

- `f` (`FILE *f`): Parameter `f`; see the header contract.
- `mode` (`int mode`): Mode, kind, or flags.

**Returns:**

- `void`: No return value.

> Header contract: f=NULL imprime a stdout

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_CaptureStop`

```c
void RLT_CaptureStop(void);
```

Captures the requested state or frame.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt.h`.

##### `RLT_FrameChecksum`

```c
unsigned long RLT_FrameChecksum(void);
```

Public operation `Frame Checksum`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `unsigned long`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: checksum del ULTIMO frame

Source: `modules/telemetry/src/rlt.h`.

##### `RLTO_SetQuality`

```c
static inline void RLTO_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_GetQuality`

```c
static inline int RLTO_GetQuality(void);
```

Gets the requested value or state.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_SetPos`

```c
static inline void RLTO_SetPos(int x, int y);
```

Sets the requested value or state.

**Args:**

- `x` (`int x`): X coordinate.
- `y` (`int y`): Y coordinate.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_SetScale`

```c
static inline void RLTO_SetScale(float pxPerMs);
```

Sets the requested value or state.

**Args:**

- `pxPerMs` (`float pxPerMs`): Parameter `pxPerMs`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_Hotkeys`

```c
static inline void RLTO_Hotkeys(void);
```

Public operation `Hotkeys`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_bar`

```c
static inline void RLTO_bar(float x, float y, float w, float frac, int over);
```

Public operation `bar`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `w` (`float w`): Parameter `w`; see the header contract.
- `frac` (`float frac`): Parameter `frac`; see the header contract.
- `over` (`int over`): Parameter `over`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_spark`

```c
static inline void RLTO_spark(float x, float y, const float *hist, int len, float maxV, int over);
```

Public operation `spark`; see the header contract for exact behavior.

**Args:**

- `x` (`float x`): X coordinate.
- `y` (`float y`): Y coordinate.
- `hist` (`const float *hist`): Parameter `hist`; see the header contract.
- `len` (`int len`): Parameter `len`; see the header contract.
- `maxV` (`float maxV`): Parameter `maxV`; see the header contract.
- `over` (`int over`): Parameter `over`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

##### `RLTO_Draw`

```c
static inline void RLTO_Draw(void);
```

Draws the requested primitive or entity.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/telemetry/src/rlt_raylib.h`.

## `textures`

### Headers

- `modules/textures/src/rl_tex.h`
- `modules/textures/src/rl_tex_raylib.h`

#### Public types

- `RL_TEX_Anim`
- `RL_TEX_Blend`
- `RL_TEX_Canvas`
- `RL_TEX_Decal`
- `RL_TEX_Ease`
- `RL_TEX_Stream`

#### Public macros and constants

- `RL_TEX_ATLAS_SIZE`
- `RL_TEX_MAX_DECALS`
- `RL_TEX_MAX_TEXSIZE`
- `RL_TEX_MAX_TEXTURES`
- `RL_TEX_STREAM_GRID`
- `RL_TEX_STREAM_PAGE`
- `RL_TEX_STREAM_PAGES`

#### Functions

##### `RL_TEX_AddAnim`

```c
int RL_TEX_AddAnim(const RL_TEX_Anim *cfg);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `cfg` (`const RL_TEX_Anim *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id >= 0, -1 invalido/lleno

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_SetAnim`

```c
void RL_TEX_SetAnim(int id, const RL_TEX_Anim *cfg);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `cfg` (`const RL_TEX_Anim *cfg`): Configuration values.

**Returns:**

- `void`: No return value.

> Header contract: editar (t a 0)

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_RemoveAnim`

```c
void RL_TEX_RemoveAnim(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: swap-with-last

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AnimCount`

```c
int RL_TEX_AnimCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AnimTick`

```c
void RL_TEX_AnimTick(float dt);
```

Public operation `Anim Tick`; see the header contract for exact behavior.

**Args:**

- `dt` (`float dt`): Time step or interval.

**Returns:**

- `void`: No return value.

> Header contract: avanza canales y pinta decals

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AtlasBuild`

```c
int RL_TEX_AtlasBuild(void);
```

Public operation `Atlas Build`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok, -1 vacio/interno

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AtlasPixels`

```c
const uint8_t * RL_TEX_AtlasPixels(void);
```

Public operation `Atlas Pixels`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `const uint8_t *`: Pointer to the requested data, or `NULL` on failure when documented.

> Header contract: ATLAS_SIZE x ATLAS_SIZE x RGBA

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AtlasSize`

```c
int RL_TEX_AtlasSize(void);
```

Public operation `Atlas Size`; see the header contract for exact behavior.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: RL_TEX_ATLAS_SIZE

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AtlasRegion`

```c
int RL_TEX_AtlasRegion(int texId, float *u0, float *v0, float *w, float *h);
```

Public operation `Atlas Region`; see the header contract for exact behavior.

**Args:**

- `texId` (`int texId`): Item identifier.
- `u0` (`float *u0`): Parameter `u0`; see the header contract.
- `v0` (`float *v0`): Parameter `v0`; see the header contract.
- `w` (`float *w`): Parameter `w`; see the header contract.
- `h` (`float *h`): Parameter `h`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Region UV de una textura dentro del atlas (esquina sup-izq + tamano en UV 0..1). -1 si no hay atlas construido o texId invalido.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Init`

```c
int RL_TEX_Init(uint32_t seed);
```

Initializes the module or object.

**Args:**

- `seed` (`uint32_t seed`): Random seed for deterministic behavior.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: 0 = ok

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Shutdown`

```c
void RL_TEX_Shutdown(void);
```

Releases resources held by the module or object.

**Args:**

- None.

**Returns:**

- `void`: No return value.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AddTexture`

```c
int RL_TEX_AddTexture(const uint8_t *rgba, int w, int h);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `rgba` (`const uint8_t *rgba`): Parameter `rgba`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Importa bytes RGBA (w*h*4). Devuelve texId >= 0, -1 si no cabe.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_TextureCount`

```c
int RL_TEX_TextureCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_TextureSize`

```c
int RL_TEX_TextureSize(int texId, int *w, int *h);
```

Public operation `Texture Size`; see the header contract for exact behavior.

**Args:**

- `texId` (`int texId`): Item identifier.
- `w` (`int *w`): Parameter `w`; see the header contract.
- `h` (`int *h`): Parameter `h`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_TexturePixels`

```c
const uint8_t * RL_TEX_TexturePixels(int texId);
```

Public operation `Texture Pixels`; see the header contract for exact behavior.

**Args:**

- `texId` (`int texId`): Item identifier.

**Returns:**

- `const uint8_t *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_AddDecal`

```c
int RL_TEX_AddDecal(const RL_TEX_Decal *cfg);
```

Adds an item and returns its identifier or a status code.

**Args:**

- `cfg` (`const RL_TEX_Decal *cfg`): Configuration values.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: id >= 0, -1 si lleno

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_DecalCount`

```c
int RL_TEX_DecalCount(void);
```

Returns the number of tracked items.

**Args:**

- None.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_GetDecal`

```c
const RL_TEX_Decal * RL_TEX_GetDecal(int id);
```

Gets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `const RL_TEX_Decal *`: Pointer to the requested data, or `NULL` on failure when documented.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_SetDecal`

```c
void RL_TEX_SetDecal(int id, const RL_TEX_Decal *cfg);
```

Sets the requested value or state.

**Args:**

- `id` (`int id`): Item identifier.
- `cfg` (`const RL_TEX_Decal *cfg`): Configuration values.

**Returns:**

- `void`: No return value.

> Header contract: editar EN VIVO

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_RemoveDecal`

```c
void RL_TEX_RemoveDecal(int id);
```

Removes the requested item.

**Args:**

- `id` (`int id`): Item identifier.

**Returns:**

- `void`: No return value.

> Header contract: swap-with-last

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Pick`

```c
int RL_TEX_Pick(float u, float v);
```

Public operation `Pick`; see the header contract for exact behavior.

**Args:**

- `u` (`float u`): Parameter `u`; see the header contract.
- `v` (`float v`): Parameter `v`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Decal visible mas alto bajo el punto UV; -1 si ninguno.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Save`

```c
int RL_TEX_Save(const char *path);
```

Saves state to the supplied destination.

**Args:**

- `path` (`const char *path`): File path or name.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Formato binario versionado: magic RL_TEX + version + decals + CRC. 0 = ok, -1 = no se pudo abrir, -2 = magic/version/CRC invalido.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Load`

```c
int RL_TEX_Load(const char *path);
```

Loads state from the supplied source.

**Args:**

- `path` (`const char *path`): File path or name.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_Compose`

```c
void RL_TEX_Compose(uint8_t *canvas, int w, int h);
```

Public operation `Compose`; see the header contract for exact behavior.

**Args:**

- `canvas` (`uint8_t *canvas`): Parameter `canvas`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Compone la bandeja visible sobre un lienzo RGBA w*h*4 (El consumidor provee el buffer; puede ser NULL para medir solo el recorrido).

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_SetQuality`

```c
void RL_TEX_SetQuality(int q);
```

Sets the requested value or state.

**Args:**

- `q` (`int q`): Parameter `q`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: 0..3: paso de pixeles 1/1/2/4

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamInit`

```c
void RL_TEX_StreamInit(RL_TEX_Stream *s);
```

Public operation `Stream Init`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: maxEvict = 2

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamAcquire`

```c
int RL_TEX_StreamAcquire(RL_TEX_Stream *s, int32_t user, int *pageOut);
```

Public operation `Stream Acquire`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `user` (`int32_t user`): Parameter `user`; see the header contract.
- `pageOut` (`int *pageOut`): Parameter `pageOut`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Adquiere pagina para 'user' (handle del host). Si YA posee una, la devuelve (hit, tocada). Si no, toma la libre mas baja; si no hay, evicta la LRU respetando el presupuesto del frame. 0 = ok (*pageOut), -1 = argumentos malos o presupuesto agotado este frame.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamTouch`

```c
void RL_TEX_StreamTouch(RL_TEX_Stream *s, int page);
```

Public operation `Stream Touch`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `page` (`int page`): Parameter `page`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: marca uso

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamRelease`

```c
void RL_TEX_StreamRelease(RL_TEX_Stream *s, int page);
```

Public operation `Stream Release`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `page` (`int page`): Parameter `page`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: libera slot

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamFrame`

```c
void RL_TEX_StreamFrame(RL_TEX_Stream *s);
```

Public operation `Stream Frame`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: frame++, resetea contadores

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamBudget`

```c
void RL_TEX_StreamBudget(RL_TEX_Stream *s, int maxEvict);
```

Public operation `Stream Budget`; see the header contract for exact behavior.

**Args:**

- `s` (`RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `maxEvict` (`int maxEvict`): Parameter `maxEvict`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamRegion`

```c
int RL_TEX_StreamRegion(const RL_TEX_Stream *s, int page, int *x, int *y);
```

Public operation `Stream Region`; see the header contract for exact behavior.

**Args:**

- `s` (`const RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `page` (`int page`): Parameter `page`; see the header contract.
- `x` (`int *x`): X coordinate.
- `y` (`int *y`): Y coordinate.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: Region en pixeles del atlas: x=(page%grid)*pagePx, y=(page/grid)*pagePx. 0 = ok, -1 = pagina fuera de rango.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamOwner`

```c
int RL_TEX_StreamOwner(const RL_TEX_Stream *s, int page);
```

Public operation `Stream Owner`; see the header contract for exact behavior.

**Args:**

- `s` (`const RL_TEX_Stream *s`): Parameter `s`; see the header contract.
- `page` (`int page`): Parameter `page`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

> Header contract: -1 libre

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_StreamFree`

```c
int RL_TEX_StreamFree(const RL_TEX_Stream *s);
```

Public operation `Stream Free`; see the header contract for exact behavior.

**Args:**

- `s` (`const RL_TEX_Stream *s`): Parameter `s`; see the header contract.

**Returns:**

- `int`: Status code, identifier, count, or numeric result; see the header contract for exact semantics.

Source: `modules/textures/src/rl_tex.h`.

##### `RL_TEX_CanvasInit`

```c
static inline bool RL_TEX_CanvasInit(RL_TEX_Canvas *c, int w, int h);
```

Public operation `Canvas Init`; see the header contract for exact behavior.

**Args:**

- `c` (`RL_TEX_Canvas *c`): Parameter `c`; see the header contract.
- `w` (`int w`): Parameter `w`; see the header contract.
- `h` (`int h`): Parameter `h`; see the header contract.

**Returns:**

- `bool`: Boolean status or value; see the header contract.

Source: `modules/textures/src/rl_tex_raylib.h`.

##### `RL_TEX_CanvasUpload`

```c
static inline void RL_TEX_CanvasUpload(RL_TEX_Canvas *c);
```

Public operation `Canvas Upload`; see the header contract for exact behavior.

**Args:**

- `c` (`RL_TEX_Canvas *c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Sube el lienzo compuesto (llamar DESPUES de RL_TEX_Compose).

Source: `modules/textures/src/rl_tex_raylib.h`.

##### `RL_TEX_CanvasDraw`

```c
static inline void RL_TEX_CanvasDraw(const RL_TEX_Canvas *c, Rectangle dst);
```

Public operation `Canvas Draw`; see the header contract for exact behavior.

**Args:**

- `c` (`const RL_TEX_Canvas *c`): Parameter `c`; see the header contract.
- `dst` (`Rectangle dst`): Parameter `dst`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/textures/src/rl_tex_raylib.h`.

##### `RL_TEX_CanvasShutdown`

```c
static inline void RL_TEX_CanvasShutdown(RL_TEX_Canvas *c);
```

Public operation `Canvas Shutdown`; see the header contract for exact behavior.

**Args:**

- `c` (`RL_TEX_Canvas *c`): Parameter `c`; see the header contract.

**Returns:**

- `void`: No return value.

Source: `modules/textures/src/rl_tex_raylib.h`.

##### `RL_TEX_DrawDecalFrame`

```c
static inline void RL_TEX_DrawDecalFrame(int id, Rectangle dst, Color col);
```

Draws the requested primitive or entity.

**Args:**

- `id` (`int id`): Item identifier.
- `dst` (`Rectangle dst`): Parameter `dst`; see the header contract.
- `col` (`Color col`): Parameter `col`; see the header contract.

**Returns:**

- `void`: No return value.

> Header contract: Marco del decal indicado (feedback de seleccion/drag).

Source: `modules/textures/src/rl_tex_raylib.h`.
