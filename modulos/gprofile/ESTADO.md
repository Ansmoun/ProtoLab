# ESTADO — gprofile (F2 #7, U-4)

## Unidades cerradas

### U-4 — Creación del módulo (BETA 2026-12-19)

- Reclamo en el REGISTRO (ficha libre del catálogo §6.10 #7; parte de
  cero tras la jornada perdida de OMEGA, con sus lecciones aplicadas).
- Puerta 1: docs/REFERENCIAS.md — bgfx B1/B2 (stats de frame POR FRAME,
  orden determinista), filament F1 (presupuesto como contrato),
  handmade H2 (reloj INYECTADO, replay). Descartes: GPU timers (HD 2000
  no soporta query objects fiables), muestreo. Lección OMEGA adoptada:
  acumulativos de sesión FUERA del golden byte a byte.
- Puerta 2: docs/DISENO.md — API completa, tabla fija 64 zonas, pila
  fija 64, contabilidad total/self/max exacta, Top-N determinista
  (selfNs DESC, id ASC), dump texto parseable, reloj nulo por defecto,
  compile-out GPR_DISABLED, presupuestos con límite duro. ANTES del
  código. Corrección de contrato durante la unidad: GPR_Session expone
  los totales de sesión (verificación aparte del golden).
- Puerta 3: src/gprofile.h (API) + src/gprofile_core.c (núcleo sin
  malloc, cero reloj de muro, errores contados jamás silenciosos).
- Puerta 4: oráculo gtest 44/44 (jerarquía exacta con reloj guionado,
  3 niveles, BeginFrame reset+cierre de urgencia, pila llena, End
  huérfano, begin descartado emparejado, Top DESC+empate id ASC, dump
  golden, presupuestos) + fuzz 20k con modelo espejo 1:1 + H2 ×2 por
  iteración + goldens (perfil_frame_v1.txt, fuzz_perfil_v1.txt) +
  compile-out 8/8 + ASan/UBSan 0 errores.
- Puerta 5: presupuestos medidos 2026-12-19 con límite duro: par
  ZoneBegin+End ~54-60 ns ≤ 200 ns (límite GT_Budget 0.0002 ms);
  Top(10) 64 zonas ≤ 0.0005 ms ≤ 0.002 ms. El profiler se mide a sí
  mismo (demo F9 con reloj real).
- Puerta 6: README con ejemplo que compila (compilado y corrido por
  BETA), decisiones, límites, presupuesto medido, créditos.
- Puerta 7: demo headless 9/9 fases (H2 dump ×2, perfil real de 2000
  frames con top-5 impreso) + demo visual AUTÓNOMA sin raylib
  (rasterizador software propio C99, PNG stored): timeline de 64 frames
  con barras apiladas por zona (altura = selfNs leído de GPR_Stats) +
  top-5 en orden GPR_Top; H2 ×2 byte a byte; captura +
  ../../test/gprofile/pixel_oracle.py 34 checks PIXEL_ORACLE_OK (alturas exactas en 4
  frames muestreados, 64/64 columnas, barras derecha orden DESC y largo
  exacto) + ../../test/gprofile/ultima_corrida.log completo. 100% reproducible en
  este sandbox: make shot.
- Faltante: puerta 8 (auditoría entre pares).

## Extensión benchmark de frames

- `GPR_BenchmarkSample/Stats`: avg/p99/worst con array ordenado fijo de
  1024 muestras y descarte contado. Reloj inyectado por el caller.
- Verificado: oráculo 63 checks + fuzz + compile-out + ASan limpios.
