# ESTADO — gshadows

## 2026-12-18 — unidad F3 #11 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (id Tech T6: modelado no
  técnico de sombras; handmade H2: determinismo; Filament CSM SIN ficha
  cuartel — anotado honestamente; descarta stencil volumes, PCF, blur,
  raylib y cualquier raster) + DISENO.md (splits log-uniformes I1, base de
  luz I2, fit + texel snap I3, Coord I4, borde inferior inclusive I5,
  coplanar = iluminado I6, args I7, determinismo I8).
- Puerta 3 (API+núcleo): gshadows.h + gshadows_core.c (splits_de con
  mezcla uniforme/log, base ortonormal con fallback arriba=(0,0,1) para
  luz vertical, fit por interpolación de aristas del frustum con AABB en
  luz, profundidad con margen 1×span para oclusores delante, texel snap
  floor/ceil hacia fuera, ortho x,y→[-1,1] y z→[0,1], total = proj×vista
  column-major, CascadaDe con clamp honesto, Coord sin división w (ortho),
  EnSombra con bias constante + pendiente).
- Puerta 4 (verificación): oráculo 164/0 + fuzz 20k con modelo espejo
  (splits espejo, ortonormalidad, contención de esquinas por slice,
  monotonicidad de CascadaDe, coplanar iluminado) + golden de traza
  (tests/golden/gshadows_f0_trace.golden, 3 corridas idénticas e idéntico
  bajo ASan/UBSan).
- Puerta 5 (rendimiento): GSH_Calcular ≤ 0.05 ms (x100) y
  CascadaDe+Coord ≤ 0.002 ms (x20000), nativo con holgura holgada;
  ASan ×10 sin reporte-only.
- Puertas 6-7: README/ESTADO + demo headless 6/6 fases EXIT 0.

## HALLAZGOS del desarrollo

- HALLAZGO (cazado al compilar): C99 no tiene operator+ — el primer
  borrador mezclaba aritmética de V3 estilo C++ (`cn + (cf-cn)*s`). Fix:
  `lerp3(a,b,t)` y aritmética explícita componente a componente; `resta`
  quedó sin uso y se eliminó (warning -Wunused-function).
- HALLAZGO (diseño de layout): el frustum son 8 esquinas (0-3 near, 4-7
  far); el slice i son 4+4 puntos por interpolación de aristas k↔k+4, no
  16. El primer borrador indexaba esquinas[k+8] fuera de rango (cazado
  por -Warray-bounds).
- DECISIÓN: campo `mapa = 0` = default 1024 (GSH_MAPA_DEF); cascadas
  fuera de 2..3 = ARGS (techo del catálogo, no techo silencioso).
- DECISIÓN: `cerca`/`lejos` en español para evitar colisión con los
  macros near/far de plataformas Windows.
- NOTA de verificación: split[n] != lejos bit-exacto (powf acumula
  ~2e-4 relativo en 1000/0.5); el oráculo usa eps 5e-4 y el espejo del
  fuzz es relativo 1e-3 — documentado, no es bug.
- NOTA: los muros de la matriz (mn/mx internos) se verifican por
  contención de las 8 esquinas del slice + total=proj×vista manual; el
  box snapeado no se expone (menos superficie, misma garantía).
