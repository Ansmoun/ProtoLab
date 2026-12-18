# ESTADO — gmesh

## 2026-12-18 — unidad F1 #4 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (Defold D27 streams, Filament F1
  atributos requeridos, bgfx B1 handles con generaciones; Irrlicht mesh sin
  ficha cuartel — anotado) + DISENO.md (API, invariantes I1-I8, presupuestos).
- Puerta 3 (API+núcleo): gmesh.h (13 símbolos) + gmesh_core.c (pools fijos
  ~5 MB estáticos, handles {idx,gen}, LODs acíclicos, parser JSON/glTF propio
  con skip recursivo acotado a profundidad 64; glb: magic/versión/chunks,
  accessors POSITION obligatorio + NORMAL/TEXCOORD_0/TANGENT/COLOR_0/indices,
  rollback completo en error).
- Puerta 4 (verificación): tests/test_gmesh_f0.c 156 checks 0 fallos
  (doble carga glb bit a bit, ciclos LOD rechazados, handles fantasma,
  70000 verts = TECHO) + fuzz 20k modelo espejo + golden de traza
  tests/golden/gmesh_f0_trace.golden (3 corridas SHA idéntico, idéntico bajo
  ASan/UBSan).
- HALLAZGOS del propio desarrollo (cazados por el oráculo/ASan):
  1. jskip del parser se comía arrays anidados como "átomos" (el ':' bifurcaba
     el scan) → hang; fix: ramas separadas para objeto (clave ':' valor) y
     array, con profundidad acotada.
  2. jobj_get/jarr_at mutaban su entrada: los accesores se consumían en la
     primera lectura; fix: búsquedas const que parten del inicio (orden de
     claves libre).
  3. llena_verts del oráculo desbordaba su buffer de 4 KB con los 4096 vértices
     del presupuesto (global-buffer-overflow de ASan); fix: destino parametrizado.
- Puerta 5 (rendimiento): presupuestos GT_Budget verificados nativo y bajo
  ASan (Bounds SOLO reporte bajo sanitizadores — varianza ~0.5-17 ms medida,
  precedente gsprite).
- Puertas 6-7 (docs + demo): README, ESTADO, esta unidad; demo headless
  12/12 fases EXIT 0 (make demo).
- Puerta 8: auditoría entre pares — ABIERTA.
