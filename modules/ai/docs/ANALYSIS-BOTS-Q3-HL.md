# Análisis profundo: cómo funcionan los bots de Quake III y Half-Life/Xash3D

Fuente primaria: código real, leído línea a línea (clon ioq3 @ master,
hlsdk-portable @ master). Este documento describe el CÓMO (algoritmos y
números), no el qué. Cada sección cita el archivo y función exactos.
Complementa a `prototypes/fps/IA-REFERENCIAS.md` (índice general).

Licencias: ioq3 es GPLv2 — portamos TÉCNICAS, no texto. HLSDK tiene
licencia propia de Valve — ídem. Xash3D-fwgs (el motor) no contiene IA de
bots: los bots de HL viven en la game DLL (hlsdk-portable, el SDK que
Xash3D ejecuta). Lo que sigue es la lógica de esa DLL.

---

## 1. PERCEPCIÓN — Quake III (`game/ai_dmq3.c`)

### 1.1 Visibilidad con THREE-POINT CHECK — `BotEntityVisible()`
No basta un raycast al pecho: se hacen HASTA 3 TRAZOS contra el AABB del
enemigo — centro, abajo (centro + mins[2]) y arriba (centro + maxs[2]).
Se queda el MEJOR vis. Eso evita que un enemigo asomando medio cuerpo
por una caja sea invisible.

- Pre-filtro: FOV con `InFieldOfVision(viewangles, fov, entangles)`.
- El trace usa `CONTENTS_SOLID|CONTENTS_PLAYERCLIP` (ven a través de
  nada sólido, pero sí a través de agua con penalización).
- Agua: tracea HASTA la superficie de agua, luego DENTRO del agua, y
  multiplica `vis *= 0.5`.
- Niebla: `vis = 1 / max(1, dist²_fog * 0.001)` — decae cuadrático.
- `bestvis >= 0.95` → salida temprana (no seguir trazando).

### 1.2 Selección de enemigo — `BotFindEnemy()`
Orden real de filtros (barato→caro):
1. `alertness` (0..1) del personaje y `easyfragger`.
2. ¿Me bajó la vida este frame? → `healthdecrease` (sospecha global).
3. Si YA hay enemigo: solo acepta candidatos MÁS CERCANOS que el actual.
4. Radio máx: `dist² <= (900 + alertness*4000)²` — de 30 m a 72 m.
5. FOV variable: si me disparan o perdí vida → **360°** (siente a
   través de oídos/dolor); si no → `f = 90 + 90 - min(dist², 810)/(810*9)`
   — FOV que se ESTRECHA con la distancia: de ~180° pegado a ~90°+ lejos.
6. Cheater-honestidad: si el enemigo está lejos, no dispara, no me dañó
   y YO NO estoy en SU FOV de 90° (`InFieldOfVision(entinfo.angles, 90,
   angulo_hacia_mi)`) → el bot puede IGNORARLO (`BotWantsToRetreat`).
   Es lo contrario de wallhack: el bot simula no notar lo que "no
   debería" notar.
7. Al fijar enemigo: `enemysight_time = FloatTime()` (arranca el
   temporizador de REACCIÓN) y `enemyvisible_time` (memoria de cuánto
   hace lo ve).

### 1.3 Memoria de enemigo — `bot_state_t` + `BotAimAtEnemy()`
La memoria NO es un par de floats; es un MODELO del enemigo:
- `enemyorigin`, `enemyvelocity`: se CONGELAN cada 0.5 s
  (`enemyposition_time`), así el bot apunta a una foto del pasado.
- `lastvisorigin`: última posición vista (para perseguir cuando se
  rompe el LOS).
- `lastenemyareanum`: ÚLTIMA ÁREA DE NAV conocida — la caza usa la
  ruta hacia esa área, no hacia la celda viva (nuestro last-known
  replicado, pero a nivel de grafo).
- Si el enemigo cambió de dirección (`DotProduct(vel_vieja, vel_nueva)
  < 0`) → `aim_accuracy *= 0.7` (los bots se lesiona al esquivar).

