# DISEÑO — ia pase F0 v0.5.0 (2026-12-18, BRAVO)

Puerta 2 del testamento: API exacta, límites, determinismo, oráculo y
presupuestos ANTES del código. Todo aditivo sobre la API v0.4 (nada
existente cambia de firma ni de semántica); campos nuevos AL FINAL de
`RLIA_Agent`; stubs `-DRLIA_DISABLED` actualizados en `rlia_core.c`
(patrón de la casa: los stubs viven en el .c, no en el header).

## 1. Qué añade la ficha catálogo §1.1

> "GOAP/utilidad, pathfinding con gnav, percepción (vista/oído), spawns"

Cuatro features, una por capa del módulo:

| Feature | Decisión (núcleo) | Aplicación (consumidor) |
|---|---|---|
| GOAP/utilidad | planificador A* sobre máscaras de hechos, consulta pura | el juego define acciones y pide planes |
| pathfinding con gnav | SEGUIMIENTO de waypoints (steer de la casa) | gnav produce, ia consume |
| oído | percepción radial sin cono, consulta pura | canal de reacción = alarma v0.4 |
| spawns | cola FIFO deferida al Tick + free-list de índices | D11: tope, error tipado, reciclaje |

## 2. API nueva

### 2.1 GOAP/utilidad (consulta pura, cero malloc)

```c
#define RLIA_GOAP_MAX_FACTS   32   /* hechos = bits de un uint32_t   */
#define RLIA_GOAP_MAX_ACTIONS 8    /* slots de acción fijos          */
#define RLIA_GOAP_MAX_DEPTH   6    /* profundidad máxima del plan    */
#define RLIA_GOAP_MAX_NODES   256  /* nodos expandidos por plan      */

typedef struct { int slot; uint32_t pre, post; int cost; } RLIA_GoapStep;

/* Registra/reescribe la acción del slot: 1 ok; 0 si slot fuera de
 * [0, RLIA_GOAP_MAX_ACTIONS) o cost < 1 (sin coste 0: ciclos). */
int  RLIA_GoapDefine(int slot, uint32_t pre, uint32_t post, int cost);

/* Plan de start -> goal (máscaras de hechos). Devuelve el NÚMERO de
 * pasos escritos en out (<= RLIA_GOAP_MAX_DEPTH), 0 si start ya cumple
 * goal, -1 si es inalcanzable o se agotó el presupuesto de nodos,
 * -2 si out == NULL. Determinista: expansión por slot ASCENDENTE,
 * empate de coste total por el plan que explota primero en ese orden;
 * deduplicación de máscaras en tabla fija (open addressing, colisión
 * = se re-explore: nunca se pierde un plan por la tabla). Sin malloc:
 * arrays fijos, nodos acotados por RLIA_GOAP_MAX_NODES. */
int  RLIA_GoapPlan(uint32_t start, uint32_t goal,
                   RLIA_GoapStep *out, int maxOut);
```

El planificador NO toca agentes ni Tick: es utilidad de consulta (la
decisión de instintos sigue siendo la jerarquía HUIR > PERSEGUIR >
ERRAR; el plan le dice al juego QUÉ hecho perseguir, y el juego mueve
targets/threats como siempre). Replanificar por frame es política del
juego, no del núcleo (REFERENCIAS §DESCARTA 1).

### 2.2 Pathfinding: seguimiento de waypoints (contrato gnav)

```c
#define RLIA_MAX_WAYPOINTS 32

/* Fija el camino del agente: xy = pares int16 intercalados EXACTAMENTE
 * como los escribe GNAV_Path (sin origen, con destino). n = número de
 * PARES. arriveDist = distancia (plano del rumbo: XY en 2D, XZ en 3D)
 * a la que se avanza de waypoint. 1 ok; 0 si id inválido, n <= 0,
 * n > RLIA_MAX_WAYPOINTS o arriveDist < 0; -2 si xy == NULL.
 * El camino arranca en el waypoint 0 en el próximo Tick. */
int  RLIA_SetPath(int id, const int16_t *xy, int n, float arriveDist);
int  RLIA_PathLeft(int id);      /* waypoints restantes; -1 sin camino */
void RLIA_ClearPath(int id);     /* apaga el seguimiento               */
```

Semántica en Tick: mientras haya camino y el estado elegido no sea FLEE,
el agente persigue el waypoint ACTUAL con el steering de la casa (giro
limitado + arrive con arriveDist propio) y avanza al siguiente cuando
entra en arriveDist. **HUIR cancela el camino** (la prioridad manda: un
agente en pánico no sigue ruta); terminado el pánico NO se recupera el
camino (el juego puede volver a fijarlo). Waypoints en 3D se leen como
X,Z (mismo convenio del heading: el plano del suelo).

### 2.3 Oído (percepción radial, consulta pura)

```c
/* true si pos queda a <= range del agente (distancia plana del rumbo:
 * XY en 2D, XZ... NO: el oído es esférico en 2D y 3D completo — la
 * época oye alturas). Sin cono, sin oclusión. id inválido = false. */
bool RLIA_CanHear(int id, const float pos[3], float range);
```

