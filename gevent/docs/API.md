# API.md — gevent (módulo 10, Eventos)

Referencia de la API pública de gevent v0.1. Cabecera única:
`src/gevent.h` (C99, sin dependencias). Ciclo como rlight/gsave/ginput:
`Init → suscripciones → Emit desde cualquier parte → Tick (punto fijo del
frame) → Shutdown`.

## Filosofía en 4 líneas

"Ocurre" (Emit) y "se ejecuta" (Tick) son momentos distintos: el emisor
encola, el bus despacha en UN punto fijo del frame, con prioridad
descendente y FIFO a igualdad. Todo con presupuestos fijos de la era
(cola y subscripciones pre-reservadas, cero malloc en el camino caliente)
y las garantías modernas (once, cooldown, desconexión segura, re-entrada
acotada).

## Ciclo de vida

```c
GEVResult GEV_Init(const GEVConfig* cfg); // NULL = defectos
void GEV_Tick(float deltaMs);  // UNA vez por frame, donde el juego decida
void GEV_Shutdown(void);
```

`GEVConfig` (todo parametrizable):

```c
typedef struct GEVConfig {
    uint32_t maxSubscribers;  // 0 = 64
    uint32_t maxQueue;        // 0 = 128
    uint32_t maxPerTick;      // 0 = sin límite (procesa todo lo pendiente)
    uint32_t maxDepth;        // profundidad de GEV_EmitNow; 0 = 1
} GEVConfig;
```

`GEV_Tick(deltaMs)`: procesa `min(pendientes, maxPerTick)` eventos con el
orden de prioridad; el reloj es el deltaMs que el juego pasa (determinista).

## Suscripción ("si X ocurre, ejecutar Y")

```c
typedef struct GEVEvent {
    const char* nombre;   // evento emitido
    void* payload;        // opaco: lo pone el emisor
    uint32_t tag;         // etiqueta del emisor (el consumidor decide)
} GEVEvent;

typedef void (*GEVCallback)(const GEVEvent* ev, void* userData);

int GEV_On(const char* evento, GEVCallback fn, void* userData, int prioridad);
int GEV_OnOnce(const char* evento, GEVCallback fn, void* userData,
               int prioridad);              // se desarma tras disparar 1 vez
GEVResult GEV_SetCooldown(int id, float ms);  // mínimo entre disparos
GEVResult GEV_Off(int id);                    // seguro en mitad de despacho
int GEV_Find(const char* evento);             // primer suscriptor activo (-1 = ninguno)
```

- Prioridad: MAYOR se ejecuta antes; a igualdad, FIFO (orden de
  suscripción). Determinista.
- Cooldown 0 = sin límite (defecto). Con cooldown, los ticks dentro de la
  ventana saltan al suscriptor sin consumir el evento para los demás.
- `GEV_Off` en mitad de despacho: el pase lo salta limpio (generación).

## Emisión

```c
GEVResult GEV_Emit(const char* evento, void* payload, uint32_t tag);
GEVResult GEV_EmitNow(const char* evento, void* payload, uint32_t tag);
uint32_t GEV_Pending(void);
```

- `GEV_Emit`: encola (O(1)); se ejecuta en el próximo `GEV_Tick`. Cola
  llena → `GEV_ERR_FULL` (explícito, la época no hace malloc por sorpresa).
- `GEV_EmitNow`: ejecuta AL INSTANTE (orden de prioridad igual), con
  profundidad `maxDepth`; un EmitNow dentro de un EmitNow profundo pasa a
  cola. Úsalo solo si el frame ya está en un punto seguro.
- Un `GEV_Emit` DENTRO de un callback: entra en la cola y se resuelve en
  el siguiente tick (cadenas de Doom, un paso por frame). Determinista.

## Triggers declarativos (v0.1.1)

```c
typedef struct GEVTriggerDef {
    const char* entrada; /* evento observado */
    const char* salida;  /* acción por defecto: emitir este evento (NULL = solo fn) */
    uint32_t veces;      /* ocurrencias necesarias; 0 = 1 */
    uint32_t ventanaMs;  /* 0 = sin ventana (cuentan siempre) */
    int prioridad;       /* orden de evaluación (desc; a igualdad FIFO) */
    GEVCallback fn;      /* opcional; corre inline al disparar */
    void* userData;
} GEVTriggerDef;

int GEV_Trigger(const GEVTriggerDef* def); /* id o -1 */
GEVResult GEV_TriggerOff(int id);
uint32_t GEV_TriggerCount(void);
```

