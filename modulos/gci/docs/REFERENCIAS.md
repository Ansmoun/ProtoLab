# gci — REFERENCIAS (puerta 1)

Qué se estudió y qué se adopta para el verificador global de ProtoLab
(`make verify`). Fichas del cuartel leídas en
`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`.

## Fichas estudiadas

### bgfx (B1 arquitectura, B2 views, E2 extracción) — referencia principal
- **B1**: una API pública única sobre N backends intercambiables. Para
  gci el "backend" es cada módulo (su Makefile y sus targets) y la
  "API única" es `make verify`: el host del motor nunca sabe cómo
  verifica cada módulo, solo consume el reporte unificado.
- **B1 stats**: bgfx expone estadísticas de frame en formato fijo y
  legible por máquina. Adoptado: el reporte de gci es TEXTO
  determinista con formato fijo por línea (columnas alineadas),
  sin marcas de tiempo ni duraciones (varían) — la única salida
  variable es el resultado PASS/FAIL, que ES el dato.
- **B2 orden del frame**: el orden de vistas es dato declarado. Adoptado:
  el orden de verificación es un catálogo declarado en el script
  (pase F0 por criticidad, luego resto alfabético), no un glob
  accidental del filesystem.
- **E2 fail-visible**: los errores de validación de bgfx fallan alto y
  temprano. Adoptado: módulo que falla NO detiene la corrida (el
  reporte completa) pero el código de salida es 1 — visible arriba.

### handmade-hero (ficha en el cuartel + práctica de la casa)
- Determinismo total y purga de dependencias del entorno. Adoptado:
  el reporte no depende del reloj, del directorio de trabajo ni del
  entorno (exporta el mínimo); misma máquina + mismo código = mismo
  reporte byte a byte.

### Defold (pipeline de assets/build) — concepto
- El build de Defold es un comando con manifiesto de resultados por
  recurso. Concepto tomado: un log por módulo + un manifiesto resumen
  (`build/gci/reporte.txt`), no outputs sueltos.

## Qué se DESCARTA y por qué
- **Paralelización con gjob (techo)**: en F0 la corrección manda; la
  salida de un `make` en paralelo entrelaza streams y rompe el
  reporte determinista. Queda como techo declarado, no como mínimo.
- **Dashboard HTML/CI server**: anti-filosofía de la casa (C99 +
  texto plano + sandbox). El "dashboard" es el reporte de texto.
- **Retry/reintento de módulos caídos**: un fallo es un fallo;
  reintentar esconde inestabilidad.

## Adopción por ficha (resumen)
| Ficha | Concepto adoptado | Dónde |
|---|---|---|
| bgfx B1 | API única sobre N backends | `verify.sh` consume targets estándar |
| bgfx B1 stats | reporte de formato fijo sin reloj | `reporte.txt` |
| bgfx B2 | orden declarado como dato | catálogo en `verify.sh` |
| bgfx E2 | fail-visible sin abortar | exit code + reporte completo |
| handmade-hero | determinismo del reporte | sin timestamps/duraciones |
| Defold | log por recurso + manifiesto | `build/gci/<modulo>.log` |
