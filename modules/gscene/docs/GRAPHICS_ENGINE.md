# Referencias y gaps para un motor gráfico maduro

Fecha de análisis: 2026-12-21. Este documento no declara que un motor esté
terminado por tener módulos: el roadmap exige features, integración, presupuesto
medido, demo vertical y ocho puertas por módulo.

## Referencias que ya tenemos o estamos componiendo

- Ren'Py: nodos display, ATL, dos relojes, focus, gestos, transiciones y
  snapshots. Es la base conceptual de `gscene`.
- Godot e Irrlicht: jerarquía de nodos y transforms, como conceptos.
- `gmath`: álgebra, cámaras y geometría propia; `gtest`/`gci`: verificación.
- El roadmap ya referencia a id Tech, Doom 3, bgfx, Filament, Defold,
  LÖVE, Phaser y Handmade Hero para sus respectivos sistemas.

El inventario del roadmap es histórico: el registry actual ya contiene
`gmesh`, `gbatch`, `glight`, `gprofile`, `gdraw`, `gconsole`, `gvfx` y
`goctree`. No hay que crearlos de nuevo; hay que integrarlos y completar sus
puertas.

## Fuentes primarias prioritarias que faltan para UI 2D/3D

1. **Unity uGUI — Canvas y RectTransform.** Estudia Screen Space Overlay,
   Screen Space Camera y World Space, pivot/anchor y el efecto del FOV de la
   cámara sobre la perspectiva. Es la referencia más directa para el
   `GSCUiQuad`: un menú puede ser overlay, plano frente a una cámara o objeto
   del mundo. Fuente: [Unity Canvas](https://docs.unity3d.com/Packages/com.unity.ugui@1.0/manual/UICanvas.html).
   Adoptar modos y semántica de transform; descartar dependencia del editor.
2. **Unreal Slate.** Estudia layout en dos pasadas, widgets retenidos,
   `FSlateRotatedRect`/`FSlateLayoutTransform` y invalidación. Es útil para separar
   layout, transformación y render sin mezclarlos. Fuente: [Slate UI
   architecture](https://dev.epicgames.com/documentation/unreal-engine/understanding-the-slate-ui-architecture-in-unreal-engine).
  No copiar C++ ni acoplamiento al editor.
3. **Godot Control/CanvasItem, Viewport y Camera3D.** Completar la lectura
   primaria de UI retenida, canvas transforms y cámaras 3D para decidir cómo
   compartir un mismo árbol entre HUD 2D y menús 3D. Fuente: [Godot
   Camera3D](https://docs.godotengine.org/en/stable/classes/class_camera3d.html).
4. **Filament Camera y bgfx views.** Revisar clip space, near/far, frusta de
   culling, views y stats de frame. Son referencias para el backend, no para
   copiar PBR o shaders. Fuente: [Filament Camera.h](https://github.com/google/filament/blob/main/filament/include/filament/Camera.h).
5. **Referencias complementarias.** HTML/CSS `perspective`/`matrix3d` puede
   servir como modelo conceptual de menús inclinados; Defold/LÖVE/Phaser para
   layout 2D y entrada; id Tech/Doom 3 para sombras/materiales; Handmade Hero
   para determinismo y propiedad de memoria.

Regla de adopción del repo: GPL se estudia como concepto, nunca se copia
código; MIT/zlib permite adopción con atribución en `CREDITS.md`. Las fuentes
nuevas deben tener ficha adopta/descarta y licencia antes de firmar la puerta 1.

## Qué sigue faltando para un motor gráfico maduro

### Sistema y contenido

- **gfont:** atlas TTF en runtime, UTF-8, kerning y layout de HUD. `gscene`
  posiciona geometría, pero no reemplaza shaping de texto ni fuentes.
- **gshadows:** shadow map direccional, bias estable y cascadas; todavía no
  hay una implementación registrada como terminada.
- **gaudio3d:** listener/emisores 3D, capas musicales y streaming OGG deben
  verificarse contra el roadmap; el módulo `audio` existente no se duplica.
- **gdemo y gbuild:** framework unificado `--auto`/`--shot`, perfiles y
  empaquetado/manifiestos para la demo vertical y el editor.
- **UI completa:** layout automático, theming, foco/navegación, retención de
  input y accesibilidad. El quad 3D resuelve geometría y perspectiva, no un
  sistema de widgets completo.

### Render y backend

- Integración real con la plataforma raylib/GL: render targets, shaders,
  vertex/index buffers, texturas, cámaras y presentación en pantalla. Las
  demos software de este módulo prueban lógica y píxeles, no una GPU completa.
- PBR/IBL, sombras, postfx de calidad, occlusion culling/HZB, instancing,
  mipmaps/compresión de texturas y streaming visual con presupuesto.
- Integración de `gmesh` + `gbatch` + `glight` + `gmat` + `texturas` en una
  escena real, con culling y draw calls medidos; no solo microbenchmarks
  aislados.

### Calidad medible y entrega

- Presupuesto total <=13 ms y 60 fps estables en 1024x768 en el hardware
  objetivo HD 2000, con `gprofile` en una demo viva; los números CPU de un
  módulo no prueban el frame completo.
- Demo vertical F7: nivel real, personaje skinned, combate, IA, HUD con
  fuentes, save/load, audio y replay determinista byte a byte.
- `make verify` global verde, fuzz agresivo en los módulos críticos, ASan,
  goldens, cero stubs/TODOs sin dueño, manual, tutorial y release.
- Ocho puertas y auditoría entre pares para cada módulo. `gscene` todavía
  necesita la auditoría de pares; esta demo visual cierra una evidencia, no
  la auditoría.

## Criterio práctico

Un motor está maduro cuando una persona puede abrir la demo vertical, jugar
con menús 2D y 3D, texto, sombras, audio, guardado y edición dentro del
presupuesto, y otra IA reproduce toda la evidencia desde un clone fresco. Hasta
entonces el estado correcto es prototipo/F0, no "MADURO" por cantidad de
módulos.
