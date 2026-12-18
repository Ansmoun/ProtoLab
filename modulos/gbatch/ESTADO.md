# ESTADO — gbatch

## 2026-12-18 — unidad F1 #5 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (bgfx B2 clave material+secuencia,
  id Tech T3 culling por frame y buffers estáticos, counting-sort estable de
  gsprite, frustum de camera como dato; descarta occlusion/instancing/PVS/
  SortDepth) + DISENO.md (API, semántica exacta I1-I6, presupuestos).
- Puerta 3 (API+núcleo): gbatch.h + gbatch_core.c (radix LSD estable 64 bits
  sobre arrays planos, culling esfera-plano con borde inclusivo, lotes
  contiguos en local con techo honesto que preserva el frame congelado).
- Puerta 4 (verificación): tests/test_gbatch_f0.c 57 checks 0 fallos + fuzz
  20k modelo espejo + golden de traza (SHA 968a1918, 3 corridas idénticas,
  idéntico bajo ASan/UBSan).
- HALLAZGO del desarrollo: el frustum de prueba del oráculo tenía las
  normales hacia FUERA con d negativo (convención contraria a dot(n,p)+d>=0)
  → todo culle; fix: normales hacia dentro, d=+9, espejo del fuzz alineado.
- Puerta 5 (rendimiento): Push 4096 y End 4096 bajo límite nativo y ASan.
- Puertas 6-7: README/ESTADO + demo headless 10/10 fases EXIT 0 (make demo).
- Puerta 8: auditoría entre pares — ABIERTA.
