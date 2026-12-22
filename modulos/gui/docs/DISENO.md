# gui — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en `docs/MOTOR.md`; la
fuente de verdad de la API es `src/gui.h`. Este documento se escribió
ANTES de la unidad de verificación F0 (migración del oráculo a gtest).

## Rasterizador SDF para iconos neon (extensión `gui_sdf.h`)

```c
typedef float (*GUISdfFn)(float x, float y, void *ctx);
int GUISdfRaster(uint32_t size, const float color[3], float glowRate,
                 GUISdfFn sdf, void *ctx, uint8_t *outRgba, uint32_t cap);
```

- Para cada pixel, coordenadas normalizadas `[-1,1]`; `sdf` devuelve
  distancia firmada (negativa = interior). El caller decide la forma
  (círculo, arma, glifo) sin assets.
- `fill = 1 - smoothstep(-0.01, 0.03, d)`;
  `glow = exp(-max(d,0) * glowRate)`;
  `core = (1 - smoothstep(-0.045, 0.005, d)) * 0.58`.
- RGB = `color * (glow*0.76 + fill*0.78) + core`, clamp a 0..1;
  alpha = `clamp(fill + glow*0.25, 0, 1)`. Salida RGBA8.
- `size` 1..256, `cap >= size*size*4`, `color` y `sdf` no nulos,
  `glowRate > 0`. Error antes de escribir si el buffer no alcanza.
- Sin malloc, sin reloj: mismo SDF → mismos bytes.

Verificación: centro/corner alpha, glow cerca del borde, determinismo
byte a byte, cap insuficiente, argumentos inválidos y ASan/UBSan.

## API pública (headers finales — `src/gui.h`)

- Vida: `GUI_Init(const GUIConfig*) → GUI_OK | GUI_ERR_ARG` (ya iniciado),
  `GUI_Shutdown()`.
- Jerarquía (solo setup, padres ANTES que hijos): `GUI_Define(const
  GUIDef*) → id≥0 | error`, `GUI_DefineAll(defs, n)`, `GUI_Id(nombre)`,
  `GUI_Name(id)`, `GUI_Parent(id)`, `GUI_Count()`, `GUI_Rect(id)`,
  `GUI_SetVisible(id, v)`, `GUI_Visible(id)`.
- Por frame: `GUI_Resolve(viewportW, viewportH)` (UNA pasada
  padres→hijos), `GUI_Pointer(x, y, pressed)`, `GUI_Tick(dt)` (tweens +
  hover/click), consultas por nombre: `GUI_Hover`, `GUI_Down`,
  `GUI_Clicked` (click SOLO este frame).
- 9-slice y atlas (pura aritmética de rects): `GUI_NineSlice(r, border,
  out[9]) → n | -1`, `GUI_AtlasRect(cols, rows, i)`.
- Texto con métrica inyectable: `GUI_SetFont(const GUIFont*)` (NULL =
  monospace por defecto), `GUI_MeasureText`, `GUI_WrapText(s, maxW,
  outLines, cap) → líneas` (por palabras, palabra que no cabe desborda
  ENTERA, espacios nunca abren línea).
- Easing y tweens: `GUI_Ease(e, t)` (6 curvas), `GUI_Tween(from, to,
  dur, e) → id`, `GUI_TweenValue`, `GUI_TweenDone`, `GUI_TweenKill`.
- Planos PS2: `GUI_PlaneTransform(index, t, outOffsetX, outOffsetY,
  outScaleX, outScaleY)`.
- Clips: `GUI_PushClip(r)` (intersecta), `GUI_PopClip()`, `GUI_ClipRect()`.
- Canvas 3D (UI sobre mundo): `GUI_Canvas3DProject`,
  `GUI_Canvas3DUnproject`.
- Localización: `GUI_LocAdd(locale, clave, texto)` (clave única por
  locale), `GUI_LocSet(locale)`, `GUI_Loc(clave)` (fallback: primer
  registro con la clave → la clave misma + miss contado),
  `GUI_LocMissing()`.
- Consulta: `GUI_GetError()`, `GUI_GetStats()` (widgets, tweens activos,
  entradas de loc, misses).
- Tipos: `GUIConfig{maxWidgets, maxTweens, maxClipDepth, maxLocEntries,
  locArenaKB}` (0 = defecto 256/64/16/256/16KB), `GUIDef` (nombre,
  parent, anclas 0..1 + offsets px, pivote), `GUIRect`, `GUIEase` (0..5),
  `GUIFont` (ancho por glifo, altura de línea, callback de ancho).

