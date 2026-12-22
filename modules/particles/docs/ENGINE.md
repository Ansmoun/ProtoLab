# MOTOR — Partículas (módulo 1): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 5 — el 5º de mi lista y el más complejo de la primera
> mitad. Mismo camino del laboratorio: el NÚCLEO decide (spawn, física de
> vida, curvas, presupuesto — matemática pura, headless, determinista) y la
> capa raylib APLICA (billboards 2D / sprites 3D).

## 1. Qué ES un motor de partículas aquí (modelo central)

- **Emisor como dato** (moderno): posición, dirección base + cono de
  dispersión, caudal (partículas/segundo), ráfagas (bursts), vida, curvas de
  tamaño/color/velocidad sobre el ciclo de vida, gravedad y fricción. Un
  emisor no es código: es una struct parametrizable que el consumidor llena.
- **Pool fijo con presupuesto** (época): `RLPT_MAX_PARTICLES` en un array
  estático, sin malloc; cada emisor respeta su presupuesto y el global.
  Nada crece sin permiso: si el pool está lleno, el spawn más antiguo/peor
  prioridad cede o el nuevo se descarta (misma filosofía del presupuesto de
  voces de Audio).
- **Partícula de la época**: un punto que no colisiona, vive, se mueve y
  muere (Doom/Quake). La forma la pone el DIBUJO (círculo, billboard,
  sprite), no la simulación: el núcleo solo conoce posición, velocidad,
  edad, vida, tamaño y color.
- **Determinismo por defecto**: RNG xorshift32 con semilla inyectable y
  paso fijo integrado dentro de `RLPT_Tick(dt)` (acumulador). El mismo
  guion (semilla + secuencia de ticks) produce SIEMPRE las mismas
  partículas — requisito del oráculo y de la comprobabilidad del laboratorio.
- **Escalera de calidad 0-3** (parametrizado, nada de todo o nada): escala
  el caudal y el techo de partículas (0 = 25% … 3 = 100%), de modo que el
  mismo emisor funciona en hardware modesto con solo bajar el escalón.

Restricción declarada: **Tick con 256 partículas vivas y 4 emisores
≤ 0.05 ms**, sin malloc, determinista (semilla fija → misma simulación).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **Niagara (Unreal)**: emisores apilables, cada uno un grafo de módulos
  (spawn → initialize → update → render). Lo que se adopta: emisor-como-dato
  con fases claras y curvas por ciclo de vida. Lo que se descarta: grafos
  arbitrarios de módulos encadenables en runtime (infraestructura pesada,
  imposible sin reflección ni editor).
- **VFX Graph (Unity)**: simulación GPU, millones de partículas. Se descarta
  aquí: el laboratorio pide núcleo determinista y headless; la GPU no es
  determinista ni medible igual en cada máquina. La Fase 4 del ROADMAP deja
  anotado el camino (calcular en CPU, dibujar en GPU).
- **Unity ParticleSystem**: curvas de tamaño/color/velocidad, emission rate
  + bursts. Se adopta: rate + bursts + curvas lineales por edad (lerp entre
  valor inicial y final: la época ya interpolaba así sus sprites, y una
  recta entre dos extremos cubre el 90% de los usos sin un editor de curvas).

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Doom/Quake (1993-1996)**: partículas = puntos sin colisión con vida
  corta, presupuestos duros, nada de estados por partícula salvo lo mínimo
  (pos, vel, edad). Se adopta: struct de partícula mínima en un pool estático
  y físicas baratas (gravedad + fricción exponencial, sin colisiones).
- **Sprites encadenados (build engines, SNES/PS1)**: el smoke eran 8 frames
  de sprite interpolados; el color, una rampa de paleta. Se adopta: curvas
  por interpolación lineal color-inicial→color-final y
  tamaño-inicial→tamaño-final, exactamente el mismo truco con floats.
- **Blending aditivo (chispas/explosiones)**: se documenta como MODO de
  render en la capa raylib (additive para chispas, alpha para smoke), no como
  parte del núcleo: el núcleo no sabe de blending.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                      | Del mundo de época                      |
|----------------------------------------|------------------------------------------|
| emisor-como-dato, fases spawn/update   | pool estático fijo, sin malloc           |
| rate + bursts + curvas de vida (lerp)  | structs de partícula mínimas             |
| presupuesto global + por emisor        | presupuesto duro como contrato           |
| escalera de calidad 0-3                | puntos que no colisionan (baratos)       |
| semilla inyectable → determinismo      | integración a paso fijo (la época no     |
|                                        | podía permitirse dt variable)            |

Se descarta de ambos mundos: simulación GPU (no determinista aquí), colisión
de partículas con el mundo (módulo de Físicas no existe; se llama por API
cuando exista), subemisores que paren emisores (recursión de presupuesto sin
editor), fuerzas por ruido 3D de alta calidad (curl noise — coste alto; el
handheld de Cámara ya demostró que 3 senos bastan para el look barato).

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide a sí misma (scope `particles_tick`),
  igual que audio/postfx/camera. Presupuesto declarado `particles_tick`.
- **Cámara (3)**: si el consumidor quiere que las partículas sacudan, es él
  quien llama a `RLC_Trauma()` al emitir — el módulo de partículas no llama
  a nadie del render: solo produce datos.
- **Físicas (8) — NO EXISTE AÚN**: las colisiones quedan como hook
  documentado (callback opcional del consumidor por partícula); diseñado
  sin él, como permite la orden.
