# gui — módulo 4: Motor de UI con fuentes (BRAVO)

Interfaz de usuario como matemática y estado: jerarquía de widgets con
layout resoluble en una pasada, entrada inyectable con hit-testing puro,
9-slice y atlas, layout de texto con métricas inyectables (medir, partir
por palabras), easing barato con tweens, transiciones entre planos (camino
PS2), pila de recortes, canvas 3D proyectable y localización por tablas.
C99 puro, presupuestos fijos, cero malloc tras `GUI_Init`. Dibujar es de la
capa raylib; este núcleo entrega rects, UVs, líneas de texto y estado.

## API pública (v0.1.0)

```c
GUI_Init(&cfg); GUI_Shutdown();

/* jerarquía: anclas (fracciones del padre) + offset (px) + pivote */
GUIDef defs[] = {
    {"menu",   -1, 0.25f, 0.2f, 0.75f, 0.8f, 0, 0, 0, 0, 0.5f, 0.5f},
    {"btn_jugar", 0, 0.5f, 0.3f, 0.5f, 0.3f, -60, 0, 60, 28, 0.5f, 0.5f},
};
GUI_DefineAll(defs, 2);
GUI_Resolve(1280, 720);              /* una pasada, padres a hijos */

/* entrada inyectable: sin ventana, probado headless */
GUI_Pointer(x, y, pressed);
GUI_Tick(dt);                        /* tweens + hover/click */
if (GUI_Clicked("btn_jugar")) { /* ... */ }

/* fuentes: métricas tabuladas (la era), TTF real = capa raylib */
GUI_SetFont(&fuente);                /* anchos por glifo + línea base */
float ancho = GUI_MeasureText("Play", &alto);
int n = GUI_WrapText(desc, 100.0f, lines, 8);

/* piezas de la época, matemática pura */
GUIRect ns[9]; GUI_NineSlice(rect, 12, ns);
GUIRect uv = GUI_AtlasRect(4, 2, 5);
float v = GUI_TweenValue(GUI_Tween(400, 0, 0.6f, GUI_EASE_ELASTIC_LITE));
GUI_PlaneTransform(1, t, &offsetX, &escala);   /* transición PS2 */
GUI_PushClip(rect); /* ... */ GUI_PopClip();
GUIVec3 p = GUI_Canvas3DProject(&canvas3d, 50, 50); /* UI sobre un cubo */

/* localización: tablas, cambio de locale en caliente, fallback contado */
GUI_LocAdd("es", "menu.jugar", "Jugar");
GUI_LocSet("en");
const char* s = GUI_Loc("menu.jugar");
```

## Parametrización

- Presupuestos en Init: `maxWidgets` (0=256), `maxTweens` (0=64),
  `maxClipDepth` (0=16), `maxLocEntries` (0=256), `locArenaKB` (0=16 KB).
- Easing: LINEAR, QUAD_IN/OUT, CUBIC_OUT, EXPO_OUT, ELASTIC_LITE.
- El layout es relativo: mismas fracciones en cualquier resolución.

## Verificación (F0: oráculo bajo gtest)

- Oráculo: `make test` — 377 checks gtest (layout en dos resoluciones, cadena de
  visibilidad, hit-testing con z-order por declaración, invisible no
  recibe, 9-slice/atlas, texto con '\n' y palabras que desbordan enteras,
  curvas de easing en puntos concretos, tweens/done/kill/presupuesto,
  planos, clips con intersección, canvas 3D ida y vuelta, localización con
  fallback y faltantes contados; migrado 1:1 del oráculo clásico).
- Fuzz gtest 20k iteraciones (semilla 0x6A4C47, modelo exacto: widget/
  visibilidad/tween/done-valor/LocAdd-LocSet-lectura/rects finitos,
  saturación ERR_FULL como estado) + golden byte a byte del estado final
  (`../../test/gui/golden/fuzz_estado_v1.bin`, magic "GUG1"; regen estable ×2,
  sha256 8c2d212f…).
- ASAN+UBSAN limpio: `make asan` (oráculo + fuzz instrumentados).
- Demo: `make demo` — 7/7 fases (menú, dedo simulado, 9-slice, fuentes de
  la era, elastic, planos PS2, ES/EN + cubo) + pixel_oracle sobre
  `../../examples/gui/captura_final.png` (PIXEL_ORACLE_OK).
- Presupuesto duro (GT_Budget, 2026-12-17): `GUI_Resolve` 256 widgets =
  0.0004 ms (contrato ≤ 0.05); `GUI_WrapText` 512 chars = 0.0004 ms
  (contrato ≤ 0.02). Margen ~100x.

## Bugs cazados por el oráculo durante la construcción

- `GUI_WrapText` podía colgar INFINITO: al cortar en el último espacio y
  recortar espacios finales, la línea retrocedía hasta su inicio
  (`end == lineStart`). Fix: progreso garantizado + los espacios nunca
  abren línea.
- Fallback de localización: primero el locale activo, después el PRIMER
  registro que tenga la clave; sin ninguna, la clave misma con contador.

## Dependencias

- NINGUNA en el núcleo y el oráculo (ni raylib ni otros módulos). Las
  fuentes van aquí por diseño del módulo: el núcleo consume tablas de
  métricas; parsear TTF y dibujar glifos es la capa raylib de este módulo
  (pendiente del desbloqueo rlsw, ver canal [R01]).

