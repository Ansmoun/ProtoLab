# vendor/sokol — Headers de sokol para grender3d

Fuente: https://github.com/floooh/sokol
Commit: `f04fb5f3236fe872972def3dd802ffb809486a01` (master, 2026-12-23)
Licencia: zlib (ver LICENSE)

## Headers activos

| Header | Uso en grender3d |
|--------|------------------|
| `sokol_gfx.h` | **ACTIVO** — API de render (wrapper principal del módulo) |
| `sokol_glue.h` | Reservado — integración gfx+app (no usado aún, sin sokol_app) |
| `sokol_log.h` | **ACTIVO** — logging (incluido por sokol_gfx) |

## Headers descartados

| Header | Ubicación | Razón |
|--------|-----------|-------|
| `sokol_app.h` | `unused/` | **Modelo callback incompatible con la API de grender3d.** sokol_app usa `sapp_run()` con callbacks (`init_cb`/`frame_cb`) que toman control del loop. grender3d expone API poll-based (`begin_frame`/`end_frame`/`should_quit`) para integración con el loop principal del motor. Se usa X11/GLX raw para ventana+contexto en su lugar. |

## Cuándo reconsiderar sokol_app

Si en el futuro se migra la API de grender3d a modelo **callback-based**
(para simplificar demos o integrarse con el event loop de sokol_app),
remover `unused/sokol_app.h` y actualizar el wrapper. No recomendado para
el FPS integrador: el motor necesita control total del loop de juego.

## Headers no vendorizados (fuera de scope)

sokol_audio, sokol_time, sokol_fetch, sokol_args, sokol_imgui, etc. — no
necesarios para grender3d en esta fase.
