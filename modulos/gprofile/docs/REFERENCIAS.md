# gprofile — REFERENCIAS (puertas 1-2, unidad F2 #7 del catálogo §6.10)

Unidad: **zonas jerárquicas de perfil con reloj inyectable, top-10 por
tiempo propio y reporte textual determinista (golden de perfil)**.
Notas del catálogo (flame graph textual) entran como reporte de árbol;
overlay = consultas para quien lo pinte.

## Qué adoptamos (fichas cuartel y módulos de la casa, con citas)

**bgfx B1 `alfa-B1-arquitectura-abstraccion.md` — stats de frame.**
"Stats de frame (CPU/GPU, peaks de buffers) expuestos — valor: sí
(telemetry)" (B1:53, 78). ADOTAMOS la idea con alcance distinto: telemetry
(rlt, CHARLIE) ya mide canales PLANOS por frame; gprofile añade la
dimensión que rlt no tiene — JERARQUÍA (zonas anidadas con padre/hijo y
tiempo PROPIO = total - hijos). gprofile no duplica rlt: no toca contadores
ni gauges, y su reloj es INYECTABLE (determinismo de la casa), nunca un
reloj real dentro de la lógica verificada.

**Filament (presupuestos) — el presupuesto como dato visible.**
La ficha F1 documenta que el material declara sus atributos; el catálogo
cita Filament para presupuestos: cada zona puede llevar presupuesto en ms
y el reporte marca exceso. ADOTADO: campo presupuesto por zona y columna
de estado en el reporte (OK/EXCESO), determinista.

**Tracy (concepto citado por rlt) — zonas con begin/end y anidación.**
rlt ya adoptó "zonas con begin/end"; gprofile mantiene la misma forma de
uso (GPA_ZonaBegin/GPA_ZonaEnd con pila) para que migrar un scope rlt a
zona jerárquica sea mecánico. Compile-out con -DGPA_DISABLED como rlt
(lección Tracy citada en rlt.h): NO v1 — se deja anotado para la unidad
de integración, el núcleo ya es barato.

**id Tech 2 T3 — buffers estáticos con máximos fijos** (bspfile.h:37,
MAX_MAP_*): zonas y nombres en pools fijos, cero malloc en caliente.

## Qué descartamos y por qué

- **Flame graph gráfico**: el catálogo pide "flame graph textual"; el
  reporte de árbol indentado con anchos proporcionales en texto cumple la
  nota sin depender de render.
- **Muestreo/hardware counters**: fuera del mínimo; gprofile es
  instrumentación manual begin/end.
- **Hilos**: el perfil es por hilo del juego (un solo hilo determinista);
  multi-hilo es trabajo del backend con gjob.
- **Duplicar rlt**: sin contadores/gauges/historia anillar (rlt los tiene);
  gprofile expone jerarquía + self-time + top-10 + golden.

## Contrato (resumen; detalle en DISENO.md)

Reloj inyectable obligatorio (GPA_SetReloj) — sin él, GPA_ZonaBegin
devuelve error honesto. Zonas anidadas con pila fija (profundidad ≤ 16),
nombres internados (≤ 256). Frame = GPA_FrameBegin/End; stats por zona:
hits, totalMs, selfMs, presupuesto y exceso. Top-10 por selfMs con
desempate determinista (nombre ascendente). Reporte textual reproducible
byte a byte (golden). Cero malloc, sin reloj real en la lógica verificada.
