# gtest — REFERENCIAS (puerta 1)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código existente del repo.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gtest |
|---|---|---|
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto: misma entrada → misma salida; RNG sembrado como kernel de determinismo | El fuzz harness es **determinista por semilla** (LCG propio, sin rand()): misma semilla → misma batería de casos → mismos fallos. El comparador de runs usa hash FNV-1a 64 sobre el estado serializado, nunca punteros ni tiempo de pared en la lógica de verificación. |
| `verificacion/*` (práctica de la casa: ALFA/BRAVO verificando B24-B31) | la verificación entre pares de la casa re-corre oráculos, ASan, goldens regenerados y `cmp` byte a byte | La puerta 8 exige reproducibilidad: gtest emite **reporte unificado de texto plano** (una línea por grupo, contadores exactos) pensado para ser pegado en `ultima_corrida.log` y verificado por un par con `diff`. Goldens: modo regeneración explícito (`GT_UPDATE_GOLDEN=1`) + `cmp` de archivos. |
| `bgfx` (stats de frame) | estadísticas de frame como producto de primera clase | El reporte incluye **presupuestos medidos con límite duro**: `GT_Budget()` compara medido vs límite y falla el oráculo si se pasa — el presupuesto es un test, no un comentario. |
| `godot` (G1 pipeline; clon shallow MIT) | tests unitarios de servers con contadores y expectativas exactas | Checks **exactos** (enteros/bytes/UClocks) como norma; `GT_CheckNear` solo para float con eps explícito, nunca como excusa para no calcular el valor esperado. |
| `filament` (docs como producto) | documentación de referencia como entregable | README con ejemplo que compila + este REFERENCIAS.md + DISENO.md (puertas 1, 2 y 6). |

## Práctica existente del repo que gtest unifica

Cada módulo hoy inventa su oráculo: patrones repetidos detectados en
`gtime` (INICIO/OK + contador de fases), `gpack` (checks contados +
golden de tamaños/FNV), `gsave` (fuzz con semilla + golden de hash),
`gtiles` (golden binario regenerado + `cmp`). gtest provee UNA API para
los cuatro: checks, goldens, fuzz y presupuesto, con reporte idéntico.

## Qué se descarta y por qué

- **Dependencias externas** (Unity, Criterion, Check): el contrato de
  casa es C99 sin dependencias nuevas sin justificación; un framework
  de ~700 líneas las justifica menos que ninguna.
- **Assertions con `exit()`** (estilo assert() clásico): el roadmap
  §4.2.7 prohíbe exit() en release; un check fallido CONTABILIZA y el
  proceso decide al final (`GT_ExitCode`).
- **Test discovery mágico / registro global estático**: orden de
  constructores no es portable ni determinista entre plataformas; los
  grupos se registran explícitamente en el orden que el autor escribe.
- **Comparaciones con tolerancia por defecto**: oculta bugs de
  determinismo; la tolerancia es siempre explícita.

## Licencias

Cero código externo: todo el módulo es implementación propia C99.
Conceptos (no código) de Handmade Hero (espec pública del curso),
bgfx (stats como producto) y Godot (MIT, solo concepto de contadores).
