# gscene — REFERENCIAS (puerta 1, ficha de creación catálogo §6.10 #16)

Qué se estudia, qué se adopta y qué se descarta. Fichas del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y lecciones OMEGA.

## Fichas del cuartel

### Godot — bravo-G30 (Node: ciclo de vida jerárquico)

- **ADOPTA**: orden asimétrico del ciclo: entrada padre→hijos y salida
  hijos→padre; gscene usa preorder padre→hijos para `GSC_Walk` y deja el
  destroy invertido como unidad posterior documentada.
- **ADOPTA**: ready fondo-arriba y guardia de mutación durante propagación
  son conceptos para el futuro; v1 no propaga eventos ni ready.
- **ADOPTA**: re-check de pertenencia durante walks para evitar doble entrada.
- **DESCARTA**: Viewport, señales, grupos y restricción de hilo de Godot;
  gscene es sólo grafo+transforms C99.

### Godot — alfa-G3 (arquitectura del editor)

- **ADOPTA**: la jerarquía de escena es dato editable y el dock de árbol es
  una vista sobre el mismo runtime, no una copia.
- **ADOPTA**: attach/reparent como operación sobre nodos vivos; gscene
  permite adjuntar cámara/arma a cualquier hueso por API pública.
- **DESCARTA**: inspectors, property-list dinámicos y undo/redo (techo F5).

### Handmade Hero — bravo-H2 (replay y determinismo)

- **ADOPTA**: mismo estado inicial + misma secuencia de operaciones = mismo
  dump byte a byte; walks siempre por id ASC y sin orden de hashes/punteros.

## Lecciones OMEGA (docs/LECCIONES-OMEGA-2026-12-18.md)

- **Raíces con padre=0**: provoca loop infinito en `GSC_Global`; gscene usa
  `-1` como único padre nulo y visited mask en walks.
- **Slot/id O(n)**: la ficha histórica muestra altas 5.66→0.063 ms con hash
  id→slot; v1 usa ids densos 0..63, así el lookup es O(1) sin hash oculto.
- **Doble descuento contable**: stats de walk se resetean por walk y se
  verifican contra el modelo, no se acumulan dos veces.

## Módulos de la casa

- **gmath**: vectores/quaternions/matrices como referencia algebraica.
- **gworld**: entidades y queries; gscene no duplica ECS, sólo jerarquía.
- **gtest**: checks exactos, goldens, fuzz y GT_Budget.

## Qué NO es gscene

- No es un ECS ni un serializer de scenes (.tscn/.glb).
- No propaga eventos, ready, señales ni mutación diferida en v1.
- No hace animación, IK ni attach específico a huesos: attach es genérico
  por parent de nodo y los consumers interpretan los nombres.