### 1.4 Disparo: reacción y throttle — `BotCheckAttack()`
Antes de apretar el gatillo, TODAS estas verificaciones:
1. `enemysight_time > ahora - reactiontime` → NO dispara (reacción
   humana; reactiontime es característica 0..1 escalada).
2. Igual tras un teleport.
3. `weaponchange_time > ahora - 0.1` → 100 ms cambiando arma.
4. **Fire throttle**: probabilidad `random() > firethrottle` → se
   contiene: `wait_time = ahora + firethrottle` (ráfagas humanas con
   pausas; firethrottle es característica por personalidad).
5. FOV de disparo: **120° si dist<10 m, 50° si no** — a bocajarro
   dispara casi sin apuntar; lejos exige mira.
6. Trace de seguridad: si la bala golpearía a un COMPAÑERO → no dispara.
7. Proyectiles radiales: si la explosión se estima a menos del radio y
   haría `points > 0` de daño propio → NO dispara (no se suicidan con
   rockets a los pies).

### 1.5 Predicción de tiro — `BotAimAtEnemy()`
- Velocidad enemiga estimada = `(origin - lastvisorigin) / update_time`.
- `aim_skill > 0.8` y arma lista → **simulación**: llama a la MISMA
  física del juego (`AAS_ClientMove`) para predecir dónde estará el
  enemigo incluyendo gravedad (predicción exacta).
- `0.4 < aim_skill <= 0.8` → lead simple `pos + vel * dist/speed_bala`.
- `aim_skill <= 0.4` → apunta directo (sin lead).
- Armas radiales (`aim_skill > 0.6`): apunta al SUELO cerca del
  enemigo (`groundtarget`) para asegurar splash.
- Offset vertical +8 al pecho; si el trace del arma se tapa → +16
  (apunta a la cabeza sobre la caja).

### 1.6 Combate cuerpo a cuerpo (strafe) — `BotAttackMove()`
Números exactos del strafe orquestado por `attack_skill` (0..1):
- `skill < 0.2` → se queda quieto (no sabe esquivar).
- `skill <= 0.4` → solo avanza/retrocede si dist sale del rango ideal
  (IDEAL_ATTACKDIST ±40).
- `skill > 0.4` → strafe lateral: cambia de dirección tras
  `strafechange_time = 0.4 + (1-skill)*0.2` s (+ `crandom()*0.2` si
  skill>0.7), y SOLO si `random() > 0.935` — el flip es raro y
  impredecible, no metrónomo.
- Jumper/croucher (características): probabilidad de saltar o agacharse
  durante el intercambio, con cooldown de 1 s.

---

## 2. NAVEGACIÓN — AAS (`botlib/be_aas_*.c`)

### 2.1 El grafo: áreas + reachabilities, no celdas
- El mundo se convierte en ÁREAS (volúmenes caminables) conectadas por
  REACHABILITIES (`be_aas.h`, `aasfile.h`): cada una tiene TIPO:
  `TRAVEL_WALK(2), CROUCH, BARRIERJUMP, JUMP, LADDER, WALKOFFLEDGE,
  SWIM, WATERJUMP, TELEPORT, ELEVATOR, ROCKETJUMP, GRAPPLE...`.
  Una arista sabe CÓMO cruzarse (salto, escalera...), no solo que existe.
- Cada reachability guarda coste precalculado `traveltime`.

### 2.2 Routing con cachés Dijkstra por clusters — `be_aas_route.c`
NO hace A* por consulta. El truco es doble:
1. **Clusters**: el mapa se particiona en clusters unidos por portales
   (`be_aas_cluster.c`). Ruta intra-cluster primero, inter-cluster
   después.
2. **Cachés inversas**: `AAS_AreaRouteToGoalArea()` consulta
   `AAS_GetAreaRoutingCache(cluster, goalarea, flags)` — un Dijkstra
   DESDE el goal hacia todos los áreas, cacheado. Cuando otro bot pide
   ruta al MISMO goal, es una lookup O(1). Caché se invalida cuando
   cambia el mundo (puerta, plataforma).
- Las consultas devuelven traveltime + el índice de la PRIMERA
  reachability a tomar: el bot nunca guarda el camino completo, solo
  el siguiente paso y recalcula.

