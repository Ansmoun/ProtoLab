# ESTADO — gprofile

## 2026-12-18 — unidad F2 #7 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (bgfx stats como referencia de
  perfil visible, Filament presupuestos por zona, telemetry/rlt como lo ya
  existente que NO se duplica; descarta flame graph gráfico, muestreo,
  contadores GPU) + DISENO.md (API, invariantes R1-R7, presupuestos).
- Puerta 3 (API+núcleo): gprofile.h + gprofile_core.c reescrito limpio:
  zonas jerárquicas con pila fija prof ≤16, interning ≤256 estable por
  primera aparición (no se borra entre frames), reloj INYECTABLE
  obligatorio (sin él → GPA_ERR_RELOJ; exactamente 2 llamadas por zona),
  self-time = total − hijos directos, FrameEnd congela snapshot (una línea
  por zona con hits>0), Top10 por selfMs desc con empate strcmp asc
  (selección por puestos, sin malloc), reporte textual determinista,
  presupuesto capturado en primer Begin.
- Puerta 4 (verificación): oráculo 40/0 + fuzz 20k espejo (tics monótonos)
  + golden de reporte SIN timings (SHA e01d9811, 3 corridas idénticas e
  idéntico bajo ASan/UBSan).
- HALLAZGO del desarrollo (cazado por el oráculo, fix en núcleo): la
  recursión R{R} duplicaba total (spans de todas las entradas: 1+4=5) y
  dejaba hijos en 1 con self=4. Fix: cada marco de pila marca `cubierto`
  si un ancestro tiene el mismo índice internado (scan O(prof) en Begin);
  el span de una entrada cubierta NO suma a total — el muro lo aporta la
  entrada más externa. hijos (propagación de span al padre directo) quedó
  intacta y correcta. Resultado: R total=4 hijos=1 self=3 exacto.
- HALLAZGO del arnés: reloj_falso con g_ntics=0 devolvía 0 sin marcar
  error y los tics del fuzz no eran monótonos → fuzz ruidoso; fix: last +=
  delta positivo en begins/ends y cola vacía = repite el último valor.
- Puerta 5 (rendimiento): par Begin+End ≤ 0.002 ms nativo y ASan (x10).
- Puertas 6-7: README/ESTADO + demo headless 26/26 fases EXIT 0 (make
  demo, reloj falso: anidación Juego{Fisica,Dibujo{Sombras,Geom}}, self
  visible, EXCESO de presupuesto, top10 con empate Geom/Juego por nombre,
  reporte PERF determinista).
- Puerta 8: auditoría entre pares — ABIERTA.
