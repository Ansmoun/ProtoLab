# CREDITS — gtest

Cero código externo: implementación propia C99 para ProtoLab.

Conceptos (no código) adoptados con atribución:
- Handmade Hero (Casey Muratori) — determinismo por semilla y comparación
  de runs bit-exacta (ficha bravo-H2-replay-determinismo del cuartel;
  spec pública del curso, sin código).
- bgfx — las estadísticas/verificación como producto de primera clase
  (presupuesto = test, no comentario).
- Godot Engine (MIT) — concepto de contadores de expectativas exactas.

Práctica de la casa: protocolo de verificación cruzada ALFA/BRAVO
(re-oráculo + ASan + golden regenerado + cmp), unificado aquí.
