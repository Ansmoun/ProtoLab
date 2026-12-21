# gscene — REFERENCIAS

## Fuentes estudiadas

| Fuente | Qué se adoptó | Qué se descartó |
|---|---|---|
| Ren'Py `display/displayable.py`, `display/layout.py`, `display/transform.py` (MIT) | Contrato de nodo visible: hijos, render con tamaño y dos tiempos, eventos en orden inverso y.focus | Python, pygame surfaces, serialización de objetos arbitrarios y malloc por frame |
| Ren'Py `atl.py` (MIT) | Keys con tiempos, interpolación, easing, repeats y reemplazo desde el valor actual | Parser de texto ATL y ejecución de statements Python |
| Ren'Py `display/render.pyx`, `display/im.py` (MIT) | Caché por nodo/dimensiones/bases de tiempo, invalidación y redraw diferido | Caché global con hilos y surfaces mutables |
| Ren'Py `display/focus.py`, `display/gesture.py` (MIT) | Focus espacial/ordenado, picking y gestos de 8 direcciones | Dependencia de pygame y estado global oculto |
| Ren'Py `display/transition.py`, `display/motion.py` (MIT) | Transiciones old/new, pesos, máscara de control y eventos habilitados al terminar | Renderizado GPU dentro del núcleo |
| Ren'Py `loadsave.py`, `rollback.py` (MIT) | Snapshot bit-exacto y restauración con validación | Pickle, firmas RSA y serialización de callbacks |
| Godot/Irrlicht (conceptos documentados en el roadmap) | Jerarquía de nodos y transforms.world Compose | Copia de código o dependencias externas |
| gmath/ganchos de ProtoLab | Tipos GM_Vec3/GM_Quat/GM_Mat4 y composición por API pública | Duplicar álgebra interna |

## Decisión de implementación

`gscene` adopta los conceptos, no el código. El núcleo es C99, con
`GSCWorld` propiedad del host y pools estáticos. No hay hilos, reloj del
sistema, malloc, rayon de red ni backend gráfico. El backend recibe
`GSCRRender` y `GSCTransitionSample` y decide cómo dibujar en 2D o 3D.

Ren'Py declara MIT en `pyproject.toml` y sus archivos incluyen el notice de
Copyright/permiso. No se copiaron archivos ni fragmentos literales; las
atribuciones conceptuales quedan en este documento y en `CREDITS.md` si se
adopta código posteriormente.

## Límites deliberados

- Sin parser ATL textual: las keys se reciben como datos C.
- Sin TTF, UTF-8 shaping, audio, guardado en disco o preload en hilos.
  Esos sistemas se conectan por APIs públicas de `gui`, `audio`, `gsave`,
  `gassets` y `gstream`.
- La transformada mundial de TRS es una composición aproximada si hay
  escala no uniforme + rotación; la matriz mundial e inversa son la fuente
  autoritativa para render y picking.
- Snapshot restaura estado dinámico de declaraciones ya presentes; no
  serializa callbacks ni userdata.
