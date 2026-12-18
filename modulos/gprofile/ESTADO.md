# gprofile — ESTADO

Módulo N del motor (ficha catálogo §6.10 #7, F2). IA: BRAVO (U-4, reclamo
2026-12-18).

## Puertas

- PUERTA 1 (REFERENCIAS) — COMMIT 03666cf: docs/REFERENCIAS.md. Fichas bgfx B1
  (stats planas consultables, presupuesto barato siempre-encendido), Filament F1
  (self vs total, presupuesto publicado), handmade-hero H2 (pila Begin/End,
  cero malloc, reporte texto golden-able), id Tech T2 (volcado de estado como
  texto). Adopta/descarta con citas; descartes: Tracy/Remotery/Optick (techo),
  GPU timing (fuera del mínimo).
- PUERTA 2 (DISENO) — COMMIT 03666cf: docs/DISENO.md ANTES de código. API v0.1.0
  completa, límites fijos (64 zonas/32 profundidad/31 chars), determinismo con
  reloj inyectable, self = total - hijos en u64 sin FP, presupuestos duros,
  goldens e invariantes de fuzz declarados.
- PUERTA 3 (SISTEMA) — COMMIT 414ee46: gprofile.h v0.1.0 + gprofile_core.c.
  GFPZona comparte PREFIJO con GFPZoneStats (cast seguro por prefijo — lección
  gmesh aplicada). Nombres internados en storage fijo propio (los stats apuntan
  ahí, válido hasta Reset).
- PUERTA 4 (VERIFICACIÓN) — COMMIT 0ad6fb2: oráculo gtest 240 checks 0 fallos;
  fuzz gtest 12000 ops LCG semilla 0x6770726F con modelo espejo; goldens
  perfil_reporte_v1.txt + fuzz_estado_v1.bin regen estables; ASan/UBSan limpio
  (make asan, presupuesto en carril GT_ASAN report-only).
- PUERTA 5 (RENDIMIENTO) — COMMIT de esta unidad: presupuestos medidos
  2026-12-18 gcc -O2: par Begin+End 0.0001 ms ≤ 0.0005; FrameEnd 64 zonas
  ~0.001 ≤ 0.002; Report 64 zonas 0.0086–0.0141 ≤ 0.020 (holgura documentada;
  límite ampliado de 0.010 tras medir variación entre corridas).
- PUERTA 6 (README) — COMMIT de esta unidad: README.md con ejemplo compilable
  (verificado: compila y corre), límites y presupuestos medidos.
- PUERTA 7 (DEMO+EVICENCIA) — COMMIT de esta unidad: demo/demo_gprofile.c
  headless --auto 8/8 fases EXIT 0 (jerarquía 3 niveles, self exacto, top-10
  con empate ASC, overlay texto, 100 llamadas acumuladas, errores como valores,
  presupuesto en vivo 0.00005-0.00006 ms); tests/ultima_corrida.log.
- PUERTA 8 — PENDIENTE (auditoría entre pares; NO la firma BRAVO).

## Bugs cazados y fixes (con regresión)

1. Fuzz código 15: el espejo contaba llamadas al Begin; el contrato cuenta al
   End (zona abierta al cerrar frame no cuenta). Fix en el espejo; el oráculo
   de sección 4 (llamadas acumuladas) fija el contrato.
2. Presupuesto Report 0.010 ms sin holgura (0.0086–0.0141 según corrida):
   límite 0.020 con holgura documentada en DISENO.
3. Demo: escena con Begin sin avanzar el reloj falso (self de render mal
   calculado en las expectativas, no en el núcleo): escena corregida con
   tiempos explícitos por Begin/End.
4. Aislamiento de secciones del oráculo: la tabla de nombres persiste entre
   frames por diseño; cada sección hace Reset+Init (regresión de límites:
   64 zonas llena la tabla y "anid" no cabe).

## Notas

- GFP_Report imprime TODAS las zonas activas (hasta 64 líneas), no solo 10: el
  "top-10" es la consulta (GFP_Top); el overlay es el volcado completo. Decisión
  documentada en DISENO §7.
- Sin raylib en el sandbox: demo headless con overlay en texto (precedente
  gmesh/gstream/ginput).
