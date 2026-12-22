# Evaluación gui -> Nuklear (P-eval gui)

Adopción práctica de la regla del admin (2026-12-15): *si existe implementación
open-source madura de un módulo, se adopta y se adapta a la API*. Base adoptada:
**Nuklear** (MIT, vendido: `nuklear.h` + `nuklear_rawfb.h`, ver
`Readme-upstream.md`), con backend **rawfb** (rasterización software en un
buffer de memoria: sin X11, sin GL, sin GPU — el sandbox y el Celeron 847
mandan).

## Qué demuestra el demo (`../../../examples/gui/demo_nuklear.c`, oráculo numérico + BMP)

| # | Característica | Oráculo |
|---|----------------|---------|
| 1 | Ventana con título y bordes | rect positivo + framebuffer no uniforme |
| 1b | Render real de la UI | checksum del framebuffer != 0 |
| 2 | Texto/label | el checksum cambia al cambiar el texto |
| 3 | Botón + click sintético | `nk_button_label` devuelve true en el frame del press |
| 4 | Checkbox + click | toggle activado |
| 5 | Slider + drag (press+drag+up) | el valor sube de 0.25 |
| 6 | Progress bar (NK_STATIC) | valor vigente y renderizado en cada frame |
| 7 | Combo (dropdown) | índice vigente y renderizado |
| 8 | Edit + teclado sintético | el buffer queda `"Ada"` |
| 9 | Presupuesto por frame | ~80 µs/frame a 640x480 raster software (150x por debajo del frame de 16.6 ms) |

Resultado de la última corrida: **9/9 PASS** (evidencia visual:
`build/demo_nk_final.bmp`, se regenera con `make run`).

## Hallazgos de integración (medidos, no supuestos)

- **Disparo del botón**: por defecto dispara en `mouse_pressed` (frame del
  DOWN), no en el release. Existe `NK_BUTTON_TRIGGER_ON_RELEASE` si se quiere
  el otro comportamiento. El backend debe re-enviar el estado absoluto del
  botón cada frame (así lo hacen los backends oficiales).
- **`nk_widget_bounds` es un peek**: devuelve el rect del *siguiente* slot del
  layout, no el del último widget. Capturar ANTES de crear el widget.
- **Slider**: el drag sólo inicia si el click nace dentro del tirador visual
  (cursor 16px, padding 2 por defecto) y esta versión NO salta al punto del
  click. `clicked_pos` queda fijo donde nació el press.
- **Input**: `nk_input_begin/motion/button/end` con estado absoluto; los
  predicados (`is_mouse_pressed` = down && clicked) se evalúan igual que en
  los backends oficiales.
- El render se hace contra un framebuffer propio y `nk_rawfb_render` llama
  `nk_clear` por nosotros (obligatorio entre frames).

## Veredicto: ADOPTAR (gui)

Motivos contra el gui propio de ProtoLab: Nuklear trae widgets que faltan o
están verdes (edit con cursor/UTF-8, combo con popup, scrollbars, árboles,
tablas, gráficos), cero estado global oculto, render via draw-list compatible
con raylib (backend `nuklear_raylib` trivial con RLINES/RLQUADS) y con rawfb
para tests headless en CI sin GPU.

Plan de integración (siguiente unidad del laboratorio):
1. Envolver Nuklear en la API del módulo gui (`gui_begin/gui_end/gui_button...`)
   para no filtrar el vendor fuera del módulo.
2. Backend raylib para runtime + backend rawfb ya vendido para tests.
3. El gui propio queda congelado como referencia; el geditor (P-06) usará
   Nuklear desde el día 0 (inspector en vivo sobre gui + telemetry).
