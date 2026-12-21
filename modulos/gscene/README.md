# gscene — grafo de escena 2D/3D

Núcleo C99 determinista para jerarquía de nodos, transforms, dos relojes,
caché de render, animación ATL-like, focus/eventos, gestos, transiciones,
snapshot y predicción de assets. Diseño: `docs/DISENO.md`; referencias:
`docs/REFERENCIAS.md`.

El host owns `GSCWorld`; no hay malloc, hilos ni backend gráfico en el núcleo.
La implementación y el oráculo se añaden en la siguiente unidad.
