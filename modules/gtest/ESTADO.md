# ESTADO — ProtoLab/gtest (módulo 35, F0 #2 framework de verificación)

## v0.1.0 — BETA (2026-12-17): creación del módulo con las 8 puertas

- Puerta 1 (REFERENCIAS): docs/REFERENCIAS.md — fichas handmade-hero H2
  (replay determinista), verificación cruzada de la casa, bgfx (stats),
  godot (contadores exactos), filament (docs como producto) + práctica
  existente (gtime/gpack/gsave/gtiles) unificada. Cero código externo.
- Puerta 2 (DISEÑO): docs/DISENO.md — API completa, protocolos
  golden/fuzz/presupuesto, límites y qué NO hace; commiteado ANTES del
  código.
- Puerta 3 (SISTEMA): features mínimas de la ficha §6.10 #2 — CHECK_*
  (U64/I64/F64/Bytes/genérico), goldens binarios y de texto con modo de
  regeneración, fuzz harness determinista (LCG32, mínimo 10k vigilado),
  presupuesto con límite duro, hashes FNV-1a para comparación de runs,
  reporte unificado + exit code. Techo de la ficha: comparación de runs
  (hecha: F6 replay determinista) y presupuesto con límite duro (hecho:
  F5).
- Puerta 4 (VERIFICACIÓN): oráculo 7/7 con números exactos (inyección de
  fallos contada: 5 pasan/6 fallan exactos), goldens commiteados
  (buffer_v1.bin 256 B + reporte_v1.txt), fuzz 50k con invariantes
  exactas de FIFO, ASan+UBSan limpio, test de regresión del bug
  corregido ("dirección de puntero en el reporte" → make determinista:
  dos corridas byte a byte).
- Puerta 5 (RENDIMIENTO): 100 checks = 0.0001 ms (medido 2026-12-17,
  200 muestras; límite duro 1.0 ms en F5).
- Puerta 6 (DOCUMENTACIÓN): README con ejemplo que compila + CREDITS.md.
- Puerta 7 (DEMO+EVIDENCIA): ../../examples/gtest/demo_visual.c — tablero en vivo donde
  cada fila EJECUTA su batería real (5 PASS, 2 FALLO inyectados a
  propósito); captura determinista byte a byte (dos corridas), oráculo
  de píxeles PIXEL_ORACLE_OK (anti-negra validada: 9 fallos), log en
  ../../test/gtest/ultima_corrida.log.
- Puerta 8 (AUDITORÍA ENTRE PARES): PENDIENTE — módulo abierto a
  auditoría; el par reproduce test+asan+glshot y verifica puertas 1-3.

**Bugs cazados por el propio oráculo en desarrollo**:
1. Suma de la FIFO en u32 (overflow mod 2^32) contra acumulador u64 en
   el fuzz: detectado por el invariante de suma; fix a u64 + verificación
   del estado final por invariante independiente.
2. Dirección de puntero impresa en el fallo de CheckBytes NULL → salida
   no determinista entre corridas: fix (sin %p) + regresión
   `make determinista` (cmp de dos corridas).
3. Demo no determinista por fps en HUD y ms medidos en pantalla: fix
   (fps fuera del HUD, medición solo en stdout/oráculo) → captura byte a
   byte.
