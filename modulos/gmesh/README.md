# gmesh — contenedor de mallas (F1 #4, catálogo §6.10)

Formatos de vértice declarativos (máscara P/N/UV/T/COLOR, stride y offsets
por función pura — Defold D27), index buffers 16/32 bits con techos
honestos, 3 LODs por mesh con selección por distancia determinista, y
carga glb (glTF 2.0 binario). Handles con generación (bgfx B1, absorbido
por representa3d AB). Núcleo C99 SIN raylib, cero malloc por operación,
determinista. La subida a GPU y el cache de draw son de otra unidad.

## Uso

```c
GMESH_Init();
GMESH_Desc d = { .attrs = GMESH_P3|GMESH_N3|GMESH_UV2, .vertexCount = 36,
                 .vertices = mis_verts, .indexType = GMESH_IDX16,
                 .indexCount = 36, .indices = mis_idx };
GMESH_MeshId id;
if (GMESH_Create(&d, &id) == GMESH_OK) { /* consultar, enlazar LODs */ }
GMESH_SetLOD(id, 0, lod1);
float dists[2] = {10.0f, 25.0f};
GMESH_SetLODDists(id, dists);
int lvl = GMESH_SelectLOD(id, 15.0f);
GMESH_MeshId glbs[8]; int n;
GMESH_LoadGLB("modelo.glb", glbs, &n);
```

## Verificación

- `make test`: oráculo gtest 156 checks (formato I1, generación I2, techos
  I3, pools I4, LODs I5, bounds I6, glb I7, determinismo I8) + fuzz GT_Fuzz
  20k con modelo espejo + golden de traza SIN timings
  (tests/golden/gmesh_f0_trace.golden).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores; Bounds bajo sanitizadores
  es SOLO reporte, precedente gsprite).
- `make demo`: demo headless 12 fases EXIT 0.
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): create 4096 verts +
  6144 idx ≤ 0.10 ms; SelectLOD ≤ 0.0005 ms; Bounds 4096 ≤ 0.05 ms;
  LoadGLBMem fixture ≤ 1.0 ms. Holgura ASan ×10 (documentada por check).
- Evidencia: tests/ultima_corrida.log.
