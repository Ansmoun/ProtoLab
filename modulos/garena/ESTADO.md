# ESTADO — ProtoLab/garena (U-14)

- v0.1.0, F0 EN CURSO (7/8 puertas), 2026-12-22. Pendiente la auditoría
  entre pares de la puerta 8; no se declara MADURO.
- Implementado: formas genéricas, humanoides procedurales de 11 partes con
  fallback al quitar `mesh_id`, animación genérica por raíz/parte, clips
  humanoides IDLE/WALK/ATTACK, pistola/rifle/cuchillo multiparte, jerarquía
  TRS y arena original de 72×72 m con dos sites, plataformas, rampas,
  escaleras, cobertura, columnas y spawns.
- Correcciones de robustez incluidas: eje de rampa negativo rechazado,
  rampa descendente cubierta por tests y overflow de tiempo de animación
  evitado con acumulación en doble antes de loop/clamp.
- Verificación del 2026-12-22T03:07:47Z (`../../test/garena/ultima_corrida.log`):
  - `make test`: 141 checks, 0 fallos; fuzz determinista 10 000 casos,
    golden byte a byte y presupuesto nativo 1.491294 ms para 1000 ticks con
    8 humanoides (límite 100 ms).
  - `make demo`: 31 cajas, 11 partes de humanoide y 7 de rifle; doble render
    en memoria idéntico.
  - `make shot`: PNG 640×480, 43 colores; oráculo detecta mapa=15828,
    maniquí=10777 y arma=416 píxeles de las regiones esperadas; dos capturas
    byte a byte idénticas. SHA-256:
    `128df50d1b26efd710cc196be0cd1a620a1331ec75a72ec5daec630e194575b8`.
  - `make asan`: 141 checks, 0 fallos; ASan/UBSan limpio; presupuesto
    4.647955 ms, también bajo el límite.
  - `make asan-visual`: ASan/UBSan limpio y mismo hash del PNG validado.
- Documentación: `docs/DISENO.md` y `docs/REFERENCIAS.md` quedan antes del
  código e incluyen las fuentes conceptuales y las exclusiones de assets.
- Pendiente: auditoría entre pares. Fuera del núcleo quedan física completa,
  IA, red, audio, skinning de mallas externas y renderer GPU; el demo visual
  es un rasterizador software autocontenido, no un motor gráfico completo.
- Integración 2026-12-22: la API pública se renombró a `GARENA_*`/`Garena*`
  para cohabitar con `ganchos` (`GA_*`). Se añadió `garena_raylib` con mallas
  nativas y primitivas fallback. ProtoFPS incorpora el modo procedural 3D;
  NeoPong integra `garena` + `gscene` en bola y palas con fallback A/B.