- Se evalúa en `GEV_Tick`, DESPUÉS de despachar cada mensaje a los
  suscriptores: un mismo evento puede alimentar bus y triggers en el mismo
  tick, en orden determinista.
- Al llegar a `veces`: contador y ventana a cero, `fn` corre inline y
  `salida` se EMITE (encolada): llega a los suscriptores en el tick
  SIGUIENTE. Cadena X→Y→Z = un eslabón por frame.
- `ventanaMs > 0`: la ventana se abre con la PRIMERA ocurrencia; si expira
  con contador parcial, la cuenta vuelve a cero (combo perdido).
- `EmitNow` NO alimenta triggers: solo lo que pasa por el punto fijo del
  tick cuenta (el escape inmediato no dispara lógica declarativa).
- Sin acción (`salida == NULL && fn == NULL`): `-1`. Presupuesto:
  `maxTriggers` en `GEVConfig` (0 = 32); agotado = `-1`.

## Receta: gestos con triggers (sobre ginput, 12)

El doble-tap es un trigger de conteo sobre el borde de pulsación:

```c
/* ginput emite "jump_pressed"/"jump_released" (o el proyecto los emite
 * desde GI_Pressed en su tick); el trigger declara el gesto: */
GEVTriggerDef doble = {0};
doble.entrada = "jump_pressed";
doble.salida = "jump_doble";
doble.veces = 2;
doble.ventanaMs = 250; /* taps a menos de 250 ms */
GEV_Trigger(&doble);
```

El "hold" (mantener N ms) NO es un trigger de conteo: es la AUSENCIA del
borde de release dentro de una ventana — el proyecto lo mide con su reloj
(GI_Pressed + deltaMs) o emite "jump_hold" cuando su temporizador vence y
el trigger reacciona a ese evento. El módulo no adivina gestos: los bordes
son de input (12) y la composición es declarativa aquí.

Esta receta está VERIFICADA: `make gesto` (opcional, fuera del oráculo
headless) reproduce doble-tap en ventana, ventana vencida y hold-no-es-tap
sobre ginput real por API pública (12/12 checks, ASAN limpio).

## Diagnóstico

```c
typedef struct GEVStats {
    uint32_t subscribers;  // activos
    uint32_t emitted;      // emisiones totales (encoladas + inmediatas)
    uint32_t dispatched;   // despachos totales
    uint32_t skipped;      // saltos por cooldown
    uint32_t drops;        // rechazos por cola llena
} GEVStats;
const GEVStats* GEV_GetStats(void);
```

## Receta mínima

```c
#include "gevent.h"

static void respawn(const GEVEvent* ev, void* ud) { /* ... */ }

GEV_Init(NULL);
GEV_On("jugador_muere", respawn, &jugador, 10);
GEV_OnOnce("primer_bicho", logra_logro, NULL, 5);
GEV_SetCooldown(id_danio, 500.0f); // el daño no spammea

// por frame (punto fijo, p.ej. tras GI_Update):
GEV_Tick(frameTime * 1000.0f);

// desde cualquier sistema (input, físicas, el juego):
GEV_Emit("jugador_muere", &info_muerte, TAG_JUEGO);
```

## Errores comunes

- **"Mi callback nunca corre"** — ¿llamaste `GEV_Tick` este frame? ¿el
  evento se emitió DESPUÉS del Tick? (corre al siguiente). Mira
  `GEV_Pending` y `GEV_GetStats()->emitted`.
- **`GEV_ERR_FULL` al emitir** — cola llena: sube `maxQueue`, sube
  `maxPerTick`, o emite menos. Nunca silencioso.
- **"Se dispara en bucle"** — un callback se emite a sí mismo cada tick:
  es una cadena de Doom (1 paso/frame). Si querías cascada inmediata,
  `EmitNow`, pero piensa el presupuesto.
- **"El cooldown no me salva"** — el cooldown es POR SUSCRIPTOR: si dos
  sistemas reaccionan al mismo evento, cada uno lleva el suyo.
