# ESTADO — gdraw

## 2026-12-18 — unidad F2 #8 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (idtech T7 memoria de frame con
  reinicio de golpe y highwater auditable, bgfx B2 orden de envío
  determinista y flag de profundidad como dato, camera S3 frustum como
  dato — gdraw consumidor; Godot debug shapes SIN ficha cuartel — anotado
  honestamente, precedente Irrlicht en gmesh; descarta mallas arbitarias,
  raster de glifos, AA/grosor, culling de debug) + DISENO.md (API, coste
  por primitiva, invariantes I1-I8, presupuestos).
- Puerta 3 (API+núcleo): gdraw.h + gdraw_core.c (frames dobles con swap de
  PUNTEROS en End — el swap por valor copiaba ~720 KB por frame; expansión
  pura de primitivas a segmentos: AABB/OBB 12 aristas de esquinas, esfera
  3 anillos × 16 segs con tabla circular ESTÁTICA precomputada — sin trig
  en caliente; pool persistente aparte; presupuesto con descarte contable;
  texto con truncado honesto a 63 bytes).
- Puerta 4 (verificación): oráculo 191/0 + fuzz 20k espejo (admisión +
  persistencia + conteos) + golden de traza (SHA c2b26f26, 3 corridas
  idénticas e idéntico bajo ASan/UBSan).
- HALLAZGO de diseño (cazado por el fuzz): primitivas empujadas FUERA de
  frame se acumulaban en el buffer en curso y morían silenciosas en el
  próximo Begin. Fix honesto: instantánea fuera de frame =
  GDR_ERR_ESTADO; la PERSISTENTE se registra en cualquier momento (es
  estado vivo, no del frame). Documentado en DISENO I8 y verificado.
- HALLAZGO del arnés: GT_Fuzz de la casa devuelve 0 = ÉXITO (rc != 0 es
  fallo) — el primer espejo devolvía 1 en éxito y fallaba 20000/20000;
  convención alineada con gbatch.
- HALLAZGO de rendimiento: End con swap de structs por valor; refactor a
  swap de punteros antes de medir (los presupuestos se midieron sobre el
  diseño final).
- Puerta 5 (rendimiento): frame completo 4096 segs ≤ 0.30 ms nativo (el
  presupuesto del catálogo como TEST); bajo ASan SOLO reporte (varianza
  del instrumento, 0.29-3.0 ms entre corridas — precedente gsprite/gmesh).
  Línea+Begin+End ≤ 0.01 ms con holgura x10.
- Puertas 6-7: README/ESTADO + demo headless 21/21 fases EXIT 0 (make
  demo: HUD persistente, AABB+OBB rotado+esfera, presupuesto que descarta,
  clear).
- Puerta 8: auditoría entre pares — ABIERTA.
