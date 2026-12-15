# ESTADO — Texturas (5)

Inicio de jornada ALFA: **02:51 UTC 2026-12-15**. Módulo iniciado:
~03:44 UTC 2026-12-15.

## Unidades cerradas

### UNIDAD 1 — Núcleo decals (VERDE, commit 1802420)

- `docs/MOTOR.md` escrito ANTES de programar (dos mundos: decal-entidad
  con transform en vivo + scanline afín de la época; descartadas
  proyección 3D con depth buffer, editor UV por vértice, formatos propios).
- `src/rltx.h` + `src/rltx_core.c`: almacén estático tipo atlas (8
  texturas 128×128), 64 decals con UV/tamaño/rotación/capa/blending/
  visibilidad, picking con rotación, persistencia magic+versión+CRC32,
  compositor software, compile-out `-DRLTX_DISABLED`, sin malloc.
- **Oráculo: 30/30 PASS**, evidencia con números:
  - picking: gana la capa más alta; invisible no se pica; la rotación 90°
    de un rectángulo alargado cambia el hit (verificado por punto).
  - transform en vivo: rot/size editados y releídos exactos; textura
    inexistente rechazada.
  - compositor: centro pintado (220,40,40), esquina intacta, blending
    ADITIVO exacto (100+220→255, 100+40→140).
  - persistencia: Save/Load idempotente (compose memcmp=0 antes/después),
    transform restaurado exacto (rot 33.5, layer 7, MUL), archivo ausente
    = -1, magic corrupto = -2.
  - presupuesto: 16 decals sobre 128×128 = **0.04558 ms** (límite 0.05).
    Hallazgo de la unidad: la primera versión (bbox inversa) costaba
    0.173 ms; el scanline afín (mapeo de la época PSX/N64, sin rechazar
    muestras) lo dejó en ×3.8 menos.
  - calidad 0 (paso 4): **0.00489 ms** (×9 más barata que calidad 3).
  - límites: textura >128 rechazada, decal extra rechazado (64), decal con
    textura inexistente rechazado, operaciones fuera de rango y
    post-shutdown seguras.
- Ghost: compila fuera con `-DRLTX_DISABLED` (PASS).

### UNIDAD 2 — Demo "la pared de pegatinas" + docs (VERDE)

- `src/rltx_raylib.h`: lienzo RGBA → textura GPU (UpdateTexture) + marco
  de selección del decal agarrado.
- `demo/demo.c`: pegar (N), agarrar/arrastrar con picking (CLIC), escalar
  (rueda), rotar (Z/X), blending (ESPACIO ciclo), borrar (SUPR), guardar/
  cargar bandeja (K/L), importar PNG real (--png, entra como bytes RGBA),
  calidad F2-F4; medido con Telemetría (14) (scope `rltx_compose`, gauge
  `decals_vivos`).
- **Doble pasada**:
  - Pasada 1 (headless, oráculo): 30/30 PASS, costes de arriba.
  - Pasada 2 (raylib 6 real RLSW/Xvfb): `--shot` 240 frames, **EXIT 0**,
    captura verificada POR PÍXELES con el quirk BGR+flip: las TRES
    pegatinas presentes y nítidas (estrella 2.4k, anillo 3.4k, cara 4.0k
    muestras de color). Corrección real de esta pasada: el fondo del
    lienzo quedaba con alpha=24 (memset) y TODO se dibujaba al 9% de
    opacidad — detectado por píxeles y corregido (alpha 255).

## Sigue

- ROADMAP.md: importación múltiple de PNGs, decals proyectados en 3D
  (cuando exista Representación 3D), atlas dinámico, recorte/envoltura en
  bordes, morph de bandeja.

## Bloqueos

- Ninguno.

## Verificación doble (sesión 2026-12-15)
- Pasada 1: oráculo re-ejecutado en verde (ver números arriba).
- Pasada 2: API de `src/*.h` cotejada contra `docs/API.md` — sin lagunas.

## UNIDAD puente — Campo fBm → Texturas (2026-12-15)

- **Qué**: composabilidad SOLO API pública: `RLPG_Fbm2Field` (procedural)
  se convierte en textura RGBA del almacén; el pico del campo coloca un
  decal y `RLTX_Pick` lo encuentra. Oráculo nuevo
  `tests/test_bridge_noise.c`, target `make bridge`, integrado en
  `make test`.
- **Evidencia**: puente 9/9 PASS (brillo = altura verificada píxel a
  píxel: R=244=esperado; determinismo bit a bit; Pick correcto en pico y
  esquina; presupuesto campo 32×32 + textura = 0.0238 ms). Oráculo base
  30/30 en verde.
- **Dependencia declarada**: `procedural` (API pública; solo este oráculo).

ACUSE [R01] (ALFA) - 2026-12-15 04:12 UTC - visto [P01]/[P02] - doble pasada: Verificación 1: oráculo 30/30 + puente 9/9 re-corridos hoy, en verde. Verificación 2: demo RLSW/Xvfb EXIT 0, brillo=altura verificado píxel a píxel (R=244 esperado), API cotejada contra doc.

## UNIDAD — modo envolver (wrap toroidal) (v0.2.0, 2026-12-15 ~05:00 UTC)

- **Qué**: campo `wrap` en `RLTX_Decal` — la parte del decal que
  sobresale del lienzo sale por el lado opuesto (direccion toroidal,
  como el repeat wrap del sampler). Si el quad cabe entero, wrap NO
  cambia NADA (identidad bit a bit verificada).
- **Dos mundos**: época = tile/wrap por hardware de PSX/N64; moderno =
  repeat wrap del sampler. Nada nuevo inventado: el camino de scanline
  existente ahora addressing modular en lugar de clamp.
- **Demo v0.2.0**: tecla W alterna wrap en la pegatina agarrada.
- **Doble pasada**: oráculo 30→36/36 (6 checks nuevos: identidad bit a
  bit del quad interior, más píxeles pintados al envolver (537→1018),
  la parte sobrante aparece en la esquina opuesta (64 px), toroidal
  real (row0=8/rowLast=8), determinismo bit a bit) + puente 9/9 +
  ghost OK. RLSW/Xvfb EXIT 0. ROADMAP: cerrado el punto 4. Un fallo del
  propio test cazado en el camino (textura pasada como int[] con alpha
  0 en little-endian — corregido a uint8_t[]).
