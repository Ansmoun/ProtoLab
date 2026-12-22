# DISENO-F0 — ginput v0.3.0 (gamepad avanzado · vibración · combos · consumo)

Escrito ANTES del código (puerta 2). Complementa docs/MOTOR.md (diseño
v0.1 vigente) y docs/REFERENCIAS-F0.md (fuentes). Todo lo que sigue es
contrato verificable por el oráculo.

## 1. Alcance de la unidad

Cuatro features del hueco del roadmap §1.1, sobre el snapshot v0.1
SIN cambiar su semántica existente (aditivo puro):

1. **Consumo de input** — la UI/consola roba una acción por el resto
   del frame.
2. **Auto-repeat por acción** — borde `Repeated` determinista en ticks.
3. **Combos** — secuencia de Pressed dentro de una ventana de ticks.
4. **Vibración** — cola FIFO de comandos que drena el adaptador.

## 2. API pública nueva (headers finales)

```c
/* --- consumo -------------------------------------------------- */
GIResult GI_ConsumeId(int accion);
GIResult GI_Consume(const char* accion);
bool GI_ConsumedId(int accion, bool* out); /* true = la acción existe y está consumida */
bool GI_Consumed(const char* accion);

/* --- auto-repeat ---------------------------------------------- */
/* delay=rate=0 desactiva (defecto). rate==0 con delay>0 → GIN_ERR_ARG. */
GIResult GI_SetRepeatId(int accion, uint32_t delayTicks, uint32_t rateTicks);
bool GI_RepeatedId(int accion, bool* out);
bool GI_Repeated(const char* accion);

/* --- combos ---------------------------------------------------- */
#define GIN_MAX_COMBO 8
/* acciones[] = ids GI_AddAction; n en 1..GIN_MAX_COMBO; ventana ≥ 1.
 * Devuelve id de combo o -1 (argumento inválido / pool lleno). */
int GI_ComboAdd(const int* acciones, uint32_t n, uint32_t ventanaTicks);
bool GI_ComboFiredId(int combo, bool* out);
bool GI_ComboFired(int combo); /* combo inválido → false */

/* --- vibración -------------------------------------------------- */
typedef struct GIRumble {
    uint32_t ms;      /* duración del pulso (unidad: la que defina el adaptador) */
    uint16_t fuerte;  /* motor fuerte 0..65535 */
    uint16_t debil;   /* motor débil 0..65535 */
} GIRumble;
GIResult GI_Rumble(int fuente, uint32_t ms, uint16_t fuerte, uint16_t debil);
/* Drena el comando más antiguo DE ESA FUENTE (FIFO global, drenaje
 * selectivo). false si no hay comando: *out queda a cero. */
bool GI_RumblePop(int fuente, GIRumble* out);
```

GIConfig gana DOS campos AL FINAL (compatibilidad binaria con v0.1:
los inicializadores viejos ponen 0 → defecto):

```c
uint32_t maxCombos;  /* 0 = 16 */
uint32_t maxRumble;  /* 0 = 32 */
```

GIStats gana `combos` y `rumbles` al final.

## 3. Semántica exacta (lo que el oráculo fija por número)

### 3.1 Consumo

- `GI_Consume` SOLO afecta al snapshot vigente: el flag se limpia al
  INICIO del siguiente `GI_Update`. Consumir dos veces el mismo frame
  es idempotente (segunda = `GIN_OK`).
- Tras consumir, EN EL MISMO FRAME: `Down/Pressed/Released` → false,
  `Value` → 0.0 y `Repeated` → false (es un borde de consulta).
  **`RawValue` NO se oculta** (verdad física para diagnóstico) y
  `Consumed` → true.
- Consumir una acción inexistente → `GIN_ERR_NOT_FOUND`; sin init →
  `GIN_ERR_STATE`.
- El estado de repeat/combos se mueve con la señal FÍSICA (consume no
  rompe el estado interno; lo que se oculta es la CONSULTA).
- Contrato de prioridad: el consumo es válido desde su llamada hasta el
  siguiente `GI_Update`; el ORDEN de llamadas dentro del frame ES la
  prioridad (la UI consume primero). Determinista, lo decide el juego.

### 3.2 Auto-repeat

- Estado por acción: `held` (ticks continuos con valor ≥ umbral),
  `next` (próximo tick de disparo).
- Al pulsar (borde de subida): `held=1`; si repeat activo,
  `next = held + delay` → primer `Repeated` en el tick `delay` del
  mantenimiento.
- Cada `GI_Update` con la acción down: `held++`; `Repeated = repeat
  activo && held >= next`; si disparó, `next += rate`.
- Al soltar: `held=0`, `Repeated=false`.
- `SetRepeatId(0,0)` = off (defecto). `delay>0 && rate==0` →
  `GIN_ERR_ARG` (sería un repeat que no repite). Acción inválida →
  `GIN_ERR_NOT_FOUND`.
- Contar ticks es contar llamadas a `GI_Update`: cero reloj de pared.

### 3.3 Combos

- Pool fijo `maxCombos` (defecto 16); lleno → `-1`. `n` fuera de
  `1..GIN_MAX_COMBO`, acciones inválidas o `ventanaTicks==0` → `-1`.
