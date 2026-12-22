# ENGINE.md — qué es un evento en gevent (módulo 10)

Documento de diseño de gevent v0.1. Responde la pregunta central: **¿qué es
"si X ocurre, ejecutar Y" en el código y cuándo se ejecuta?**, con la fusión
de los dos mundos hecha ANTES de programar.

## 1. Qué ES un evento aquí

Un evento NO es una llamada indirecta suelta: es un **contrato de
temporización**.

1. **"Ocurre" y "se ejecuta" son momentos DISTINTOS**: quien detecta emite
   a una COLA; el bus despacha en UN punto fijo del frame (un `GE_Tick`).
   Nadie reordena el frame del juego por sorpresa — es el espejo de SNES:
   como el pad se leía una vez por frame, los "eventos" de la era también se
   resolvían en un punto fijo.
2. **Declarativo**: "si `jugador_muere`, ejecutar `respawn`" es un registro
   (evento → callback + dato + prioridad), no código repartido.
3. **Determinista**: misma emisión → mismo orden de ejecución. Prioridad
   descendente, FIFO dentro de la misma prioridad. El NetCode (15) lo exige.
4. **Con presupuesto**: si el frame acumula N eventos, el tick procesa lo
   que su presupuesto diga y el resto espera al siguiente — nunca un
   espiral de muerte.
5. **Re-entrada acotada**: un callback que emite NO ejecuta en cascada en el
   mismo tick: su evento entra en la cola y se resuelve en el tick
   siguiente (o inmediato si el emisor lo pide, con límite de profundidad).

## 2. Mundo moderno — qué hacen los motores maduros

| Fuente | Qué hace | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Event buses (pub/sub)** | suscriptores por canal, prioridades, payload opaco | suscripción con prioridad + payload opaco (`void*` + etiqueta del emisor) | bus global con hilos y locks (aquí: un dueño, un frame) |
| **Máquinas de estados / behavior trees** | transiciones POR evento | los eventos alimentan FSMs del CONSUMIDOR; gevent no impone estructura | imponer una FSM propia (sería un módulo de IA, no de eventos) |
| **Debounce/throttle** moderno | colar repetidos con ventana | cooldown POR SUSCRIPTOR en ms (parámetro) | debounce global (cada suscriptor sabe cuánto le duele el spam) |
| **Unity/Godot signals** | desconexión segura, `once` | `GE_Off(id)` seguro en mitad de despacho + `once` | reflection/nombres con formato (aquí: strings planos, presupuesto fijo) |
| **Frame pipelines** | orden de actualización garantizado | punto fijo de despacho: `GE_Tick` donde el juego decida | despacho en cualquier momento (rompería el snapshot de ginput) |

Lección común moderna: **cola + prioridad + desconexión segura + once +
cooldown por suscriptor.**

## 3. Mundo de época — cómo se hacía con hardware limitado

| Sistema | Técnica | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Triggers de Doom/Quake** | linecross con targets, "trigger once", cadenas de puertas | `once` + eventos como CADENA (un callback dispara la emisión del siguiente, un tick después) | sectores BSP y targets por puntero de mapa (aquí: strings + callbacks) |
| **Scripting de la era (puré de FSMs)** | presupuesto fijo por frame, tabla de estados | presupuesto de eventos por tick (parametrizable), cola de tamaño fijo | interpretar scripts (fuera de alcance; el callback ES el script) |
| **Colas de mensajes de la consola** | buffer circular de tamaño fijo | cola de capacidad fija: pasarse = error explícito (`GEV_ERR_FULL`), nunca malloc en el camino caliente | cola infinita dinámica |
| **Interrupt handlers de la era** | "inmediato" pero PROHIBIDO anidar | modo inmediato parametrizable con profundidad acotada (defecto 1) | anidación libre (espiral de stack) |

Lección común de época: **buffers fijos, un punto de resolución, cadenas
con "una vez", presupuestos conocidos.**

## 4. La FUSIÓN — qué se toma de cada lado y por qué

### De lo moderno (comodidad y garantías)

- **Suscripción con prioridad** (mayor primero, FIFO a igualdad) y payload
  opaco tipado por etiqueta: el consumidor decide.
- **Desconexión segura en mitad de despacho**: `GE_Off` de un suscriptor
  pendiente no corrompe el pase (marca y salta, el índice del pase se
  valida contra la generación del suscriptor).
