# gconsole — REFERENCIAS (puerta 1, ficha de creación del catálogo §6.10)

Qué se toma de cada ficha del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y qué se descarta.
Se adopta CONCEPTO, jamás código (GPL de id Tech y Xash3D:
lectura-concepto únicamente).

## id Tech 3 — `alfa-T1-cvar-consola.md` (GPL-2, lectura-concepto)

- **ADOPTA — despachador único cvar→comando compartido por todas las
  capas** (cmd.c:138-168, Cvar_Command cvar.c:466-471): una línea se
  tokeniza y se despacha en ORDEN FIJO — primero comandos registrados,
  luego cvars, luego error contado. En gconsole el orden es:
  comando registrado → cvar de gconf → `desconocido` con contador.
  Un solo canal para UI, juego y debug.
- **ADOPTA — buffer de texto estático con presupuesto fijo** (cmd.c:27-38,
  MAX_CMD_BUFFER 16 KB; Cbuf_Execute drena línea a línea): gconsole
  encola en un buffer fijo de 8 KB y `GCON_Ejecuta` drena línea a línea
  con presupuesto POR FRAME (T7 de esta misma casa).
- **ADOPTA — la cvar es de OTRA capa**: id no duplica estado entre
  cvar.c y la consola; la consola solo DESPACHA. En ProtoLab la
  autoridad de cvars es **gconf** (schema = la ley, GC_Set* valida);
  gconsole no guarda valores de cvars, jamás toca estado de gconf por
  fuera de `GC_Set*/GC_Get*/GC_Reset`.
- **DESCARTA** — flags de protocolo de servidor (CVAR_USERINFO) y latch
  con reinicio de subsistema (CVAR_LATCH): no hay servidor en F2 y el
  hot-reload diferido ya lo decide gconf con sus callbacks; añadir
  latch aquí duplicaría semántica que gconf ya tiene.
- **DESCARTA** — modifiedFlags global como bitmask de clases: gconf ya
  expone `GC_IsOverridden`/stats por entrada; un bitmask paralelo sería
  segunda fuente de verdad.

## Xash3D — `bravo-X17-console.md` (GPL-3, lectura-concepto)

- **ADOPTA — comandos como tabla de registros con callback + descripción
  corta** (Cmd_AddCommandEx cmd.c:628): registro O(1) en tabla fija,
  callback con argc/argv tokenizados; `help` lista de la tabla, no
  strings sueltos.
- **ADOPTA — especiales integrados** (`echo`, `cmd`, `exec` cmd.c:1455-1472):
  un puñado de comandos base viven DENTRO de la consola (en gconsole:
  echo/help/list/get/set/reset/clear/stats = los 8 de la ficha).
- **ADOPTA — saneo de entrada** (Cvar_ValidateString cvar.c:189-235):
  los valores que viajan a gconf pasan por el parser tipado de gconf;
  los strings de la consola se saneán (imprimibles, longitud acotada)
  antes de despachar.
- **DESCARTA** — sentinel 0xDEADBEEF de cvars estáticos y auto-registro:
  en ProtoLab el schema de gconf YA es la ley ("declarar es CREAR");
  auto-registrar desde la consola rompería ese contrato.
- **DESCARTA** — privilegio cliente/admin (FCVAR_PRIVILEGED): single-hilo
  sin red en F2; no hay a quién privilegiar (techo posterior si gnet lo
  pide).
- **DESCARTA** — alias/macros con insert-al-frente (Cbuf_InsertText):
  re-ejecución recursiva de texto es la fuente clásica de bugs de
  presupuesto y reentrada; la ficha #9 no lo pide (techo).

## handmade-hero — `H2 determinismo` (lectura-concepto)

- **ADOPTA — misma entrada, misma salida byte a byte**: la ejecución de
  la consola es función pura del buffer de entrada + estado registrado;
  la golden de la unidad es la TRANSCRIPCIÓN de salida (texto, sin
  timestamps ni acumulativos de vida del módulo — lección OMEGA H2:
  los totales que sobreviven al frame quedan FUERA de la golden).

## Presupuesto de la ficha (§5/F2)

Consola = interacción de debug, no ruta caliente: presupuesto duro del
oráculo `GCON_Ejecuta` con 64 líneas encoladas ≤ 0.10 ms (gcc -O2, min
de 1000 muestras). Bajo ASan, relajado ×4 con nota (precedente de la
casa goctree/texturas/gbatch/gdraw).
