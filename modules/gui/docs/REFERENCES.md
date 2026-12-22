# gui — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. La base
documental original (dos mundos, fusión y descartes) vive en
`docs/ENGINE.md`; este archivo la pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gui |
|---|---|---|
| `godot/bravo-G7-animacion.md` (Tween: secuenciador de tweeners por propiedad, TransitionType×EaseType con fórmulas precalculadas, vive FUERA del mixer) | cómo anima un motor moderno las propiedades de UI | SÍ la idea central: tween = valor interpolado con easing tabulado que avanza en un Tick explícito. NO su secuenciador encadenable (loops, paralelo, callbacks): gui v1 tiene UN tween = UNA propiedad, con lápidas (ids estables) y done — presupuesto fijo, nada de asignación en caliente. Los 6 easings de gui (lineal, quad in/out, cubic out, expo out, elastic lite) son polinómicos/exponenciales baratos, no las 30+ fórmulas de `easing_equations.h`. |
| `godot/bravo-G9-translation.md` + `bravo-G33-translation.md` (TranslationServer: score de similitud de locale, dominios con fallback en cadena, pseudolocalización, plurales) | cómo se resuelve clave→texto por idioma | SÍ la tabla como DATO (registro clave→cadena por locale, cambio de locale en caliente) y el fallback honesto (locale actual → primer registro con la clave → la clave misma + contador de misses `GUI_LocMissing`, análogo al "mensaje original" de Godot). NO el score de similitud de locales (gui exige locale EXACTO: una sola política, verificable), ni plurales, ni pseudolocalización, ni dominios múltiples — una sola bolsa con presupuestos fijos (`maxLocEntries`, arena de KB declarados en Init). |
| `godot/bravo-G30-node.md` (ciclo de vida del árbol: propagación enter/ready/exit con órdenes distintos, guardia blocked) | cómo recorre un motor la jerarquía de nodos | La lección de orden: la propagación tiene UN orden documentado y defendido. gui resuelve el layout en UNA pasada padres→hijos (orden de declaración), y la visibilidad oculta la cadena entera — sin notificaciones, sin callbacks, sin mutación durante la resolución (la clase de bug que la guardia `blocked` de Godot perspecuta muere aquí por construcción: `GUI_Resolve` no llama código de usuario). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | Los tweens avanzan con el `dt` que el juego pasa a `GUI_Tick` (cero reloj del sistema); mismo input → mismo hover/click y mismo estado final bit a bit. El fuzz de la unidad de verificación usa golden byte a byte del estado final (rects + visibilidad + tweens). |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest (framework de la casa): checks contabilizados, goldens con regen explícita (`GT_UPDATE_GOLDEN=1`), fuzz determinista por semilla (20k), presupuesto con límite duro (`GT_Budget`). |

## Base vendored

Ninguna. El núcleo gui es C99 puro sin dependencias: la carga de fuentes
TTF y el dibujado son capa raylib (fuera del módulo). Dear ImGui y Unity/
Godot se estudiaron como CONTRASTE de comportamiento (docs/ENGINE.md §2),
no como código.

## Práctica del repo que gui ya sigue

- Cero malloc tras Init, presupuestos fijos (`maxWidgets`/`maxTweens`/
  `maxClipDepth`/`maxLocEntries`/`locArenaKB`), errores como valores
  (`GUI_ERR_*` consultable con `GUI_GetError()`), sin reloj del sistema —
  mismo contrato que hooks/gjob.
- Errores honestos de la era: widget duplicado, padre-no-declarado y
  presupuesto agotado se RECHAZAN (nunca se crece silenciosamente).
- Oráculo headless: la entrada se simula con `GUI_Pointer(x, y, pressed)`;
  demo visual raylib con captura commiteada + `../../../test/gui/pixel_oracle.py`.

## Qué se descarta y por qué

- **UI inmediata como modelo único** (Dear ImGui): re-declarar todo cada
  frame impide ids estables y presupuestos fijos; gui es retenido con
  declaración en setup y consulta inmediata por frame (`GUI_Clicked`).
- **Flexbox/grid completo** (CSS, idea tomada en ENGINE.md): medir-
  distribuir en dos pasadas con tamaños dependientes del contenido
  rompe el presupuesto O(widgets) fijo; anclas + offset + pivote cubren
  el layout de la era. Capa futura encima si la cola lo pide.
- **Splines / AnimationTree** (Godot G7): mezcla de curvas y grafo de
  estados es territorio de animación, no de UI; easing polinómico basta
  para transiciones de menú de la era PS2.
- **Dibujar en el núcleo / parsear TTF en el núcleo** (descartes ya
  documentados en ENGINE.md): el núcleo es matemática y estado; texto =
  tabla de anchos inyectable (`GUI_SetFont`).
- **Score de locales / dominios / plurales** (Godot G9/G33): una sola
  política exacta con fallback documentado; el dato manda.

## Code-first / neon_survivor (conceptos, sin licencia detectada)

- **ADOPTA (concepto)**: iconos UI vectoriales rasterizados desde una
  función SDF, con glow neon y alpha determinista. `GUISdfRaster` es C99
  propio; no se copian las closures Rust ni las textures generadas.
- **DESCARTA — fuentes externas obligatorias**: el SDF genera iconos, no
  reemplaza la carga TTF de `GUIFont`; las fuentes siguen siendo datos.

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (código MIT de Godot en repositorios externos).