- **`once`** y **cooldown por suscriptor** (ms, relativo al reloj del juego
  via `GE_Tick(deltaMs)` — inyectable como en Telemetría, determinista).

### De la época (coste acotado y robustez)

- **Cola fija + presupuesto por tick**: `maxQueue` y `maxPerTick`
  parametrizables; desbordar es `GEV_ERR_FULL` explícito. Cero malloc en
  emit/tick (todo pre-reservado en Init).
- **Un punto de despacho**: `GE_Tick` procesa `min(pendientes,
  maxPerTick)`. Coste O(procesados) + O(descartes de cooldown), medido.
- **Modo inmediato acotado**: `GE_EmitNow` ejecuta al instante con
  profundidad máxima parametrizable (defecto 1: un callback inmediato que
  emite inmediato pasa a cola, no anida).

### Lo que se DESCARTA y por qué

- **Hilos y locks**: el ecosistema es de un hilo por frame; un bus con
  mutex es coste y bugs sin necesidad aquí.
- **Tipado reflexivo de payloads** (variant, any): el `void*` + etiqueta
  entera es el trato de la era; el consumidor conoce su layout.
- **FSM/behavior trees integrados**: son el módulo de IA o lógica del juego;
  gevent les entrega material prima limpia.
- **Persistencia de eventos**: la cola es de FRAME; lo que dura se guarda
  con gsave (13) — el evento no es memoria, es orden de ejecución.

### Coste declarado (contrato, verificado en el oráculo)

- `GE_Emit`: O(1) (push a cola fija). `GE_Tick`: O(procesados ×
  suscriptores_del_evento) + presupuesto parametrizable; 1000 emisiones y
  64 suscriptores en ≤ 0.05 ms (medido).
- Consultas de estado: O(1). Sin mallocs después de `GE_Init`.

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **rlight**: su tablón F1 nombra fases del frame — la lección es que el
  ORDEN del frame es contrato; gevent existe para que los módulos NO se
  llamen entre sí en cualquier momento sino por el bus, en el punto fijo.
- **open-aurum**: sus bloques de red OMITIDOS (`handleReadData` esperando
  transporte) muestran lo que pasa cuando la entrega de eventos no está
  definida: mitad de sistema colgando. Aquí el transporte es la cola fija.
- **ShakoTan**: campeonatos y economía reaccionan a eventos de partida —
  cadenas con `once` exactas para "primera vez que...".

## 5b. Triggers declarativos (v0.1.1) — la mitad "si X ocurre, ejecutar Y"

El bus despacha lo que YA ocurre; el trigger declara lo que DEBE ocurrir:
"N ocurrencias de ENTRADA dentro de una ventana → acción por defecto".

- De la época: los triggers de Doom/Quake disparaban al pisar una línea, con
  contador y rearme manual; sin ventana de tiempo (el mundo cargaba a pasos
  fijos y eso YA era la ventana). El trigger aquí hereda esa disciplina: se
  evalúa en el punto fijo del frame y su salida entra en cola para el tick
  SIGUIENTE — una cadena X->Y->Z avanza un eslabón por frame, igual que las
  puertas de Doom.
- De los motores modernos: condiciones compuestas declarativas (conteo N en
  ventana deslizante) y la acción por defecto como DATO (un evento de
  salida encadenable) en vez de código imperativo: el diseñador declara, el
  código no se toca.
- Fusión: ventana de tiempo parametrizable (0 = sin ventana, como la época)
  sobre la evaluación a paso fijo de la época; prioridad de evaluación
  determinista (desc, FIFO) como el resto del bus, para que el NetCode
  pueda grabar y reproducir triggers.

## 6. Límites honestos (lo que gevent NO hace, v0.1)

- Un solo hilo, un solo bus (singleton, como rlight/gsave/ginput).
- Sin regex ni filtros en nombres de evento: coincidencia EXACTA.
- Sin persistencia ni reproducción de colas (la cola vive un frame).
- Sin cronometría propia: el cooldown usa el deltaMs que el juego pasa a
  `GE_Tick` (reloj inyectable, determinista para el NetCode).
- Callbacks `void (*)(const GEVEvent*, void*)`: si el consumidor necesita
  contexto, va en el user-data — no hay closures.
