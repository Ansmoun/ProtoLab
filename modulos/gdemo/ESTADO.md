# ESTADO — gdemo

## 2026-12-18 — unidad F2 #10 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (handmade-hero H2: replay
  determinista como prueba del motor — "la capa de plataforma graba, el
  juego no sabe" → la escena no sabe que se mide; gprofile de la casa para
  el perfil headless; id Tech demo loop SIN ficha cuartel — anotado
  honestamente; descarta replay a disco, parser argv, render, azar sin
  sembra, timings en el reporte) + DISENO.md (API auto/shot, formato de
  reporte, invariantes I1-I7, presupuestos).
- Puerta 3 (API+núcleo): gdemo.h + gdemo_core.c (registro con techo 16 y
  unicidad, correr escena = iniciar + avanzar×n + huella, zonas de
  gprofile por escena con degradación honesta sin reloj, reporte
  determinista con acumulación honesta de snprintf).
- Puerta 4 (verificación): oráculo 66/0 + fuzz 20k escenas LCG espejo
  (reporte byte a byte) + golden de sesión (SHA e092ce35, 3 corridas
  idénticas e idéntico bajo ASan/UBSan).
- HALLAZGO del desarrollo (cazado por el oráculo): snprintf devuelve lo
  que ESCRIBIRÍA, no lo escrito → `usados` del reporte mentía con buffer
  chico y el truncado no era prefijo verificable. Fix: acumulador honesto
  `acc(u, cap, w)` que satura a lo escrito (I7 verificado).
- HALLAZGO del arnés: GT_CheckEqI64 con expresión `u <= sizeof chico`
  comparaba size_t contra int del want — el truncado se verifica con
  cap-1 (el 0 final siempre cabe).
- Puerta 5 (rendimiento): Auto 3×1000 frames ≤ 1.00 ms; Shot 100 ≤ 0.10
  ms, nativo y ASan (x10) sin reporte-only.
- Puertas 6-7: README/ESTADO + demo headless 13/13 fases EXIT 0 (make
  demo: 3 escenas LCG, auto bit-exacto, shot, perfil con hits=300,
  reporte idéntico con/sin perfil).
- Puerta 8: auditoría entre pares — ABIERTA.

## Nota de cierre F2

Con gprofile (#7), gdraw (#8), gconsole (#9) y gdemo (#10) en puertas
1-7, el hito F2 del roadmap queda servido: overlay de profiling activable
(gprofile), consola en vivo con cvars de gconf (gconsole) y la demo que
corre con --auto/--shot imprimiendo el perfil (gdemo + gprofile). Puertas
8 (auditorías entre pares) de los cuatro: ABIERTAS.
