# glight — REFERENCIAS (puerta 1, ficha de creación §6.10)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`). Cero código externo.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta glight |
|---|---|---|
| `filament/alfa-F2-luz-fisica.md` (F2, Apache-2.0, doc oficial §Units §Direct lighting) | unidades fotométricas reales y modelos de atenuación | LA SEMÁNTICA DE LAS LUCES: direccional en iluminancia (lux), sin atenuación por distancia; point en intensidad (candelas) con ley de inversa del cuadrado; spot = intensidad + cono inner/outer con falloff. ATENUACIÓN: los dos problemas del doc (:1441-1448) resueltos explícitamente — división por cero a distancia 0 (epsilon de distancia) y esfera de influencia infinita (ventanado/windowing: la luz MUERE a su radio, no se estira). Pre-exposición como escalar log2 aparte (la luz no guarda color expandido). |
| `doom3/alfa-D1-render-materiales.md` (D1, GPL-3, lectura-concepto) | renderer forward de interacciones: el frame como vista única con colas ordenadas (AddLightSurfaces → AddModelSurfaces → SortDrawSurfs), luces como ENTIDADES del mundo con remove de las que no aportan | El CONCEPTO de las luces como datos del mundo que el renderer consume (AddLightSurfaces es una QUERY, no un callback): glight es el almacén determinista de esas luces y el consumidor itera. DESCARTA el pipeline de interacciones por superficie (stages, shaders): la casa decide GPU en rl3d, no aquí. |
| `bgfx/alfa-B3-pipeline-shaders.md` (B3, BSD-2, lectura-concepto) | pipeline state y orden del frame | El límite de 8 luces concurrentes del catálogo se materializa como ARRAY FIJO declarado en el contrato (el shader de rl3d itera un uniform array[8] — sin realojos ni uniform dinámicos). DESCARTA el dialecto .sc y las passes múltiples. |
| `bgfx/alfa-B2-views-orden-frame.md` (B2, BSD-2) | orden determinista del frame | Orden de evaluación determinista: las luces se ordenan por id de asignación (índice), jamás por puntero ni por orden de inserción externo — una query de luces activas da la MISMA lista para el mismo estado. |
| `idtech/alfa-T2-materiales-declarativos.md` (T2, lectura-concepto) | materiales declarativos en datos | VEREDICTO CONSERVAR el dominio: los materiales viven en gmat/rl3d; glight solo posee LUCES (posición/dirección/tipo/intensidad/radio/cono) — sin propiedades de superficie. |

## Qué se descarta y por qué

- **Unidades IES / fotométricas por archivo**: fuera del mínimo F1 —
  el perfil de intensidad por ángulo es el techo (probes/IES).
- **Sombras**: dominio de gshadows (F3); glight solo expone el estado
  que gshadows consumirá (tipo, dirección, radio, ángulo de cono).
- **IBL / probes por imagen**: techo del módulo (probes por vértice
  falsas si el budget lo exige, nunca IBL en v1).
- **Shaders y passes de render**: glight es núcleo de DATOS determinista
  (C99, sin malloc tras Init, compile-out); la GPU la toca rl3d con la
  capa fina del módulo, igual que textures con rl_tex_raylib.h.
- **Clustered forward**: techo documentado; el mínimo del catálogo es
  forward con array fijo de 8.

## Coste de la decisión (para puerta 5)

- Array fijo de 8 luces con asignación por índice: añadir luz es O(1)
  sobre el primer hueco libre; quitar es swap-with-last con reasignación
  de id (contrato de índices como en gworld — documentado en DISEÑO).
- Evaluación de atenuación por vértice (no por píxel) para el
  presupuesto del hardware objetivo (HD 2000): el oráculo mide el coste
  de evaluar N luces sobre M vértices con límite duro.
