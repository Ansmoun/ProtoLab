# gvfx — DISEÑO (puerta 2, catálogo §6.10 F3 #12)

Contrato verificable del módulo. El PORQUÉ vive en `docs/REFERENCIAS.md`;
la fuente de verdad de la API es `src/gvfx.h`. Escrito ANTES del código
de la unidad F0 (testamento v1.0: docs antes que código).

## Objetivo del roadmap (§6.10 F3 #12)

"gvfx: decals, trails, flashes, presupuesto". El núcleo es C99 headless:
los efectos son DATOS con vida determinista; raylib es solo un backend
consumidor (fuera del oráculo, F1+). Nada de azar ni relojes en el núcleo.

## API pública (`src/gvfx.h`)

- Vida: `GV_Init(GVFx* fx)` — capacidades fijas por `-D`:
  `GV_MAX_DECALS` 1024, `GV_MAX_TRAILS` 64, `GV_TRAIL_POINTS` 32,
  `GV_MAX_FLASHES` 64 (compilables).
- `GV_Decal(fx, pos[3], normal[3], size, color, ttl)` — añade un decal
  (quad orientado a la normal). 0 ok | -1 nulos / ttl ≤ 0 / size ≤ 0 /
  cola llena. Devuelve el id interno estable (ASC por orden de inserción;
  los ids de los VIVOS no cambian al expirar otros — compactación estable,
  NO swap-with-last).
- `GV_Flash(fx, pos[3], radio, color, ttl)` — destello puntual.
  Mismos errores; radio ≤ 0 = -1.
- `GV_TrailPoint(fx, id, pos[3], ttl)` — añade un punto al trail `id`
  (crea el trail la primera vez; anillo FIFO de GV_TRAIL_POINTS). Cada
  punto lleva SU ttl (el trail vive mientras tenga puntos). -1: nulos /
  ttl ≤ 0 / sin slot libre (y no existe el id).
- `GV_Tick(fx, dt)` — envejece TODO: edad += dt; expirados fuera con
  compactación estable (orden de inserción de supervivientes intacto).
  dt < 0 = -1 sin efecto; dt = 0 válido (vista estable).
- Consulta (solo lectura del estado actual): `GV_View(fx, out)` llena
  `GVView`: `decals[]/nDecals` (quad: base ortonormal de la normal +
  alpha = 1-edad/ttl), `flashes[]/nFlashes` (intensidad = (1-edad/ttl)²,
  expandida en datos, no en luz), `trails[]/nTrails` (segmentos como
  pares consecutivos del anillo con alpha por punto). Streams contiguos,
  sin punteros ocultos.
- `GV_Clear(fx)` — borra todo (vuelve al estado post-Init).

Tipos: `GVColor` = uint32 RGBA 0xRRGGBBAA (convención de la casa);
`GVDecalView{pos[3], normal[3], size, color, alpha}`, `GVFlashView{pos[3],
radio, color, intensidad}`, `GVTrailView{id, pts[GV_TRAIL_POINTS][3],
alphas[GV_TRAIL_POINTS], nPts}`. Floats copiados TAL CUAL; alpha es el
ÚNICO valor derivado, con fórmula canónica que el oráculo repite bit a bit.

## Estructuras de datos

- `GVFx` estático por parte del consumidor. Arrays fijos: decals, flashes,
  trails (cada trail: anillo FIFO de puntos con edad propia), todo
  preasignado en Init. CERO malloc tras Init.
- Edad por efecto (`age`), ttl propio. El fade NO toca el color: el alpha
  se calcula EN LA VISTA (el estado guarda edad; la derivación es pura).
- Base ortonormal del decal: eje auxiliar = eje cardinal de MENOR
  componente absoluta de la normal; t1 = normalize(cross(aux, n));
  t2 = cross(n, t1). Los 4 corners son pos ± t1·size ± t2·size — la
  fórmula EXACTA vive aquí y la repite el oráculo.

## Máquina de estados

1. `GV_Init`: contadores a 0, ids a 0. (Id interno: contador monotónico;
   los trails se buscan por id con búsqueda lineal ≤ 64.)
2. `GV_*Add`: valida, escribe el efecto con age = 0, sube contador.
   Rechazo = -1 SIN efecto parcial.
3. `GV_Tick`: age += dt en todos; barrido estable que compacta (los
   supervivientes conservan su orden relativo); trails: puntos viejos
   fuera del anillo (head avanza), trail vacío liberado.
4. `GV_View`: deriva alpha/intensidad con las fórmulas canónicas; no muta.

## Determinismo (H2)

La misma secuencia Init+Add*+Tick(dt)* produce vistas BIT A BIT idénticas:
sin reloj, sin azar, sin malloc, floats puros. El oráculo exige gemelos
memcmp de las vistas y golden del digest.

## Códigos de error

-1 = fx/argumentos nulos, ttl ≤ 0, size/radio ≤ 0, dt < 0, cola llena
(decals 1024 / trails 64 / flashes 64 / puntos del trail llenos). Ningún
camino de error muta estado.

## Presupuesto (límites duros, GT_Budget, medidos en esta unidad)

- `GV_Tick` casa llena (1024 decals + 64 trails × 32 pts + 64 flashes):
  ≤ 0.05 ms nativo (×4 ASan documentado).
- `GV_View` casa llena: ≤ 0.10 ms nativo.
- `GV_Decal` × 1024: ≤ 0.10 ms nativo.

## Pooling observable (extensión)

`GVFx` añade tres contadores al final de la estructura:
`decalHighWater`, `flashHighWater`, `trailHighWater`. Se actualizan al
agregar efectos y son el máximo histórico de ocupantes simultáneos de
cada pool fijo. `GV_Clear` conserva estos high-water (como `nextId`);
solo `GV_Init` los reinicia. Así el caller puede medir reutilización de
pool sin malloc y sin cambiar la compactación estable actual.

Verificación: high-water tras agregar, persistencia tras expirar y
`GV_Clear`, reutilización sin aumentar el máximo y reset en `GV_Init`.
