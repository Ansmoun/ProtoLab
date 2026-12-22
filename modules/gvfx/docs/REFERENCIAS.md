# REFERENCIAS — gvfx (puerta 1, catálogo §6.10 F3 #12)

Qué se estudió, qué se adopta, qué se descarta y por qué. Sin transcripción
de código: concepto según la regla de adopción del cuartel. Fichas del
cuartel (`Central-/ordenes/ProtoLab/rescate/fichas/`).

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gvfx |
|---|---|---|
| `godot/alfa-G1-render-pipeline.md` (+ familia decal de Godot 4) | decals como superficie | SOLO EL CONCEPTO de decal como efecto declarado (posición+normal+tamaño+vida); el proyectado real sobre G-buffer es territorio de postfx (F3, ya con bloom/composite). gvfx emite QUADS ORIENTADOS como datos: el backend los dibuja donde pueda. |
| `idtech/alfa-T7-frame-memory.md` | memoria por frame | SÍ la forma: TODOS los efectos viven en arrays fijos declarados en Init; cero malloc tras Init; la muerte de un efecto es compactación estable in-place (los supervivientes conservan orden de inserción y el contrato ASC de ids es ESTABLE, no índice crudo — lección texturas: AddDecal con remove swap-with-last sorprendió al auditor). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el contrato duro: la MISMA secuencia Add/Tick(dt) produce las MISMAS vistas BIT A BIT. El núcleo jamás lee un reloj: el dt lo pasa el juego. La edad envejece con float dt determinista y el fade es 1-edad/ttl calculado SIEMPRE con la misma fórmula (el oráculo la repite). |
| `particles/alfa-AB-particles.md` (+ modules/particles de la casa) | partículas vs efectos | FRONTERA CLARA: particles = N cuerpos efímeros con física por tick (módulo existente, BRAVO 8/8); gvfx = POCOS efectos de gameplay LARGEVIVOS (decals que persisten, trails que siguen a una entidad, flashes). gvfx NO reimite emisores ni afectores: la emisión la pide el gameplay. Sin azar en el núcleo: si un efecto necesita scatter, lo calcula el llamador con su semilla. |
| `love/bravo-L16-bezier.md` | curvas para trails | LA IDEA, no la maquinaria: el trail de gvfx es un anillo FIFO fijo de puntos con edad (el trail es la HISTORIA de la entidad, no una curva re-muestreada); el suavizado es del backend (F1). Interpolación de segmentos determinista por edad. |

## Base vendored

Ninguna. C99 puro: quads orientados por base ortonormal construida de la
normal con la MISMA fórmula que el oráculo repite (elegir eje menor,
cross×2, normalizar una vez por decal — tablas estáticas no aplican aquí,
pero la fórmula es canónica y reproducida bit a bit en el oráculo).

## Práctica del repo que gvfx ya sigue

- Errores como valores: Add rechaza con -1 (nulos, ttl ≤ 0, cola llena);
  tick con dt < 0 rechaza con -1 SIN envejecer nada.
- Determinismo de la casa: orden de inserción estable; la expiración
  COMPACTA in-place preservando orden (sin swap-with-last: los ids
  internos de la casa son estables mientras vivan).
- Presupuesto medido y publicado con GT_Budget y límite duro; ×4 bajo
  sanitizers documentado.
- Goldens byte a byte + fuzz gtest con modelo espejo + gemelos memcmp.

## Qué se descarta y por qué

- **Screen-space decals / proyección sobre G-buffer** (Godot 4, id Tech):
  requiere pipeline diferido; el overlay forward de la casa dibuja quads.
  El proyectado es techo (F4+), no mínimo F3.
- **Simulación de partículas dentro de gvfx**: duplicaría particles
  (8/8 auditado). gvfx emite ANCLAS; si un efecto quiere chispas, el
  gameplay instancia un emisor de particles en ese ancla.
- **Pooling con handles gen + lápidas** (estilo gassets): sobrediseño
  para ≤ 1024 efectos; la compactación estable por tick es O(n) barata y
  el orden resultante es determinista y simple de auditar.
- **Curvas Bézier/catenarias por efecto**: el trail FIFO basta para el
  mínimo F3; el shaping es trabajo del backend o del gameplay.
- **Random interno del núcleo**: cualquier azar rompe el H2 replay; el
  núcleo es PURA FUNCIÓN de la secuencia de llamadas.
