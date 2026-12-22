# ROADMAP — Post-proceso (módulo 18): de v0.1 a motor completo

Restricción maestra: decisión de la cadena ≤ 0.01 ms en CPU (medido:
0.000022 ms, ~450× de margen). Los PESOS de coste por efecto son declarados
y se verifican con GPU real en Fase 3 (son el orden de degradación, no ms
reales hasta entonces).

## FASE 1 — Núcleo de decisión (v0.1.0) — COMPLETA

- Efectos como datos, orden canónico, presupuesto con degradación
  automática, presets de calidad, compile-out.
- Aceptación (cumplida): 18/18 checks exactos; coste medido.

## FASE 2 — Capa fina raylib y demo (v0.2.0) — COMPLETA

- 5 shaders GLSL propios con uniforme de intensidad (cuantizar, dither
  Bayer 4x4, paleta 4-bit, scanline, viñeta) + RT ping-pong; demo "la
  cantina" con toggles en vivo y degradación visible; se mide con
  Telemetría (14) por API.
- Aceptación (cumplida en sandbox): compila sin warnings, corre, captura
  contra stub con RT/shaders.

## FASE 3 — Verificación visual y de pesos con GPU real (v1.0.0) — PENDIENTE

En el laboratorio: capturas del demo por efecto (el dither debe matar las
bandas de la cuantización: comprobación por píxel como los goldens de
rlight), medición de los pesos reales por pase a 1080p, sellado del
contraste presupuesto vs. fps en la máquina humilde. Sin GPU aquí.

## FASE 4 — Extensiones tras v1.0 (solo si un módulo las consume)

- Curvatura CRT por malla (distorsión geométrica real).
- Motion blur por acumulación (necesita historia de frames + presupuesto).
- Bloom para luces (colaboraría con rlight por API: su bloom CPU ya existe;
  decidir qué mitad vive en cada módulo).
- Temas de paleta intercambiables en caliente (el camino de Lane: 14 temas).
