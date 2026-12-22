# FEEDBACK ADMIN — modules/rlight (prueba en máquina real)

Fecha: 2026-12-16 (~21:45 VET) · Máquina: `void` (Intel HD 2000).

## Resultado: FUNCIONA BIEN

- demo2d: "igual de perfecta que siempre".
- demo3d: correcta; la oclusión "parece muy bien hecha".
- Rendimiento: 72 fps normal; al pulsar F7 cae a 15 fps. El admin pide
  revisar la optimización del modo que activa F7 (probablemente modo de
  sombras/rayos extra). Unidad: perfilar F7, encontrar el cuello
  (resolución de oclusión, overdraw, recompute por frame) y bajarlo a
  >=60 fps en Intel HD 2000.