### 2.3 Objetivos ponderados con lógica difusa — `be_ai_goal.c` + `be_ai_weight.c`
- Cada item tiene una FUNCIÓN de peso difusa escrita en un archivo:
  reglas tipo "si (salud < 50) peso=0.9; si (salud<100) interpola
  0.9→0.3; si (salud>=100) peso=0.1".
- `FuzzyWeight_r()` evalúa el árbol de separadores: interpolación
  LINEAL entre pesos de reglas vecinas según el valor de inventario
  (salud, armadura, tiene-arma-X...). Es un árbol, no una tabla.
- Selección (`BotChooseGoalItem`): para cada item candidato
  `peso_final = peso_difuso / traveltime_al_item` — el valor se
  NORMALIZA por el coste de ir. Si el item no respawnea antes de llegar
  (`avoidtime - t*0.009 <= 0`) se descarta.

---

## 3. PERCEPCIÓN Y DECISIÓN — Half-Life (hlsdk-portable, la DLL que corre Xash3D)

### 3.1 Condiciones como BITMASK por frame — `dlls/schedule.h`
Cada NPC recalcula un `int m_afConditions` cada frame:
`bits_COND_SEE_ENEMY(1<<4), ENEMY_OCCLUDED, LIGHT_DAMAGE, HEAVY_DAMAGE,
CAN_RANGE_ATTACK1, NEW_ENEMY, HEAR_SOUND(1<<17), ENEMY_FACING_ME,
ENEMY_DEAD, NO_AMMO_LOADED...` — la decisión es una tabla
condiciones→agenda, no una cascada if/else con estado oculto. La
condición es EFÍMERA: se limpia cada frame (`ClearConditions`) y se
vuelve a deducir del mundo.

### 3.2 Visión — `monsters.cpp :: Look()`
- Pre-filtros por relación (`IRelationship`), luego
  `FInViewCone(pSightEnt)` — cone por DOT PRODUCT: cada monstruo define
  `m_flFieldOfView` como coseno medio: 0.5 (~120°), 0.2 (~157°),
  apache -0.707 (270°). Después `FVisible()` = trace.
- Guarda COLA de enemigos vistos: `PushEnemy()/PopEnemy()`
  (MAX_OLD_ENEMIES slots, con LKP por cada uno) — si el enemigo actual
  muere, retoma el anterior desde SU última posición conocida.
- El LKP se actualiza en `UpdateEnemyMemory()` y esa posición alimenta
  `TASK_GET_PATH_TO_ENEMY_LKP` (¡el path va al LKP, igual que nuestro
  last-known!).

### 3.3 Oído — entidades de sonido — `soundent.cpp` + `monsters.cpp :: Listen()`
- Los SONIDOS son ENTIDADES del mundo (`CSoundEnt::InsertSound(tipo,
  origen, volumen, duración)`): disparo de Barney = volumen 384 por
  0.3 s; granada = `bits_SOUND_DANGER` con volumen 400; caída del
  jugador = su velocidad de caída como volumen.
- Cada NPC tiene `HearingSensitivity()` y en `Listen()` recorre la
  lista activa: `dist(oído, sonido) <= volumen * sensibilidad` →
  `SetConditions(bits_COND_HEAR_SOUND)`.
- Cada AGENDA tiene `iSoundMask`: un NPC recargando ignora
  bits_SOUND_COMBAT, pero nunca ignora bits_SOUND_DANGER. El oído es
  CONTEXTUAL a lo que está haciendo.

### 3.4 Agendas: la decisión es una tabla — `schedule.h`, `hgrunt.cpp :: GetSchedule()`
El grunt (el bot militar) decide así, en orden de prioridad:
1. `HEAR_SOUND + SOUND_DANGER` (granada) → `SCHED_TAKE_COVER_FROM_BEST_SOUND`.
2. En COMBAT: `ENEMY_DEAD` → base (victoria).
3. `NEW_ENEMY`: si es el LÍDER del escuadrón → avisa y dispara o busca
   línea de fuego (`SCHED_GRUNT_SUPPRESS` / `ESTABLISH_LINE_OF_FIRE`);
   si NO es líder → `SCHED_TAKE_COVER_FROM_ENEMY` (el líder fija, los
   demás cubren: ROLES, no clones).
