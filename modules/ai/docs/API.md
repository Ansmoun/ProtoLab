# API — IA (11)

Header: `src/rl_ai.h`. Compile-out: `-DRL_AI_DISABLED` (stubs vacíos).

## Ciclo de vida

| Función | Descripción |
|---|---|
| `int RL_AI_Init(uint32_t seed)` | Reserva estática + semilla determinista. 0 = ok. |
| `void RL_AI_Shutdown(void)` | Libera todo (memset estático, sin malloc). |
| `int RL_AI_AddAgent(const RL_AI_AgentCfg*)` | Alta de agente. Devuelve id ≥ 0, -1 si `RL_AI_MAX_AGENTS` (128) lleno. |
| `int RL_AI_AgentCount(void)` | Agentes vivos. |

## `RL_AI_AgentCfg` — la personalidad es la tabla

```c
typedef struct RL_AI_AgentCfg {
    float pos[3];        // posición inicial
    float maxSpeed;      // unidades/s   (0 → 1)
    float turnRate;      // rad/s, giro máximo (0 → 3)
    float arriveRadius;  // a <= esto del objetivo: frena
    float seeRange;      // alcance de visión (persecución)
    float seeFovDeg;     // cono de visión; 180 = omnidireccional
    float panicRange;    // amenaza a <= esto: huir
    float wanderAmp;     // rad, amplitud del errar
    float wanderFreq;    // Hz del errar (0 → 1)
    bool  seekEnabled, fleeEnabled, wanderEnabled;
    RL_AI_Plane plane;    // RL_AI_PLANE_2D (X,Y) | RL_AI_PLANE_3D (X,Y,Z)
} RL_AI_AgentCfg;
```

## Configuración en caliente

| Función | Descripción |
|---|---|
| `RL_AI_SetTarget(int id, const float pos[3])` | Objetivo de persecución. |
| `RL_AI_SetThreat(int id, const float pos[3])` | Posición de la amenaza. |
| `RL_AI_SetThreatActive(int id, bool)` | Amenaza ON/OFF. |
| `RL_AI_SetParams(int id, const RL_AI_AgentCfg*)` | Re-parametrizar en vivo (cambia personalidad sin recrear). |
| `RL_AI_SetQuality(int q)` | 0..3 → decidir cada 8/4/2/1 Ticks. |

## Tick

`void RL_AI_Tick(float dt)` — dt en segundos. Cada Tick:
1. **Decidir** (cada N según calidad): prioridad fija HUIR (amenaza ≤ panicRange)
   > PERSEGUIR (objetivo visible: rango + cono) > ERRAR > quieto.
2. **Steering**: girar hacia la dirección deseada como mucho `turnRate·dt`
   rad; avanzar `maxSpeed` (con escala de arrive al acercarse).
3. **Integrar**: `pos += vel·dt` (Z solo en 3D).

**Convención 3D** (raylib Y-arriba): el heading mueve el plano del suelo
**X,Z**; la altura **Y** sigue al objetivo con deriva vertical amortiguada
(±60% de maxSpeed). Las distancias de decisión, llegada (`arriveRadius`) y
visión (`RL_AI_CanSee`) son 3D completas.

## Consulta

| Función | Descripción |
|---|---|
| `const float* RL_AI_GetPos(int id)` | Posición actual (id fuera de rango → {0,0,0}). |
| `const float* RL_AI_GetVel(int id)` | Velocidad actual. |
| `RL_AI_State RL_AI_GetState(int id)` | `RL_AI_IDLE / RL_AI_WANDER / RL_AI_SEEK / RL_AI_FLEE`. |
| `const char* RL_AI_StateName(int id)` | "IDLE"/"WANDER"/"SEEK"/"FLEE". |

## Percepción pura

```c
bool RL_AI_CanSee(int id, const float targetPos[3], float range, float fovDeg);
```
Distancia ≤ range Y dentro del cono `fovDeg` medido desde el rumbo actual
(`heading`). Sin estado, sin Tick: el juego la usa para SUS decisiones.

## Percepción multi-objetivo

```c
int RL_AI_NearestVisible(int id, const float *positions, int n);
```
De una lista plana de `n` posiciones candidatas (x,y,z consecutivos),
devuelve el ÍNDICE de la MÁS CERCANA que el agente ve (con SU seeRange y
SU seeFovDeg, vía `RL_AI_CanSee`). -1 si ninguna es visible, si la lista
es NULL o `n <= 0`. Escaneo lineal O(n), sin malloc.
32 candidatas medidas: 0.001 ms.

## Separación local

```c
void RL_AI_Separate(int id, const int *otherIds, int n, float radius, float strength);
```
Acumula, para el Tick siguiente, un empuje de repulsión alejándose de los
vecinos de `otherIds` que estén a menos de `radius` (kernel 1 - d/radius;
solapamiento exacto d≈0 → dirección determinista de ruido). En el
`RL_AI_Tick` el empuje se aplica como velocidad extra acotada a
`strength · maxSpeed` y se limpia. Llamar UNA vez por agente y frame,
ANTES del Tick. `radius <= 0`, `strength <= 0`, lista NULL, `n <= 0` o id
inválido = no-op (limpia cualquier empuje pendiente). O(n) por agente,
sin malloc; 31 vecinos medidos: 0.006 ms.

## Alarma propagada

```c
void RL_AI_SetAlarm(int originId, const int *hearerIds, int n, float radius, float seconds);
```
El agente `origin` (en pánico REAL: `threatActive`) "grita": los agentes
de `hearerIds` a distancia < `radius` que lo VEN (con su propio
`seeRange`/`seeFovDeg` vía CanSee) se contagian — huyen de la amenaza del
origin durante `seconds`, sin necesidad de ver al depredador (bypassa su
`panicRange`). Al expirar, la decisión vuelve a la normal. Llamar ANTES
del Tick, igual que `RL_AI_Separate`. El juego decide la cadena (un
contagiado puede ser origin del siguiente frame → propagación en onda).
O(n) por llamada, sin malloc. origin sin amenaza activa, listas
inválidas, `radius <= 0` o `seconds <= 0` = no-op.
origin + 31 hearers medidos: 0.00016 ms.

## Capa de dibujo (`src/rl_ai_raylib.h`)

```c
RL_AI_DrawCfg dc = RL_AI_DrawCfgDefault();  // size, drawCone, colores por estado
RL_AI_DrawAgent2D(id, &dc);                // un agente (triángulo orientado)
RL_AI_DrawAll2D(&dc);                      // todos
```
Colores por estado parametrizables (`colIdle/colWander/colSeek/colFlee`).
Helper público: `Color RL_AI_StateColor(RL_AI_DrawCfg *c, RL_AI_State s)` —
color del estado, el mismo que usan los draws (útil para HUD propio).

## Contrato

- Tick con 64 agentes ≤ 0.05 ms (medido: 0.00039 ms).
- Sin malloc; `RL_AI_MAX_AGENTS` estático (128 por defecto).
- Determinista: misma semilla → misma trayectoria (diff exacto 0.0).
- `-DRL_AI_DISABLED` compila fuera con stubs vacíos.
