# ESTADO.md — gci (F0 #3, herramienta transversal)

## Versión: v1.0.0 — `make verify` global verde, oráculo auto-hospedado

### Unidad única (F0, 8 puertas)

- **P1 REFERENCIAS**: bgfx B1/B2/E2 (API única sobre N backends, stats
  de formato fijo, orden declarado, fail-visible) + handmade-hero
  (determinismo del reporte) + Defold (log por recurso + manifiesto).
  `docs/REFERENCIAS.md` con tabla de adopción y descartes.
- **P2 DISEÑO**: `docs/DISENO.md` ANTES del código — API (make verify /
  verify-asan / verify-solo), formato de reporte, máquina de estados,
  códigos de salida 0/1/2, límites y techos.
- **P3 SISTEMA**: `verify.sh` + Makefile raíz. Mínimo del catálogo
  completo: orden declarado (pase F0 + alfabético), reporte unificado,
  incorporación automática de módulos nuevos (target `test:` = alta).
  Techo (paralelización con gjob) declarado, no implementado.
- **P4 VERIFICACIÓN**: oráculo de 14 checks exactos (`../../test/gci/test_gci.sh`)
  con árbol falso bajo GCI_RAIZ (ok/fail/asan), golden byte a byte,
  exit codes, --solo, --asan y determinismo del repo real. Auto-hospedado
  con GCI_NO_SELF (sin recursión). Fuzz justificado como no aplicable.
- **P5 RENDIMIENTO**: overhead de orquestación medido (README): ~25 ms
  por --solo (≤10 ms/módulo en corrida completa: 0.3 s / 38 módulos).
  Optimización medida: 76 procesos basename/dirname → expansión de
  parámetros (solo 591→49 ms; verify completo 3.9→2.1 s).
- **P6 DOCUMENTACIÓN**: README con uso copiable, decisiones, límites,
  presupuesto con fecha y método; CREDITS (bgfx, conceptos BSD-2).
- **P7 DEMO + EVIDENCIA**: para una herramienta transversal la "demo"
  que muestra el sistema es `make verify` mismo (corre sola, exit code,
  reporte visible): corrida completa commiteada en
  `../../test/gci/ultima_corrida.log` (38/38 verdes) + golden del estado F0
  (`../../test/gci/golden/reporte_repo.golden`). No hay captura de píxeles: no
  hay render que validar — justificado en DISENO.md.
- **P8 AUDITORÍA**: ABIERTA (no bloquea; el auditor corre `make verify`
  y el oráculo en clone fresco).

### Hallazgos de infraestructura (fueron parte de la unidad)
- **rlight** (sin registro en registry): fix de enlazado (-lGLdispatch)
  + headless-safety (3 rutas GPU sin guard contra la intención del
  propio módulo). Su `make test` ahora pasa 100% headless.
- **representa3d**: presupuesto timing-sensible bajo carga (FALLO
  esporádico, no reproducible en directa). Nota al dueno en el log.

Estado: 7/8 puertas — pendiente SOLO auditoría entre pares.
