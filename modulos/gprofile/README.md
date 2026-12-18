# gprofile — zonas jerárquicas de perfil (F2 #7, catálogo §6.10)

Perfilador de zonas jerárquicas con reloj INYECTABLE (determinismo de la
casa: la lógica verificada jamás lee el reloj real), self-time exacto,
top-10 determinista y reporte textual reproducible. Interning estable por
primera aparición (índices válidos entre frames), pila fija de 16 niveles,
pools fijos, cero malloc. No duplica telemetry/rlt: la jerarquía y el
tiempo propio son la dimensión nueva. Núcleo C99 sin raylib.

## Uso

```c
GPA_SetReloj(mi_reloj_ms, ud);   /* obligatorio: sin reloj → GPA_ERR_RELOJ */
GPA_FrameBegin();
GPA_ZonaBegin("Fisica", 0.5);    /* nombre + presupuesto ms (0 = sin) */
...
GPA_ZonaEnd();                   /* cierra la zona de la cima */
GPA_FrameEnd();                  /* congela el snapshot del frame */

GPA_ZonaStat s;
GPA_ZonaAt(0, &s);               /* por índice internado */
GPA_Top10(top, &n);              /* self desc, empate nombre asc */
GPA_Reporte(buf, cap, &usados);  /* textual determinista */
```

Semántica: `totalMs` = tiempo de muro NO cubierto por un ancestro del
mismo nombre (la recursión no duplica); `selfMs` = total − suma de spans
de hijos directos. Presupuesto: capturado en el primer Begin de la zona,
`exceso` marcado en el snapshot.

## Verificación

- `make test`: oráculo gtest 40 checks (reloj inyectable R1, anidación R2,
  self-time exacto R3 con recursión R{R}, interning R4, frames R5, top-10
  R6, reporte R7, techos honestos) + fuzz 20k con modelo espejo (pila +
  acumulación, tics monótonos) + golden de reporte SIN timings reales
  (tests/golden/gprofile_f0_reporte.txt, SHA e01d9811…, 3 corridas
  idénticas e idéntico bajo ASan/UBSan).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores).
- `make demo`: demo headless 26/26 fases EXIT 0 (reloj falso programable).
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): par Begin+End
  ≤ 0.002 ms por zona. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.