- Detección en `GI_Update`, DESPUÉS de evaluar valores, POR ORDEN DE
  ALTA de combo (determinista):
  1. Borde de subida del paso esperado `seq[progress]` → `progress++`;
     si `progress==1`, `windowStart = tick`. Si `progress==n`:
     `lastFiredTick = tick`, `progress = 0` (re-arme inmediato).
  2. Borde de subida de otra acción del combo: si es `seq[0]`,
     reinicia (`progress=1`, `windowStart=tick`); si no, `progress=0`.
  3. Si `progress>0 && tick - windowStart >= ventanaTicks` → expira
     (`progress=0`). La ventana cubre EXACTAMENTE `ventanaTicks` ticks
     desde el primero INCLUSIVE: una pulsación en el tick
     `windowStart+ventanaTicks-1` (el último de la ventana) cuenta; en
     `windowStart+ventanaTicks` la secuencia ya expiró.
- `GI_ComboFired(combo)` = `lastFiredTick == tick actual`: true SOLO el
  tick de la culminación, sin estado que limpiar a mano.
- Dos combos que comparten acciones evolucionan en paralelo; el orden
  de alta decide el orden de evaluación (documentado).
- "down down" (acción repetida en la secuencia) funciona: cada borde
  de subida nuevo avanza un paso.

### 3.4 Vibración

- Cola FIFO GLOBAL fija de `maxRumble` (defecto 32) entradas
  `{fuente, ms, fuerte, debil}`. Llena → `GIN_ERR_FULL` (no se pisa
  nada). Sin init → `GIN_ERR_STATE`; fuente inválida o `ms==0` →
  `GIN_ERR_ARG`.
- `GI_RumblePop(fuente, out)` saca el comando MÁS ANTIGUO de esa fuente
  y compacta la cola (los demás conservan su orden relativo). Sin
  comando → false y `*out` a cero.
- La cola SOBREVIVE entre frames hasta que el adaptador drene; se
  limpia en `Shutdown`/`Init`.

## 4. Máquina de estados por acción (repeat)

```
        valor≥umbral                        valor<umbral
  LIBRE ────────────► MANTENIENDO (held=1..) ────────────► LIBRE (held=0)
  next=d+1            held++; fired si held≥next; next+=rate
```

## 5. Códigos de error

Reutiliza los de v0.1 sin códigos nuevos: `GIN_ERR_STATE` (sin init),
`GIN_ERR_ARG` (argumento/rango), `GIN_ERR_FULL` (pool de combos o
cola de rumble llena), `GIN_ERR_NOT_FOUND` (acción/fuente inexistente).
Los `bool` de consulta nunca fallan ruidosamente: acción inválida →
false (contrato v0.1 de los `*Id`).

## 6. Límites (máximos)

- Secuencia de combo: 8 pasos (`GIN_MAX_COMBO`).
- Combos: `maxCombos` (defecto 16). Cola de rumble: `maxRumble`
  (defecto 32), compartida entre fuentes.
- Ventana de combo: 1 tick mínimo, sin máximo (u32).
- delay/rate de repeat: u32 en ticks; el oráculo usa valores ≤ 60.
- Nombres y pools de acciones/fuentes/bindings: sin cambio (v0.1).

## 7. Qué NO hace el módulo (esta unidad)

- No aplica la vibración al hardware: solo encola; el adaptador
  drena (`GI_RumblePop`). raylib 6 no expone rumble: la aplicación
  final es responsabilidad del consumidor de la cola.
- Sin dead zone radial por par de sticks (descartado, ver
  REFERENCIAS-F0).
- Sin serialización de repeat/combos/rumble en los perfiles (misma
  decisión de v0.1: son tuning del proyecto, no remapeo del jugador).
- Sin interacciones compuestas tap/hold/doble-tap (lógica de juego;
  gscript/gevent las montan sobre estos bordes).
- Sin hilos: todo en el hilo del juego, dentro de `GI_Update`.

## 8. Verificación (puerta 4, contratada aquí)

- Oráculo nuevo `../../../test/ginput/test_ginput_f0.c` sobre **gtest** (framework de
  la casa): checks con números exactos de cada semántica de la §3,
  fuzz determinista `GT_Fuzz` ≥ 20k iteraciones (secuencias aleatorias
  de SetButton/SetAxis/Consume contra un MODELO de referencia en el
  propio test: invariantes por iteración), **golden byte a byte** del
  estado final de una run de combos+repeat (determinismo), y
  **presupuesto duro** `GT_Budget`.
- Suite previa INTACTA: oráculo clásico 80/80 + stub 10/10 +
  persistencia 26/26 + multijugador 30/30 + remap 20/20 + ASan.
- Presupuesto (puerta 5): `GI_Update` con 64 acciones + 128 bindings +
  16 combos + cola de rumble activa ≤ **0.033 ms** (un tercio de la
  franja §5 de ginput+gtime+gevent = 0.10 ms con 64 acciones), medido
  con el método de la casa (tandas cerradas, ≥ 1000 muestras, mínimo
  de las tandas) y límite duro en el oráculo.
- Demo (puerta 7): la demo visual v0.2 se amplía con las 4 features
  visibles (combo que se completa, repeat contando, UI que roba una
  acción, cola de rumble drenada en HUD) y re-verificada con
  pixel_oracle + `ultima_corrida.log`.
