# gstream — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del pase F0. El PORQUÉ vive en `docs/ENGINE.md` y
`docs/REFERENCES.md`. Fuente de verdad de la API: `src/gstream.h`.
Escrito ANTES de la unidad de verificación F0. API v0.2 intacta:
todo lo de abajo es ADITIVO salvo el cambio de SEMÁNTICA de la cola
(FIFO → prioridad por distancia), que es el hueco del roadmap §1.1.

## 1. Prioridad por distancia (reemplaza FIFO)

- Cada tick, ANTES de drenar, la cola se reordena. Clave de orden:
  1. **Clase**: 0 = banda real (`dist <= loadDist`), 1 = precarga
     (`loadDist < dist <= preloadDist`). La clase real SIEMPRE antes.
  2. **Key de distancia**: `dist` para clase 0; para precarga, `dist`
     con el sesgo por velocidad de §3. Ascendente.
  3. **Desempate**: índice de sección ascendente (determinismo de listas,
     contrato con gnet; lección id Tech).
- El reordenado es estable (insertion sort sobre copia compacta de la
  cola, sin malloc: buffer del tamaño de `maxSections` creado en `New`).
- Una sección en cola cuya clase/key cambió se reordena al siguiente tick
  (el reordenado es POR TICK, no incremental).
- Coste: O(k²) con k = secciones en cola (k ≤ maxSections; en práctica
  decenas); medido con GT_Budget (contrato §5: tick completo ≤ 0.20 ms
  compartido con gassets; presupuesto duro propio ≤ 0.05 ms).

## 2. Presupuesto de IO por coste

- `GSTSectionDesc.loadCost` (0 = 1): unidades de IO que consume cargar la
  sección. PESO declarado, no bytes: el núcleo jamás toca archivos.
- `GSTConfig.ioBudget` (0 = sin techo de unidades): máximo de unidades por
  tick. Convive con `loadBudget` (techo de N secciones/tick): el drenado
  corta con el PRIMERO que se agote.
- Drenado (determinista): repetir hasta agotar presupuesto o cola:
  1. pop de la sección más prioritaria;
  2. `cost = max(1, loadCost)`;
  3. si `cost <= ioLeft` → carga, `ioLeft -= cost`;
  4. si `cost > ioLeft` y NADA cargó este tick → carga igual
     (**anti-hambre**: overshoot de a lo sumo un coste; sin esta regla una
     sección con coste > ioBudget jamás cargaría);
  5. si `cost > ioLeft` y ya cargó algo este tick → la sección VUELVE a la
     cola (sigue `queued`) y el drenado termina.
- `GST_IoLeft(w)`: unidades que quedan EN el tick (consulta ANTES de
  pedir, estilo `getAvailTransient*` de bgfx B4 — ficha AB, relectura F2).
  Al terminar el tick el presupuesto se repone (no acumulativo).
- `GST_QueueCount(w)` / `GST_QueueAt(w, i)`: cola actualizada tras el
  reordenado (orden de prioridad real, para demo y diagnóstico).

## 3. Precarga predictiva

- `GSTConfig.preloadDist` (0 = OFF): secciones en la banda
  (`loadDist, preloadDist]` se ENCOLAN en clase 1. Se reportan en las
  listas normales (`JustLoaded`): para el dueño del render cargarse es
  cargarse.
- Histéresis de cola: una sección precargada sale de la cola si
  `dist > max(unloadDist, preloadDist)`; la de banda real, si
  `dist > unloadDist` (igual que v0.2).
- **Sesgo por velocidad** (predicción de marcha):
  - `v = posActual - posTickAnterior` (tick 1: `v = 0`).
  - `velBias` en `GSTConfig` (0 = 0.25, clamp 0..0.95).
  - key de clase 1: `key = dist * (1 - velBias * max(0, dot(dirSec, dirV)))`
    con `dirSec` = dirección normalizada cámara→centro AABB de la sección
    y `dirV` = dirección normalizada de `v` (si `|v| == 0`, `key = dist`).
    Adelanta lo que está EN la dirección de marcha; jamás reordena la
    clase 0 (la banda real manda siempre).
- Determinismo: la velocidad se DERIVA de las cámaras inyectadas (delta de
  posiciones), sin reloj de pared. Misma secuencia de cámaras = misma cola
  = mismas cargas (golden byte a byte).

## 4. Semántica sin cambios (regresión)

- Frustum p-vertex, LOD por escalones, histéresis de descarga, listas del
  tick, `GST_Tick` cierra la carga dentro del tick (lo cargado se ve al
  tick siguiente... NO: en v0.1 la carga DENTRO del tick ya marca
  `loaded` y `JustLoaded`; lo visible se evalúa ANTES en el mismo tick —
  semántica declarada: la recién cargada se ve al tick SIGUIENTE).
- Sin malloc por tick; sin raylib; C99.

## 5. Plan de verificación (puertas 4-7)

- **Oráculo gtest** (`../../../test/gstream/test_gstream_f0.c`): checks exactos de
  (a) prioridad: cercana carga antes que lejana con presupuesto 1; clase
  real antes que precarga con ambas en cola; desempate por índice;
  (b) IO: coste 3 con ioBudget 5 carga 1+1 y deja la tercera para el tick
  siguiente; anti-hambre con coste > ioBudget; `GST_IoLeft` exacto;
  (c) precarga: banda encola en clase 1, cancela fuera de banda, sesgo:
  dos secciones a IGUAL distancia, cámara avanzando → la de adelante
  carga primero (números exactos del key); (d) regresión: suite v0.2
  (919 checks) intacta; (e) golden de listas 60 ticks con reordenado
  activo; (f) fuzz con modelo espejo; (g) presupuesto GT_Budget.
- **Demo headless** (`../../../examples/gstream/demo_gstream_f0.c`): guion de ticks con la
  cámara avanzando — se ve la cola reordenarse, el presupuesto de IO
  racionar y la precarga adelantar lo que está en la dirección de marcha.
- **Demo visual**: fases nuevas en `demo_visual.c` (cola visible en HUD).
- Presupuesto: GT_Budget duro `GST_Tick` 512 secciones + cola llena
  ≤ 0.05 ms (franja compartida gstream+gassets: 0.20 ms).
