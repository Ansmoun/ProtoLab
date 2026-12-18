# gdraw — primitivas de debug (F2 #8, catálogo §6.10)

Cola de debug draw del frame: líneas, AABBs, OBBs, esferas wireframe y
texto flotante, con canales instantáneo (muere al Begin siguiente) y
persistente (sobrevive hasta Clear), flag de profundidad como dato y
presupuesto de segmentos por frame con descarte contable. Núcleo C99 sin
raylib, pools fijos (~1 MB), cero malloc, determinista bit a bit. El
backend consume la lista congelada: dibuja, proyecta el texto y decide
depth-test/AA/grosor.

## Uso

```c
GDR_Init();
GDR_Linea(hud_a, hud_b, c, 1, GDR_PERSISTENTE);  /* estado vivo: fuera de frame */
GDR_Begin();                                     /* reproduce persistentes */
GDR_AABB(min, max, c, 0, GDR_INSTANTANEO);       /* 12 aristas */
GDR_Esfera(centro, r, c, 1, GDR_INSTANTANEO);    /* 48 segs (tabla fija) */
GDR_TextoFlotante(pos, "hola", c, 0, GDR_INSTANTANEO);
GDR_End();                                       /* congela el frame */
for (uint32_t i = 0; i < GDR_SegmentosCount(); ++i) GDR_SegmentoAt(i, &s);
GDR_Descartes();                                 /* primitivas fuera de presupuesto */
```

Coste por primitiva en segmentos: línea 1, AABB/OBB 12, esfera 48,
texto 0 (techo propio de 128). Presupuesto default 4096 segs
(`GDR_Presupuesto`), traducción honesta del 0.3 ms del catálogo.

## Verificación

- `make test`: oráculo gtest 191 checks (geometría exacta de las 12
  aristas AABB y OBB, 48 segs de esfera contra tabla, texto truncado a 63,
  presupuesto con descarte contable, persistencia con descarte por frame
  sin morir, orden registro-primero/envío-después, techos 8192/1024/128,
  ciclo I8) + fuzz 20k con modelo espejo (admisión por coste + pool
  persistente + conteos) + golden de traza SIN timings
  (tests/golden/gdraw_f0_trace.golden, SHA c2b26f26, 3 corridas idénticas
  e idéntico bajo ASan/UBSan).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores; el presupuesto del
  frame lleno es SOLO reporte bajo sanitizadores, precedente
  gsprite/gmesh).
- `make demo`: demo headless 21/21 fases EXIT 0.
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): frame completo
  4096 segs (Begin + 4096 líneas + End) ≤ 0.30 ms (el presupuesto del
  catálogo como TEST); Línea+Begin+End ≤ 0.01 ms. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.
