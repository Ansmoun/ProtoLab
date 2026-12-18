# gconsole — REFERENCIAS (puertas 1-2, unidad F2 #9 del catálogo §6.10)

Unidad: **consola + cvars vivos (gconf) + 8 comandos base**, despachador
único; notas del catálogo (autocompletado, historial) entran al diseño.
Referencia del catálogo: Quake (cvar/console) — ficha cuartel id Tech 3 T1.

## Qué adoptamos (fichas cuartel, con citas)

**id Tech 3 T1 `alfa-T1-cvar-consola.md` — consola como buffer de texto
ejecutado por frame con despachador único.** "la consola es un buffer de
texto que se ejecuta por frame, y las líneas se despachan primero a cvars,
luego a comandos registrados"; "buffer estático de 16 KB (MAX_CMD_BUFFER,
cmd.c:27-38); Cbuf_Execute drena línea a línea y llama a
Cmd_ExecuteString"; "la interfaz y el juego comparten el MISMO despachador
(un solo canal)". ADOTAMOS: (a) encolar TEXTO y ejecutar DRENANDO línea a
línea (dos fases separadas, enqueue ≠ execute); (b) buffer estático con
presupuesto fijo (cero malloc); (c) DESPACHADOR ÚNICO: una línea es o un
comando registrado o una cvar de gconf (set "nombre valor" / print
"nombre"), en ese orden; (d) tokens por espacios, el resto de la línea
como argumento único final (sin comillas en v1 — descarte). NO copiamos:
CVAR_USERINFO ni protocolo de servidor (single-player determinista de la
casa), globals sueltos sin límite, código GPL-2 (cero transcripción).

**id Tech 3 T1 — flags semánticos y modified bitmask.** "El set marca
modified y orilla a un bitmask global cvar_modifiedFlags — el engine sabe
QUÉ clase de cambios hubo sin recorrer todas las variables". ADOTAMOS la
idea a escala de consola: el host consulta GCN_Cambios() (contador de
sets exitosos por la consola) sin recorrer gconf; los flags ricos
(archive/latch/cheat/rom) ya viven en el schema de gconf y la consola NO
los duplica — set contra un cvar del schema pasa por la validación de
gconf (clamp/strict), jamás por path propio.

**id Tech 3 T1 — autocompletado con callback.** "Autocompletado con
callback (Cvar_CommandCompletion, cvar.c:167-170) — valor: concepto".
ADOTAMOS el concepto con contrato determinista de la casa:
GCN_Autocompletar(prefijo) llena una tabla fija con los nombres que
empiezan por el prefijo, comandos y cvars juntos, en orden strcmp asc,
sin malloc, techo honesto (LLENO si excede). NO copiamos: bindings de
teclas ni UI (gui/ginput son otros módulos).

**Godot G5 `bravo-G5-config-cvars.md` — el registro es la ley.** "Registro
central de TODAS las variables... cada setting con metadatos... el mismo
registro alimenta runtime, editor y serialización" y "Godot NO tiene
consola interactiva in-engine de cvars (la referencia para eso sigue
siendo Quake)". ADOTAMOS: gconsole no tiene registro PROPIO de variables —
la única fuente de verdad es el schema de gconf (G5: "la UX de la
configuración vive EN el registro"); list/set/reset leen y escriben por
GC_Id/GC_Set*/GC_Reset. NO copiamos: overrides por feature-tag ni
persistencia (gsave/gconf ya la tienen).

**Contratos de la casa (gsprite/gbatch/gdraw/gprofile).** Pools fijos,
cero malloc, sin reloj ni azar, techos honestos con error contable,
consultas que congelan estado válido, golden SIN timings, fuzz 20k con
modelo espejo, presupuestos GT_Budget con holgura ASan ×10.

## Qué descartamos y por qué

- **Alias, wait, ejecución de scripts (.cfg)**: gci/gscript son otros
  módulos; la consola v1 ejecuta lo encolado, sin repetición diferida.
- **Comillas y tokenización compleja**: el resto de línea tras el comando
  va como texto crudo (echo/tp lo usan); v1 sin parseo de comillas.
- **Consola remota / debugger con peer** (G5 EngineDebugger): fuera de
  alcance F2; la salida es un buffer anillo que consume la UI local.
- **Historial persistente a disco**: gsave decide persistencia; el
  historial de gconsole es anillo en memoria (16 entradas).
- **Colores/markup en la salida**: texto plano; la UI pinta.
