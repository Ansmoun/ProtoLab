# gdemo — REFERENCIAS (puertas 1-2, unidad F2 #10 del catálogo §6.10)

Unidad: **framework de escenas compuestas que corre con --auto/--shot**,
la infra de evidencia unificada; nota del catálogo: modo headless con
perfil. Referencia del catálogo: id Tech (demo loop) — **SIN ficha
cuartel** (anotado honestamente, precedente Godot debug shapes en gdraw).

## Qué adoptamos (fichas cuartel, con citas)

**handmade hero H2 `bravo-H2-replay-determinismo.md` — determinismo como
herramienta de desarrollo y de prueba.** "Grabar una sesión de juego como
un STREAM DE INPUT (los comandos del jugador, no los resultados) y
reproducirla bit-exacto: se restaura el estado inicial y se re-alimenta la
misma función de update"; el replay es "una facilidad de la PLATAFORMA, no
del juego: el juego solo ve input" (day023 @19:33-34:56) y sirve "como
prueba de determinismo del motor". ADOTAMOS: (a) una escena de gdemo es
estado + función de update PURA — la infraestructura (gdemo) la corre,
cuenta frames y mide huella, la escena no sabe que está siendo medida;
(b) el CORRER DOS VECES BIT-EXACTO es el contrato central: --auto ejecuta
todas las escenas y el oráculo verifica que la segunda corrida produce los
mismos bytes (estado inicial + N avances = huella idéntica); (c) estado
inicial explícito: cada escena tiene `iniciar` (restauración) separado de
`avanzar` (day023 @40:06: "estado inicial + input = sesión completa").
NO copiamos: grabación de input a archivo ni live-editing (fuera de F2).

**gprofile (unidad F2 #7 de la casa) — perfil en el loop.** "zonas
jerárquicas con reloj INYECTABLE (determinismo de la casa)"; el catálogo
pide "modo headless con perfil". ADOTAMOS: con el perfil ACTIVADO, gdemo
envuelve cada frame en una zona con el nombre de la escena (hits = frames
corridos de esa escena) y la sesión dentro de una zona "demo"; el reloj
sigue siendo inyectable del host (headless: reloj falso). La huella y el
reporte jamás incluyen timings (el golden es determinista).

**Contratos de la casa (gbatch/gdraw/gconsole).** Registro con techo
honesto (LLENO), args honestos, consultas que congelan estado válido,
reporte textual determinista con golden SIN timings, presupuesto GT_Budget
con holgura ASan ×10, fuzz 20k con modelo espejo.

**id Tech (demo loop) — SIN ficha cuartel.** Del conocimiento general del
catálogo: la demo corre escenarios predefinidos de principio a fin sin
interacción. Se adopta la idea de ESCENA PREDEFINIDA con número de frames
fijo; la verificación es contra NUESTRO modelo espejo (no hay ficha que
cite el código).

## Qué descartamos y por qué

- **Grabación/reproducción de input a disco (replay completo)**: H2 es el
  precedente conceptual; gsave/gci deciden persistencia. gdemo v1 solo
  corre escenas registradas en código.
- **Escenas con azar sin semilla**: toda escena es determinista; el azar
  que quiera usar la escena es LCG propio sembrado fijo (verificable).
- **Renderizado/ventanas**: gdemo es headless; la evidencia visual la
  produce el host con --shot + su backend (el volcado es texto/huella).
- **Selección de escenas por CLI compleja**: el host pasa el nombre; no
  hay parser de argv en el núcleo (gci/gmotor lo hacen).
- **Timing real por escena en el reporte**: el reporte es determinista
  (golden); los timings los mide gprofile por zonas, no el reporte.