4. `NO_AMMO_LOADED` → `SCHED_GRUNT_COVER_AND_RELOAD` (recarga tras
   cobertura, nunca a la vista).
Cada agenda = lista de TASKS (TASK_GET_PATH_TO_ENEMY_LKP,
TASK_RUN_PATH, TASK_FACE_ENEMY, TASK_RANGE_ATTACK1...) con condiciones
de fallo que llevan a `SCHED_..._FAILED` — el fallo es un camino de
primera clase, no una excepción.

### 3.5 Squad: información compartida — `hgrunt.cpp`, `squadmonster`-style
- `MySquadLeader()`, `InSquad()`, `IsLeader()`: un solo miembro fija el
  enemigo del grupo; los otros reaccionan a `bits_COND_NEW_ENEMY`
  propagado. No hay 4 bots independientes cazando lo mismo: hay UN
  cerebro de escuadrón con cuerpos.

---

## 4. Porte a nuestro C99 (`modules/ia` + `prototypes/fps/src/fps_bots.c`)

| Concepto fuente | Estado nuestro | Porte propuesto |
|---|---|---|
| 3-point visibility | 1 raycast al pecho | 3 trazos: pecho, pies, cabeza; mejor vis gana (`fps_bots.c::linea_vista`) |
| FOV que reacciona a daño/ruido (360°) vs FOV estrecho en calma | LOS binario + radio de ruido | FOV por estado: 110° patrulla, 360° si recibió daño o hay ruido reciente |
| Modelo de enemigo congelado 0.5 s (pos+vel) | last_x/last_z (solo pos) | `bot_enemigo_t { pos, vel, t_visto, area }`; vel para LEAD de disparo |
| Reactiontime + firethrottle | reacc_t + rafaga_t | throttle probabilístico: tras la ráfaga, pausa = `firethrottle` característica |
| FOV disparo 120°/50° por distancia | dispara si LOS | mismo par de umbrales |
| Predicción por tiers de aim_skill | jitter fijo por genoma | lead = pos + vel*dist/vel_bala cuando gen.aim > 0.4 (ya tenemos genoma) |
| Strafe: flip raro (p>0.935) con strafechange_time | strafe sinfónico determinista | flip probabilístico + cooldown 0.4+(1-skill)*0.2 |
| AAS: aristas con TIPO de viaje | nav binaria (celda libre/no) | etiquetar celdas de salto/escalera en la nav (nuestro mapa ya tiene escalones) |
| Ruta = siguiente reachability + caché Dijkstra inverso por goal | BFS por consulta cada 0.5 s | caché Dijkstra desde el goal del jugador (los 4 bots comparten la misma caché) |
| Peso difuso / traveltime (objetos) | sin pickups aún | cuando haya pickups: peso = f_difusa(salud) / t_ruta |
| Condiciones bitmask efímeras | flags dispersos | `uint32_t conds` por bot, recalculado por frame, tablas agenda=lista de tareas |
| LKP + cola de enemigos | 1 last-known | LKP + PopEnemy cuando el enemigo muere/huye |
| Oído: entidades de sonido con volumen y máscara contextual | fps_bots_ruido radio fijo | InsertSound(tipo, pos, volumen, dur); máscara por agenda (patrulla ignora pasos, combate no) |
| Líder de escuadrón fija enemigo, demás cubren | 4 bots independientes | bot[0] líder: su last-known se difunde; otros flanquean por rutas distintas |

## 5. Qué NO copiar
- Chat de bots, personalidad de voz, items de Q3 — fuera de alcance.
- AAS completo (BSP sampling) — coste enorme; nuestra rejilla + tipos de
  arista cubre el 80% con el 5% del código.
- El `PopEnemy` "cheat" que sabe si el enemigo murió (HL usa IsAlive
  aunque no lo vea) — en nuestro dominio sí sabemos el estado, pero por
  honestidad lo limitamos a LOS/ruido como ahora.