El canal de REACCIÓN al oído sigue siendo `RLIA_SetAlarm` (v0.4): el
núcleo no decide huida por oír — decide el juego con la alarma.

### 2.4 Spawns (pool de índices, D11)

```c
#define RLIA_MAX_SPAWNS 16

/* Encola un spawn DEFERIDO: se materializa en el próximo RLIA_Tick.
 * 1 encolado; 0 si cfg == NULL o la cola está llena. */
int  RLIA_QueueSpawn(const RLIA_AgentCfg *cfg);

/* Libera el slot del agente: su id MUERE (los ids de los demás NO
 * cambian: free-list, no swap-with-last — contrato más fuerte que el
 * de AddDecal en texturas). false si id inválido o ya libre. */
bool RLIA_Despawn(int id);

int  RLIA_SpawnPending(void);    /* encolados sin materializar        */
int  RLIA_DroppedSpawns(void);   /* descartados por RLIA_MAX_AGENTS   */
int  RLIA_AgentCount(void);      /* SEMÁNTICA v0.5: agentes VIVOS     */
```

El drenaje en Tick es FIFO determinista: por cada encolado, si hay slot
libre (free-list primero, luego high-water) se crea con la cfg EXACTA;
si `RLIA_MAX_AGENTS` está lleno, el spawn se DESCARTA y el contador de
dropped sube (error tipado visible, D11). `RLIA_AddAgent` pasa a usar la
misma free-list (ids estables). El oráculo v0.4 pinaba ids consecutivos:
sigue siéndolo sin despawns (regresión cubierta).

## 3. Límites y determinismo

- Todos los arrays son fijos: spawns 16, waypoints 32, acciones 8,
  nodos GOAP 256, profundidad 6. Cero malloc, cero realloc.
- El RNG global (`rlia_rng`) NO se toca en las rutas nuevas (spawn usa
  la misma fase de wander que AddAgent: un rand por agente creado —
  MISMO número de consumos de RNG por cfg igual ⇒ determinismo
  conservado; el oráculo fija la traza).
- Despawn/liberación no consumen RNG. QueueSpawn tampoco (la fase se
  genera al materializar en Tick, en orden FIFO).
- Loop de Tick: `for i < high_water` con `if (!used) continue;` — el
  orden de agentes vivos es estable aunque haya huecos.

## 4. Invariantes del oráculo (tests/test_f0.c)

1. **GOAP**: plan exacto de 2 acciones con solución conocida (slots con
   costes que fuerzan el orden), 0 pasos si start ya cumple goal, -1
   inalcanzable, -2 out NULL, validación de args (slot fuera, cost < 1),
   empate de coste resuelto por slot ascendente, profundidad respetada
   (solución a 7 pasos → -1), determinismo (misma entrada 2 veces).
2. **Path**: SetPath valida args; el agente pasa por los waypoints en
   orden (posiciones acotadas a 1e-2 del waypoint activo por tick de
   decisión); HUIR cancela (threat activo → FLEE y PathLeft == -1);
   fin de camino vuelve a la decisión normal; 2D y 3D (X,Z).
3. **Oído**: CanHear radial exacto (dentro/fuera del radio), sin FOV
   (detrás del rumbo = true), 3D incluye Y, id inválido = false.
4. **Spawns**: QueueSpawn defiere (AgentCount no cambia hasta Tick),
   Tick materializa FIFO, tope MAX_AGENTS descarta con contador,
   Despawn libera el id, re-spawn recicla el slot con ids estables de
   los demás, regresión: 16 ciclos init/add/despawn/add sin deriva.
5. **Golden de traza** byte a byte (FNV-1a, SIN timings) +
   **presupuestos con límite duro** (holgura ASan ×10 documentada):
   - `RLIA_GoapPlan` (8 acciones, profundidad 6): <= 0.05 ms/llamada
   - `RLIA_Tick` 64 agentes (32 con camino): <= 0.05 ms (contrato §5)
   - `RLIA_CanHear`: <= 0.0002 ms · `RLIA_SetPath`: <= 0.001 ms
   - flush de spawns (8 encolados): <= 0.01 ms por Tick

## 5. Demo (v0.5.0)

Flag `--goap` (la captura por defecto del protocolo de madurez NO
cambia): el cazador planea con GOAP (BUSCAR → PERSEGUIR) y su HUD muestra
el plan y el paso actual; las presas siguen waypoints de un A* real de
gnav (enlace declarado a `gnav_core.c` en el Makefile de demo, patrón
del puente) dibujados en verde. `tests/pixel_oracle.py` se EXTIENDE con
dos checks (waypoints verdes presentes, HUD del plan presente) — la
captura nueva se commitea y las corridas siguen siendo byte a byte
idénticas ×3.

## 6. Fuera de alcance (explícito)

- Sin replanificación automática por Tick (política del juego).
- Sin A* dentro de ia (gnav es el dueño de la navegación).
- Sin árboles de conducta ni HTN (fuera de época, ficha AB).
- Sin hilos ni colas de mensajes (núcleo single-thread determinista).
