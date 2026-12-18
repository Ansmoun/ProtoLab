# gbatch — loteo por material (F1 #5, catálogo §6.10)

Batching por material con frustum culling (esferas) y orden estable.
Clave de orden material-arriba + secuencia-abajo (bgfx B2: SortProgram +
SortSequence), radix LSD estable de 64 bits, lotes monótonos sin huecos,
counting/estabilidad con contrato verificado (precedente gsprite). El
frustum llega hecho (camera F0 produce los 6 planos). Núcleo C99 sin
raylib, cero malloc, determinista bit a bit. Occlusion culling e
instancing: notas para otra unidad.

## Uso

```c
GBA_Plano fr[6];               /* de RLC_Frustum o propios */
GBA_Begin();
GBA_Item it = { .x=0,.y=0,.z=0,.r=1.0f, .material=5, .secuencia=0, .usuario=mesh };
GBA_Push(&it);                 /* por elemento del frame */
GBA_End(fr);                   /* culle + ordena + consolida lotes */
for (uint32_t i = 0; i < GBA_LoteCount(); ++i) { GBA_LoteAt(i, &l); ... }
GBA_VisibleAt(i, &it);         /* orden final */
```

r < 0 = elemento omnipresente (jamás culle). secuencia 0 = auto (orden de
Push). Consultas válidas tras End hasta el próximo Begin.

## Verificación

- `make test`: oráculo gtest 57 checks (culling I1 con borde inclusivo,
  lotes I2, estabilidad I3, ciclo I6, techos I5) + fuzz 20k con modelo
  espejo (culling directo + inserción estable por clave 64 bits) + golden
  de traza SIN timings (tests/golden/gbatch_f0_trace.golden).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores).
- `make demo`: demo headless 10/10 fases EXIT 0.
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): Push 4096 ≤ 0.05 ms;
  End 4096 (cull + radix + lotes) ≤ 0.30 ms. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.
