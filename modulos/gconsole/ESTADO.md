# ESTADO — gconsole

## 2026-12-18 — unidad F2 #9 (BRAVO): puertas 1-7

- Puertas 1-2 (commit docs): REFERENCIAS.md (idtech T1 buffer de texto
  ejecutado por frame + despachador único + modified bitmask a escala de
  consola + autocompletado con callback; godot G5 "el registro es la ley"
  — schema de gconf única fuente, sin registro propio; descarta
  alias/scripts, comillas, consola remota, persistencia de historial,
  markup) + DISENO.md (API, 8 comandos base, invariantes I1-I8,
  presupuestos).
- Puerta 3 (API+núcleo): gconsole.h + gconsole_core.c (cola FIFO anillo,
  dos fases Enviar/Ejecutar, tokenizador máx 8 tokens con excedente al
  último, despacho integrado>host>cvar>desconocido, salida e historial en
  anillos con descarte contable, comandos integrados sin malloc — help con
  selección por puestos strcmp asc, cvar set/print por tipo del schema de
  gconf).
- Puerta 4 (verificación): oráculo 95/0 + fuzz 20k espejo (cola + anillos
  + despacho) + golden de sesión (SHA fedcb7bb, 3 corridas idénticas e
  idéntico bajo ASan/UBSan).
- HALLAZGO del desarrollo (cazado por el oráculo): el "resto crudo" de
  echo se calculaba como PUNTERO antes de tokenizar pero la tokenización
  escribía 0s dentro de la región → echo truncaba al primer espacio. Fix:
  copiar el resto a buffer local ANTES de tokenizar (el historial ya
  recibía copia intacta por el mismo motivo: raw vs tok separados).
- HALLAZGO de diseño (cazado por el oráculo): 80 líneas seguidas chocan
  con el techo de la cola (32) ANTES de llenar el anillo de salida (64) —
  los anillos se prueban con Enviar+Ejecutar de a una; contrato docu-
  mentado: Enviar llena y Ejecutar drena, jamás asumir 1:1.
- NOTA de integración: gconsole DEPENDE de gconf (cvars vivas del catá-
  logo); enlaza gconf_core.c (el layer TOML queda fuera). Symlink accidental
  modulos/gconf/gconf.h eliminado (los includes van por -I../gconf/src).
- Puerta 5 (rendimiento): Ejecutar 32 líneas ≤ 0.10 ms; Autocompletar
  ≤ 0.02 ms, nativo y ASan (x10) sin reporte-only.
- Puertas 6-7: README/ESTADO + demo headless 16/16 fases EXIT 0 (make
  demo: sesión completa con tp/spawn del host, cvars vivas, reset,
  autocompletado, historial, stats).
- Puerta 8: auditoría entre pares — ABIERTA.
