# API — Audio (módulo 16)

El núcleo (`src/rla.h` + `rla_core.c`) **DECIDE** la mezcla con matemática
pura (testeable headless con números exactos); el backend raylib
(`rla_raylib.h`) solo la **APLICA**. Convención de coste: tick con 32 voces
medido en **0.00009 ms** (restricción declarada: ≤ 0.02 ms). Cero malloc.

## Ciclo de vida
- `RLA_Init(int maxVoices)` — presupuesto de voces (≤ `RLA_MAX_VOICES`=32).
  Todos los buses a volumen 1, sin mute, sin ducking, playlist vacía.
- `RLA_Shutdown()` — limpia todo.
- Compile-out: `-DRLA_DISABLED` (mismas firmas, cero estado).

## Buses (índices 0..7; convención: MASTER=0, MUSIC=1, SFX=2, AMBIENT=3, VOICE=4)
- `RLA_SetBusVolume(bus, v)` — acotado a [0,1]. `RLA_GetBusVolume(bus)`.
- `RLA_BusMute(bus, m)` — mute duro (gain efectivo 0).
- El volumen es un **grafo multiplicativo**: voz × cadena de buses × duck × espacial.

### Rutas de bus (grafo de grupos; época FMOD/Wwise)
- Cada bus enruta por un **bus padre**: `RLA_SetBusRoute(bus, parent)`;
  `RLA_GetBusRoute(bus)` lo lee. Por defecto **todo bus cuelga de MASTER**
  y MASTER es cima (`-1`). `parent = -1` desengancha (bus de cima).
- El gain efectivo de una voz **multiplica la cadena completa** de su ruta
  (voz → bus → padre → … → cima) y un **mute en CUALQUIER eslabón la
  silencia**: subir/bajar el MASTER es volumen por grupo; mutear SFX no
  toca MUSIC (mute independiente, criterio A1 del manifiesto).
- `RLA_SetBusRoute` **rechaza** (sin cambiar nada): padre fuera de rango,
  `parent == bus`, rutas que cerrarían un ciclo, y cualquier padre para el
  bus 0 (MASTER siempre cima). Las rutas cambian en runtime (demo A1).

## Oyente y espacialización (2D y 3D: la MISMA fórmula)
- `RLA_SetListener(x, y, z, dim)` — `RLA_DIM_2D` solo usa x (época: pan por
  posición de pantalla); `RLA_DIM_3D` usa la distancia real.
- `RLA_SetListenerRight(rx, rz)` — eje "derecha" para el pan 3D
  (defecto +X; se normaliza; girar la cámara = girar esto).
- `RLA_SetSpatial(maxDist, model, minGain)`:
  - `RLA_ROLL_LINEAR`: g = 1 − d/max; fuera del rango → **silencio**.
  - `RLA_ROLL_LINEAR_CLAMPED`: fuera del rango → se queda en `minGain`
    (suelo audible; nunca silencia por distancia).
  - Dentro del rango, `minGain` es suelo en ambos modelos.
- Pan = desplazamiento lateral / maxDist, acotado a [−1,1] (2D: eje x;
  3D: proyección sobre el eje "derecha").
- `RLA_SetQuantize(levels)` — cuantización retro opcional del gain final
  (16 = PSG de 8-bit). 0 = continua.

## Voces (presupuesto + robo por prioridad)
- `RLA_Play(bus, priority, loop, gain)` — voz 2D plana (pan 0).
- `RLA_PlayAt(bus, priority, loop, gain, x, y, z)` — voz espacial.
- Presupuesto lleno: se roba la voz de **menor prioridad** (empate: la más
  vieja). Si el nuevo tiene prioridad menor que todas: **rechazado** (−1).
- `RLA_Stop(v)`, `RLA_VoiceAlive(v)`, `RLA_SetVoiceGain(v, g)`,
  `RLA_SetVoicePos(v, x, y, z)` — mover una voz cada frame es el caso normal.
- `RLA_GetEffective(v, &eff)` — tras el tick: `gain` [0,1] y `pan` [−1,1].
  **El backend aplica exactamente esto y nada más.**

## Ducking
- `RLA_Duck(fromBus, toBus, amount, attackS, releaseS)` — cuando hay voces
  vivas en `fromBus`, el volumen de `toBus` baja hacia `1 − amount`.
  `attackS`/`releaseS` = segundos en recorrer el tramo completo
  (0 ↔ amount), por frame con el dt del tick. Lineal (documentado).

## Tick
- `RLA_Tick(dt)` — UNA vez por frame antes de leer efectivos; dt en
  segundos (el "reloj inyectado" del módulo: el test lo fija).

## Rotación de música
- `RLA_SetPlaylist(names, n)` / `RLA_NextTrack()` (circular) /
  `RLA_CurrentTrack()`. Determinista; el backend mapea nombre→archivo y
  avisa de fin de tema llamando a `RLA_NextTrack`.

## Errores comunes
- **"no suena" en el backend pero gain > 0** — el backend no aplicó el
  efectivo del frame (llamar `RLA_Tick` antes de leer).
- **"me corta sonidos"** — presupuesto lleno y prioridades iguales: el robo
  se lleva la más vieja; sube la prioridad de lo importante.
- **"la música no baja con el ducking"** — `RLA_Duck` se declara UNA vez
  (no por frame); verificar que las voces que hablan están en `fromBus`.
- **"pan al revés"** — el eje "derecha" del listener mira CONTRA la cámara;
  girarlo 180° lo invierte.

## Decisiones de diseño (el porqué)
1. **Decidir vs. aplicar**: el núcleo no toca samples — por eso es headless,
   testeable con números exactos y agnóstico del backend.
2. **Volumen como grafo, no como número** (FMOD/Wwise): cada capa tiene
   dueño y se puede parametrizar sin tocar las demás. Con las rutas de
   bus (v0.4) el grafo es real: grupos anidados con herencia de volumen
   y mute duro por eslabón, ciclos imposibles por rechazo.
3. **Robo por prioridad con rechazo** (trackers/Quake): presupuesto acotado
   SIEMPRE y comportamiento predecible; el silencio honesto antes que el
   caos.
4. **Falloff elegible, no físico** (OpenAL + época): lineal = silencio
   honesto; clamped = suelo audible; el juego elige.
5. **La misma fórmula para 2D y 3D** (camino rlight): núcleo único, dos
   salidas; el 2D es el caso degenerado del 3D con eje x.
6. **Cuantización opcional** (PSG de 8-bit): la estética de época como
   parámetro, no como dogma.
