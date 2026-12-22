# ENGINE.md — qué es una UI aquí (módulo 4, fuentes incluidas)

## 1. Qué ES aquí

El motor de interfaz: **jerarquía de widgets con layout resoluble** (anclas
y rects), **entrada inyectable** (hit-testing puro, sin ventana), **9-slice
y atlas** (rects calculados, no dibujo), **layout de texto** con un
proveedor de métricas de glifo inyectable (medir, partir en palabras,
alinear — la carga tipográfica real es capa raylib), **easing barato**
(tweens de propiedades), **transiciones entre planos** (capas 2D con
perspectiva falsa, camino PS2), **recortes** (pila de clips) y
**localización** (tablas clave→cadena con cambio de locale en caliente).
Núcleo C99 puro headless: la UI es matemática y estado; dibujar es de la
capa raylib que vendrá después.

## 2. Mundo moderno — motores maduros

- **Dear ImGui (inmediato)**: la UI se declara cada frame; cero estado
  retenido, feedback instantáneo; su lección: el hit-test es un punto
  dentro de un rect, nada más.
- **Unity/Godot (retenido)**: árbol de widgets con anclas y pivotes; el
  layout se resuelve en una pasada de padres a hijos; canvases en espacio
  de mundo (world-space) para UI sobre objetos 3D.
- **CSS flexbox (idea)**: medir contenido, luego distribuir; alineación
  por pivote.
- Se toma de lo moderno: **jerarquía con anclas/pivote**, **resolución en
  una pasada**, **world-space 3D** (canvas con base ortonormal proyectable),
  y la **tabla de cadenas** (localización como datos, no código).

## 3. Mundo de época — hardware limitado

- **UIs de PS2**: menús con perspectiva falsa — capas 2D desplazadas y
  escaladas con un factor; transiciones por desplazamiento de capas, no
  por matrices generales. Baratas y con carácter.
- **9-slice**: bordes que no se estiran y centro que sí; rects fijos
  precalculables.
- **Atlases**: una textura, rects UV por elemento; nada de textures por
  widget.
- **Fuentes de la era**: bitmap fonts con métricas tabuladas (ancho por
  glifo, altura de línea, línea base); el texto se mide sumando anchos de
  tabla, se parte por palabras con el espacio como separador.
- Se toma de la época: **presupuestos fijos** (maxWidgets/maxClips),
  **easing barato** (polinómicos y exponencial, no curvas de spline),
  **atlases y 9-slice como pura matemática de rects**, y **texto medido
  con tabla de anchos** (el proveedor de métricas se inyecta: la era
  cargaba su .fnt; aquí puede alimentarlo raylib o una tabla a mano).

## 4. La FUSIÓN — qué se toma de cada lado y por qué

1. **Retenido con layout en una pasada** (moderno): árbol declarado una
   vez, `GUI_Resolve` propaga rects de padres a hijos O(widgets). El
   inmediato se emula por encima: `GUI_Clicked("btn")` consulta el estado
   del frame (lo mejor de ImGui sin su coste de re-declarar).
2. **Anclas + pivote + offset** (moderno, semántica de Unity simplificada):
   cada widget ancla sus bordes a fracciones del padre más un offset en
   píxeles; el pivote decide su punto de giro/escala.
3. **Entrada inyectable** (moderno inmediato, probado headless): el motor
   alimenta `GUI_Pointer(x, y, pressed)` y `GUI_Tick` marca hover/click;
   sin ventana, el oráculo y la demo simulan el dedo.
4. **9-slice + atlas** (época): `GUI_NineSlice` calcula los 9 rects
   destino y `GUI_AtlasRect` los UV — pura aritmética, testable sin GPU.
5. **Texto con métricas inyectadas** (época): `GUIFont` = tabla de anchos
   + altura de línea + línea base; `GUI_MeasureText`/`GUI_WrapText`
   (partida por palabras, ancho máximo) y `GUI_DrawTextLayout` que emite
   posición por glifo. La fuente REAL (TTF/bitmap) la carga la capa
   raylib y rellena la tabla — las fuentes van aquí, como manda el módulo,
   pero el núcleo no parsea ficheros.
6. **Easing barato** (época): LINEAR, QUAD_IN/OUT, CUBIC_OUT, EXPO_OUT y
   ELASTIC_LITE (una sola iteración de rebote); tweens por widget con
   duración y callback al terminar.
7. **Transiciones entre planos** (PS2): pilas de capas con offset
   horizontal y factor de escala; `GUI_PushPlane/PopPlane` + tween de
   entrada/salida — el menú "se desliza" como en la época, sin matrices.
8. **World-space 3D** (moderno): canvas con origen + base (right/up) y
   tamaño; `GUI_Canvas3DProject` mapea un punto del canvas a mundo (y el
   inverso para el puntero) — la UI sobre un cubo, sin renderizar nada.
9. **Localización** (moderno como datos): tabla clave→cadena por locale,
   cambio en caliente, fallback al locale por defecto con conteo de faltantes.
10. **Recortes** (época): pila de rects (intersección), presupuesto fijo;
    la capa raylib la traduce a scissor.

**Lo que se DESCARTA y por qué:**
- **Dibujo/render en el núcleo**: es matemática pura; la capa raylib
  dibuja rects/glifos con la textura-atlas que le entreguen.
- **Carga de TTF en el núcleo**: parsear fuentes es de la capa de
  recursos; el núcleo consume métricas ya tabuladas (contrato probado
  headless con tablas a mano).
- **Layout flex/grid completo**: anclas + pivote cubren el 90% de una UI
  de juego; flexbox completo es un módulo aparte si el ecosistema lo pide.
- **Widgets complejos (scroll, listas)**: se construyen ENCIMA con anclas
  + clips + tweens; el núcleo da las piezas, no el catálogo.
- **Animación por spline**: easing polinómico/exponencial es imperceptible
  en UI y cuesta 4 líneas (la era no pagaba splines por botón).

### Coste declarado (contrato, verificado en el oráculo)
- `GUI_Resolve` con 256 widgets: **≤ 0.05 ms**.
- `GUI_WrapText` de 512 chars: **≤ 0.02 ms**.
- Cero malloc tras `GUI_Init`; presupuesto fijo de widgets/clips/tweens.

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **rlight**: núcleo único con dos salidas (aquí: rects 2D y proyección
  3D del mismo estado).
- **ShakoTan/Musi**: UIs con números mágicos de píxeles por pantalla; aquí
  todo es ancla+offset relativo al padre — se adapta a cualquier resolución.
- **Lane**: el schema vence al guess; aquí el schema es la jerarquía
  declarada y sus errores honestos (duplicado, padre no declarado).

## 6. Límites honestos (lo que gui NO hace, v0.1)

- No dibuja: entrega rects, UVs, posiciones de glifo y estado de input.
- No carga TTF/bitmap fonts: consume tablas de métricas inyectadas.
- Sin scroll/listas/catalog: piezas para construirlas, no el catálogo.
- El 3D es proyección de canvas, no render en textura (eso es capa raylib).
- Sin focus por teclado todavía (entrada de puntero primero; teclado en
  ROADMAP cuando el ecosistema lo pida).