## Documentación

- `docs/MOTOR.md` — dos mundos: Dear ImGui/Unity/Canvas × PS2/atlases/
  9-slice/bitmap fonts; fusión, descartes y coste declarado.
- `ESTADO.md` — unidades cerradas con evidencia y siguiente paso.

## Verificación opcional contra raylib real

El núcleo es headless (matemática de rects/métricas); contra raylib de
verdad (setup rlsw del cuartel, requiere ventana: Xvfb :99), opcional:

```
make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
```

Prueba: `GUI_Resolve` produce rects que PINTADOS en una ventana real
aparecen donde toca (verificación de píxeles del frame: barra inferior,
botón hijo y fondo), el hit-testing arranca con el puntero real y el
módulo cierra limpio. Hallazgo documentado: el framebuffer del renderer
software RLSW es BGRA (R/B intercambiados al muestrear).

## API pública completa

El flujo principal (Init → Define → Resolve → Pointer/Tick → Hover/Clicked)
está en "En 10 líneas". Resto de la superficie (referencia canónica:
`src/gui.h`):

| Símbolo | Papel |
| --- | --- |
| `GUI_Id` / `GUI_Parent` / `GUI_Count` / `GUI_Rect` | introspección de la jerarquía y rect resuelto |
| `GUI_SetVisible` / `GUI_Visible` | visibilidad por widget (afecta hit-testing) |
| `GUI_Hover` / `GUI_Down` | estado puro del puntero (hover; hover+apretado) |
| `GUI_Ease` | función de easing suelta (t 0..1 → 0..1) |
| `GUI_TweenDone` / `GUI_TweenKill` | ciclo de vida del tween |
| `GUI_ClipRect` | clip vigente (intersección de la pila; viewport si vacía) |
| `GUI_Canvas3DUnproject` | inversa del canvas 3D: mundo → px del canvas |
| `GUI_LocMissing` | claves ausentes en el último tick de consulta de localización |
| `GUI_GetError` | último error (para ids -1 de Define) |

## Garantías (verificadas por el oráculo)

Layout resoluble en UNA pasada (anclas + pivote + offset relativo al padre,
raíces contra el viewport); hit-testing puro con estilo inmediato por
encima; 9-slice y atlas como matemática de rects; texto con métricas
inyectables (medir/parte/alinea, sin renderizar); easing polinómico y
exponencial (la era no pagaba splines por botón); transición de planos con
perspectiva falsa (camino PS2); pila de recortes con intersección; canvas
3D proyectable y su inversa; localización por tablas con cambio de locale
en caliente y fallback al defecto. Cero malloc tras Init. Coste: Resolve de
256 widgets 0.0004 ms (<= 0.05), WrapText de 512 chars 0.0004 ms (<= 0.02).
ASAN+UBSAN limpio (U58).

## Límites honestos (v0.1)

No renderiza: entrega rects/métricas/clip; pintar es capa raylib del
proyecto. Una fuente activa a la vez (`GUI_SetFont` global). Sin widgets
compuestos (lista, tabla, scroll virtual: se componen con la jerarquía).
WrapText por palabras: sin medición por glifo ni kerning. Las cadenas de
localización viven en una arena fija (no crecen tras Init). Detalles:
docs/MOTOR.md.

## Presupuesto de rendimiento (medido, verificado por el oráculo)

Resolve 256 widgets = 0.0004 ms (contrato ≤ 0.05 ms), WrapText 512 chars
= 0.0004 ms (≤ 0.02 ms), cero malloc tras Init, ~100× de margen. La demo
visual (rects + texto por frame) es trivial para cualquier GPU: objetivo
interno >=60 fps equivalentes sobrado (corrida de captura sostiene 240
frames sin caída incluso en GL software).

## Madurez autónoma: captura + oráculo de píxeles

El paquete de evidencia del registry se reproduce exacto con:

```bash
make test                   # oráculo headless: 374 checks
make glshot                 # RAYLIB_HOME=/workspace/raylib-src-6
# (equivalente: LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu \
#  DISPLAY=:99 ./build/demo_visual --shot ../../examples/gui/captura_final.png --frames 240)
python3 ../../test/gui/pixel_oracle.py ../../examples/gui/captura_final.png   # PIXEL_ORACLE_OK
make rlcheck                # píxeles del frame real (orientación autodetectada)
```

La captura commiteada es `../../examples/gui/captura_final.png` (800x480, 240 frames):
menú anclado con puntero simulado en hover sobre "Jugar", panel 9-slice
con texto partido por `GUI_WrapText`, banner con tween elástico y lista
recortada por clip. El oráculo de píxeles (`../../test/gui/pixel_oracle.py`, solo
stdlib) falla si la imagen es negra, sin contenido, o si no ve el HUD
anclado, el hover real, el 9-slice, el banner del tween ni el texto. La
corrida completa queda en `../../test/gui/ultima_corrida.log`.

## Iconos SDF neon (`gui_sdf.h`)

```c
GUISdfRaster(64, color, 7.2f, circle_sdf, &radius, rgba, sizeof rgba);
```

Rasteriza una función de distancia firmada a RGBA8 con fill, glow y alpha
deterministas, sin malloc ni texturas externas. `make test` incluye 78
checks y `make asan` los repite con ASan/UBSan.
