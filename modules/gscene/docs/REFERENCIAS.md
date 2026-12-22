# gscene — REFERENCIAS

## Fuentes y referencias

| Fuente | Qué se adoptó | Qué se descartó |
|---|---|---|
| Ren'Py `display/displayable.py`, `display/layout.py`, `display/transform.py` (MIT) | Contrato de nodo visible: hijos, render con tamaño y dos tiempos, eventos en orden inverso y focus | Python, pygame surfaces, serialización de objetos arbitrarios y malloc por frame |
| Ren'Py `atl.py` (MIT) | Keys con tiempos, interpolación, easing, repeats y reemplazo desde el valor actual | Parser de texto ATL y ejecución de statements Python |
| Ren'Py `display/render.pyx`, `display/im.py` (MIT) | Caché por nodo/dimensiones/bases de tiempo, invalidación y redraw diferido | Caché global con hilos y surfaces mutables |
| Ren'Py `display/focus.py`, `display/gesture.py` (MIT) | Focus espacial/ordenado, picking y gestos de 8 direcciones | Dependencia de pygame y estado global oculto |
| Ren'Py `display/transition.py`, `display/motion.py` (MIT) | Transiciones old/new, pesos, máscara de control y eventos habilitados al terminar | Renderizado GPU dentro del núcleo |
| Ren'Py `loadsave.py`, `rollback.py` (MIT) | Snapshot bit-exacto y restauración con validación | Pickle, firmas RSA y serialización de callbacks |
| Godot/Irrlicht (conceptos documentados en el roadmap) | Jerarquía de nodos y transforms.world Compose | Copia de código o dependencias externas |
| gmath/ganchos de ProtoLab | Tipos GM_Vec3/GM_Quat/GM_Mat4 y composición por API pública | Duplicar álgebra interna |
| Godot `Control`/`CanvasItem` y `Camera3D` (conceptos generales) | Retención de UI, transforms locales, jerarquía y proyección de cámara | Lectura primaria pendiente; no se copió código |
| Irrlicht `ISceneNode`/`ICameraSceneNode` (conceptos generales) | Nodos de escena, transforms y cámaras perspektivas | C++ y carga de recursos externa |
| Filament `Camera`/renderer (conceptos generales) | Clip space, NDC, Near/Far y separación entre proyección y backend | Lectura primaria pendiente; no se copió PBR |
| Unity uGUI `RectTransform`/Canvas y Unreal Slate (referencias pendientes) | Modos de render de menús, anchor/pivot y transformación 2D en 3D | No adoptadas todavía; faltan fichas y lectura de fuente |

## Decisión de implementación

`gscene` adopta los conceptos, no el código. El núcleo es C99, con
`GSCWorld` propiedad del host y pools estáticos. No hay hilos, reloj del
sistema, malloc, rollo de red ni backend gráfico. El backend recibe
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

## Referencias primarias pendientes para la extensión UI 3D

La extensión usa conceptos generales y `gmath`, pero la puerta 1 de la
extensión no se da por firmada hasta leer las fuentes primarias de Godot
`Control`/`Camera3D`, Unity uGUI `RectTransform`/Canvas, Unreal Slate y la
cámara de Filament. Esas lecturas deben documentar adopta/descarta y licencia;
no se presenta esta nota como evidencia de auditoría.
