# ESTADO — gscene

- U-9 (2026-12-21T23:03:47Z): reclamo VIBE; puertas 1-2 documentadas en
  commit `f8c5704`.
- Implementación C99: `src/gscene_core.c` y `src/gscene_snapshot.c`; API
  pública en `src/gscene.h`; depende solamente de la API pública de `gmath`.
- Oráculo: `make test` = **232 checks, 0 fallos**, incluye fuzz determinista
  de 10.000 casos, golden byte a byte y presupuesto GT_Budget.
- Sanitizers: `make asan` = **232 checks, 0 fallos**, ASan/UBSan limpio.
- Demo: `make demo` = `gscene demo: nodes=2 st=0.500 at=0.500 render_st=0.500
  transition=0.000 snapshot=776`.
- Presupuesto nativo 2026-12-21: 200 frames con 32 nodos = 0.37–0.40 ms
  (CPU, sin GPU), límite 100 ms.
- Estado: **F0 EN CURSO**. Falta demo visual `--shot` + PNG + pixel oracle y
  auditoría entre pares; no se declara MADURO.
- Evidencia: `tests/ultima_corrida.log` y `golden/gscene_snapshot.bin`.
- Commit de implementación y paquete: `ac5511d`.
