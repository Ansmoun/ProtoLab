# MOTOR — gsprite (R1): sprites 2D en lotes ordenados por estado

Escrito ANTES del código, como manda el método. Dos mundos + fusión.

## Mundo 1 — la época (SNES/PSX/N64, banks de sprites)

- Los sprites viven en un BANK: una textura grande con celdas; dibujar
  es cambiar de bank lo menos posible (cambiar de bank cuesta líneas de
  blitter / ciclos de OAM).
- El orden de dibujo ES el orden de prioridad: capa (plano) primero,
  luego la celda/bank. El OAM de la SNES reordena por prioridad, no por
  distancia.
- Todo entero, ninguna indirección: la lista de sprites del frame se
  recorre UNA vez y cada entrada ya sabe a qué plano pertenece.

## Mundo 2 — el moderno (sprite batchers: Myth/Unity/SDL2 render)

- Sprite batcher: recoge N sprites, los ordena por textura/estado y los
  dibuja en el mínimo número de draw calls (una textura ligada = un
  lote). La clave es MINIMIZAR CAMBIOS DE ESTADO, no sprites.
- Orden estable: el orden dentro de lotes con la misma clave es el de
  inserción (alpha blending exige estabilidad: el resultado no puede
  depender de un sort inestable).
- Coste: sort O(n log n) en el caso general; con claves pequeñas se baja
  a counting sort O(n).

## Fusión (lo que hace el módulo)

- El núcleo recibe sprites como DATOS y emite LOTES = runs contiguos
  (capa asc, textura asc, inserción asc) con counting sort estable
  O(n) — claves pequeñas por diseño (8 capas × 16 textures).
- Un lote = UN cambio de textura. El consumidor liga la textura del
  lote y dibuja sus sprites seguidos (`GSB_BatchAt`).
- Determinismo: sin reloj, sin rand; el desempate del sort es el orden
  de inserción (estable por construcción del counting sort). Misma
  entrada → misma secuencia de lotes byte a byte.
- Sin malloc en el camino caliente (buffers estáticos del batcher).
- Fuera de alcance (unidad posterior si el FPS la pide): rotación por
  sprite, tint por vértice, atlas de recorte dinámico (eso vive en
  textures/RL_TEX), frustum culling (decisión del consumidor).