## Estructuras de datos

- Tabla fija de widgets (arena estática, `maxWidgets`): nombre copiado
  (clave única), parent (base 0, -1 raíz), anclas/offsets/pivote,
  rect resuelto, visible, flags de hover/down/clicked del frame.
- Tabla fija de tweens (`maxTweens`): lápidas — el id es el índice de
  declaración y NUNCA se reutiliza; from/to/dur/ease/avance/active.
- Pila de clips (`maxClipDepth`): intersección al apilar.
- Localización: tabla fija (`maxLocEntries`) + ARENA de cadenas
  (`locArenaKB`): locale+clave copiados (claves ≤ GUI_MAX_KEY=31),
  offset+len en arena. Sin malloc tras Init.

## Máquina de estados del frame

1. `GUI_Resolve(w, h)`: raíces contra el viewport, hijos contra el rect
   de su padre; una sola pasada en orden de declaración; errores de
   jerarquía imposibles por construcción (padre siempre declarado antes).
2. `GUI_Pointer(x, y, pressed)`: guarda el estado del puntero del frame.
3. `GUI_Tick(dt)`: avanza tweens por dt (done al llegar a `to` EXACTO),
   recalcula hover (visible + rect contiene punto), down, clicked (edge
   de este frame); la invisibilidad oculta la cadena (un padre invisible
   no recibe hover).
4. Consultas (`GUI_Hover/Down/Clicked/Rect/TweenValue`) solo LEEN.
5. `GUI_Shutdown()`: libera todo; el módulo rechaza uso posterior.

## Códigos de error

`GUI_OK=0`, `GUI_ERR_ARG` (argumento inválido, duplicado, padre
no-declarado, clip vacío al pop), `GUI_ERR_FULL` (presupuesto agotado:
widgets/tweens/clips/loc/arena), `GUI_ERR_NOT_FOUND` (id o clave
inexistente). El último error se consulta con `GUI_GetError()`.

## Límites

- Claves (widgets y loc): ≤ 31 chars (`GUI_MAX_KEY`).
- Presupuestos fijos en Init; el 257º widget / 65º tween / entrada de loc
  sin arena → `GUI_ERR_FULL` (estado honesto, no crecimiento).
- Un tween = una propiedad; sin loops ni encadenamiento (v1).
- Loc: locale EXACTO en `GUI_LocSet`; sin plurales ni dominios.

## Qué NO hace el módulo (fuera de alcance consciente)

- Sin dibujado (capa raylib), sin carga de TTF (fuente inyectable),
  sin flexbox/grid, sin scroll virtual, sin IME, sin hilos.
- Sin reloj del sistema: TODO avance pasa por `GUI_Tick(dt)`.

## Determinismo (contrato §4.2 verificado)

- Misma declaración + misma secuencia Pointer/Tick → mismos hover/click
  y mismo estado final BIT A BIT (golden byte a byte del fuzz: rects +
  visibilidad + valores/done de tweens, magic "GUG1").
- Los easings son funciones puras de `t` (sin estado oculto); el tween
  acumula avance con el dt del juego.

## Presupuesto (puerta 5, límite duro en el oráculo)

- Resolve de 256 widgets ≤ 0.05 ms; WrapText de 512 chars ≤ 0.02 ms
  (GT_Budget sobre el oráculo). La medición se re-publica en README con
  fecha tras la unidad F0.

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (35 checks, 8 secciones: layout, entrada, 9-slice/
  atlas, texto, easing/tweens, planos/clips/canvas 3D, localización,
  re-init limpio) MIGRADO a gtest 1:1 + costes como `GT_Budget`.
- Fuzz gtest 20k iteraciones LCG (semilla 0x6A4C47): Define (padre ya
  declarado), SetVisible, Tween, Tick binario (dt 1/64 y 1/128) con
  modelo exacto done/valor-final, LocAdd (claves únicas; saturación
  ERR_FULL como estado del modelo, no fallo) + LocSet + lectura exacta,
  Resolve con rects finitos. Golden byte a byte
  `../../../test/gui/golden/fuzz_estado_v1.bin`.
- ASan+UBSan (`make asan`); `make test` = oráculo + fuzz en un comando.
