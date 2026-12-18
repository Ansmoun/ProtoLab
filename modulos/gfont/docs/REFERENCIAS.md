# gfont — REFERENCIAS (puertas 1-2, unidad U-13, catálogo §6.10 F3 #13)

Mínimo del catálogo: atlas TTF en runtime, texto dinámico UTF-8 básico y
kerning por par. Techo declarado: shaping avanzado no requerido.
Referencias principales del catálogo: raylib `rtext` y Defold (fonts).
No existe una ficha de fuentes en `rescate/fichas/`; se usaron las fichas
de texto, loop, assets y render más cercanas y se anota ese límite.

## raylib 6 `rtext` + `stb_truetype` (referencia principal)

Clone shallow `raysan5/raylib`, commit `2b48faf` (2026-12-18), licencia
zlib en `LICENSE`; `src/external/stb_truetype.h` v1.28 es de dominio
público y conserva su aviso de seguridad en la cabecera.

Lectura dirigida de `src/rtext.c`:

- `LoadFontData` (616-812): `stbtt_InitFont`, `stbtt_ScaleForPixelHeight`,
  `stbtt_GetFontVMetrics`, `stbtt_FindGlyphIndex`, bitmap por codepoint y
  `stbtt_GetCodepointHMetrics`. Solo guarda codepoints presentes y deja
  espacio para espacios sin bitmap.
- `GenImageFontAtlas` (812+): empaqueta los bitmaps en una imagen alpha.
- `DrawTextEx` (1231-1270): itera con `GetCodepointNext`, salta línea con
  `\n` y avanza por `advanceX + spacing`.
- `MeasureTextEx` (1364-1420): mide por codepoints, acumula el ancho de
  la línea más larga y suma una línea por cada `\n`.
- `GetCodepoint`/`GetCodepointNext` (2490-2635): UTF-8 con rechazo de
  secuencias inválidas y codepoint de sustitución `?`.

Adoptado: `stb_truetype` como base vendored (dominio público) para parseo,
métricas y rasterizado; escala por altura de píxel; atlas alpha;
advance + spacing; `\n`; UTF-8 estricto con sustitución visible.

Descartado: la dependencia GPU/raylib, la fuente global implícita,
`textLineSpacing` global y la duplicación de bitmaps para codepoints
ausentes. gfont crea un contexto explícito y prefiltra codepoints para
usar una sola entrada `.notdef`.

Advertencia heredada: el propio stb declara que no hace range checking
completo sobre fuentes hostiles. gfont valida el directorio de tablas,
loca/glyf, cmap y hmtx antes de llamarlo; las fuentes deben ser de
confianza. No se exposes como parser de fonts no confiables.

## Fichas del cuartel (los 11 motores de roadmap §2.1)

- **Godot G33 `bravo-G33-translation.md`**: texto como dato con fallback
  en cadena y salida decorada. Adopta fallback visible para codepoint
  ausente (`.notdef`/`?`), no cadena vacía. Descarta tablas de locale y
  pseudolocalización: pertenece a gloc.
- **Defold D8 `bravo-D8-engine-loop.md`**: orden de fases explícito y
  recursos actualizados antes que scripts. Adopta construcción del atlas
  en `GF_Create`, fuera del path de frame; una recarga es un Create/Destroy
  nuevo. Descarta el loop monolítico y su licencia: solo concepto.
- **LÖVE L1 `bravo-L1-callbacks-loop.md`**: API amable y error handler
  capaz de dibujar con el propio motor. Adopta API C plana y errores como
  valores. Descarta Lua, boot y SDL/PhysFS.
- **Phaser PH2 `bravo-PH2-loader.md`**: fuente en memoria como estado
  válido y creación atómica del recurso. Adopta `GF_Create` desde bytes en
  memoria y atlas publicado solo si toda la tanda se empaquetó. Descarta
  XHR/DOM y cola asíncrona.
- **Handmade Hero H2 `bravo-H2-replay-determinismo.md`**: estado inicial
  + input = sesión bit-exacta; cero azar/reloj oculto. Adopta goldens del
  atlas y del layout, y fuzz con modelo espejo. Solo concepto, sin código.
- **id Tech 4 T7 `alfa-T7-frame-memory.md`**: memoria temporal de frame y
  highwater. Adopta cero malloc en layout/draw y buffers persistentes
  creados en Create. GPL: solo concepto, cero transcripción.
- **Doom 3 D1 `alfa-D1-render-materiales.md`**: clases de sort con GUI
  antes que el mundo y estado por material. Adopta la regla de integración:
  el HUD/texto se consume como pasada GUI al final. Descarta el renderer
  GPL y sus colas.
- **Xash3D X17 `bravo-X17-console.md`**: buffer de texto con saneo y
  cambios diferidos. Adopta validación UTF-8 sin leer más allá del NUL y
  sustitución determinista de bytes inválidos. GPL: solo concepto; no se
  copia consola/cvar.
- **Irrlicht I2 `alfa-I2-materiales-fixed-function.md`**: estado plano y
  serializable por superficie. Adopta métricas y rects de atlas como datos
  C planos, sin estado de renderer oculto. Descarta drivers fixed-function.
- **bgfx B2 `alfa-B2-views-orden-frame.md`**: orden determinista por
  secuencia y estado declarado. Adopta orden de glifos = orden de entrada,
  sin iteración por hash. Descarta backends y multi-hilo.
- **Filament F1 `alfa-F1-docs-materiales.md`**: documentación como
  producto y datos declarativos con límites. Adopta README con ejemplo que
  compila, presupuesto medido y límites honestos. Descarta PBR y matc.

Defold (fonts) no tiene ficha específica en el cuartel; D8 es la referencia
de loop usada. No se afirma lectura de código Defold de fuentes.

## Qué descartamos y por qué

- Shaping completo, RTL, ligaduras, fallback de fuentes y GPOS complejo:
  fuera del mínimo; el techo queda para una unidad posterior.
- Render GPU, texturas raylib y ventanas: gfont entrega atlas alpha y
  placements; el backend los consume.
- Malloc en layout/draw: el atlas se construye en Create; el frame solo
  itera, hace binary search y blend.
- Confiar ciegamente en TTF hostiles: la validación estructural reduce el
  riesgo, pero el contrato exige fuentes de confianza.
