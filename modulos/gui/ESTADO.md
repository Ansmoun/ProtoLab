# ESTADO.md — gui (módulo 4, BRAVO)

## Versión: v0.1.0 — NÚCLEO COMPLETO, oráculo y demo en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES de
programar. Moderno: Dear ImGui (inmediato, hit-test = punto en rect),
Unity/Godot (retenido, anclas+pivote, world-space 3D), idea de flexbox.
Época: PS2 (perspectiva falsa por capas, transiciones por desplazamiento),
9-slice, atlases, bitmap fonts con métricas tabuladas. Descartes
documentados: dibujado en el núcleo, parseo de TTF en el núcleo, flex/grid
completo, catálogo de widgets, splines de animación.

**U2 — núcleo + oráculo en verde.** `src/gui.h` + `src/gui_core.c`.
- Jerarquía: anclas + offset + pivote, `GUI_Resolve` en UNA pasada
  padres→hijos, raíces relativas al viewport (duplicado y padre-no-
  declarado = error honesto, presupuesto fijo).
- Entrada inyectable: `GUI_Pointer` + `GUI_Tick` con hover/down/clicked,
  z-order por orden de declaración, la invisibilidad oculta la cadena.
- 9-slice (9 rects, esquinas fijas) y atlas (UV de rejilla): pura
  aritmética, testable sin GPU.
- Fuentes: `GUIFont` inyectable (anchos por glifo, línea base),
  `GUI_MeasureText`/`GUI_WrapText` (partida por palabras, '\n' respetado,
  palabra que no cabe desborda ENTERA sin cortarse a medias, espacios
  nunca abren línea).
- Easing: 6 curvas baratas + tweens con lápidas (ids estables, avance en
  Tick, done, kill, presupuesto).
- Transición de planos PS2, pila de clips con intersección, canvas 3D con
  proyección y des-proyección, localización por tablas con fallback al
  primer registro y faltantes contados.
- Bug GRAVE cazado por el oráculo: `GUI_WrapText` colgaba INFINITO cuando
  el corte retrocedía hasta el inicio de línea. Fix: progreso garantizado
  (una línea lleva al menos un carácter) + espacios nunca abren línea.
- Oráculo: **374/374** (`make test`). ASAN+UBSAN limpio.
- Coste medido: Resolve 256 widgets = 0.0004 ms; WrapText 512 chars =
  0.0005 ms (contratos 0.05 / 0.02 ms — margen ~100x).

**U3 — demo + docs.** `../../examples/gui/demo_gui.c`: **7/7 fases** (menú anclado a dos
resoluciones, dedo simulado que pulsa "Jugar", 9-slice+atlas, texto de la
era medido y partido, elastic+expo, planos PS2, ES/EN en caliente + UI
sobre un cubo). Makefile, README con API y bugs documentados, ESTADO.

### Verificación DOBLE (orden admin U57)

**PRIMERA (headless):** oráculo 374/374 (`make test`, -O2), demo 7/7
(`make demo`), ASAN+UBSAN limpio. Costes: 0.0004 ms y 0.0005 ms, dentro de
los contratos declarados.

**SEGUNDA (re-lectura contra la doc):** API usada = API docada en
README.md (verificado función por función); presupuestos respetados (256
widgets en el test de coste, arena de localización acotada); dependencias:
NINGUNA declarada ni usada. MOTOR.md re-leído contra el código: la
semántica del desborde de palabra ("entera, sin cortar a medias") y el
fallback de localización ("el primer registro manda") están tal como se
documentaron tras cazarlos. Salida visual: este módulo entrega rects/UVs/
líneas por diseño (MOTOR.md §6) — el dibujado real necesita la capa raylib
de gui, pendiente del desbloqueo rlsw reportado en canal [R01].

### Siguiente paso

Módulo 2 — Animaciones .VRM/.VRMA (7º de la lista BRAVO), método de los dos
mundos primero. Reloj: quedan ~2h de jornada al cierre de esta unidad.

### Notas de relación con otros módulos

- Configuración (17) ya puede alimentar escalas de UI (tamaño de texto,
  presupuesto de widgets) cuando el ecosistema las conecte.
- ganchos (20) puede anclar canvases 3D a huesos (el GUICanvas3D es la
  base derecha para colgar la UI a un objeto del mundo).
- La capa raylib de gui (dibujado de rects/glifos con scissor + atlas)
  queda anotada como siguiente unidad natural de ESTE módulo si la jornada
  lo permite y rlsw se desbloquea.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 374/374; Resolve 256 widgets 0.0004 ms <= 0.05, WrapText 512 chars 0.0004 ms <= 0.02. | Verificacion 2: demo 7/7 fases (easing, planos PS2, loc ES/EN en caliente + canvas 3D). Relectura API-vs-doc: 36/36 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno (metricas de fuente inyectables).

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 374/374, sin fugas ni UB.
**U63 (2026-12-15 04:36 UTC)**: `make rlcheck` — validación OPCIONAL permanente contra raylib 6.2 real (rlsw + Xvfb del cuartel): el layout resuelto pintado en ventana real cae píxel exacto donde toca (hud 0,288 640x72; btn 32,302 128x43; fallos=0). Hallazgo: el framebuffer RLSW es BGRA (R/B invertidos al muestrear). No forma parte del oráculo headless.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 00:05 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/gui/demo_visual.c` — demo visual nueva contra raylib real: menú
  anclado (HUD inferior, 3 botones), puntero simulado con `GUI_Hover`
  real, panel 9-slice con texto partido por `GUI_WrapText`, banner con
  tween elástico ping-pong (determinista por frame), lista con `PushClip`.
- `../../examples/gui/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0).
- `../../test/gui/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; HUD 5642 px,
  hover 841 px, 9-slice 9144 px, banner 205 px, texto 202 px).
  Comando exacto en README (target `make glshot`).
- `../../test/gui/ultima_corrida.log` — corrida completa: oráculo 374/374, demo
  7/7, ASan+UBSan limpio, costes dentro de contrato, demo visual EXIT 0,
  pixel oracle OK, rlcheck OK.
- Fix en `../../test/gui/test_raylib_real.c`: la orientación del framebuffer se
  AUTODETECTA (el quirk de flip + BGRA era del renderer RLSW del cuartel;
  GL estándar nace derecho y RGB). El check ahora pasa en ambos entornos.

**MADURO** según los 4 requisitos del registry.

## Unidad F0 (CHARLIE, 2026-12-18 01:20 UTC) — verificación bajo gtest (puertas 3-7 reforzadas)

**Alcance:** migración del oráculo clásico a gtest (framework de la casa)
sin tocar `src/` (cero cambios en el núcleo), más fuzz con modelo exacto,
golden byte a byte y presupuesto duro.

- `../../test/gui/test_gui.c`: 35 checks clásicos 1:1 bajo gtest (377 checks en
  total con costes/sección de determinismo), `CHECK` sobre `GT_Check`,
  fallos contabilizados (jamás exit implícito).
- Fuzz `GT_Fuzz` 20k iteraciones, semilla 0x6A4C47, ops: Define (padre
  ya declarado, invariante 30), SetVisible (31), Tween nuevo (32), Tick
  binario (dt 1/64, 1/128) + contrato tween done/valor exacto a `to`
  (33/34), LocAdd con claves únicas + LocSet + lectura exacta (35/36/37;
  saturación `GUI_ERR_FULL` modelada como ESTADO del modelo, no fallo:
  capacidad finita documentada), Resolve + rects finitos (38).
- Golden nueva `../../test/gui/golden/fuzz_estado_v1.bin` (magic "GUG1": rects +
  visibilidad + tweens; regen ×2 con sha256 idéntico).
- Presupuesto duro `GT_Budget`: Resolve 256 widgets ≤ 0.05, WrapText
  512 chars ≤ 0.02 (medido 0.0004/0.0006 ms, margen ~100x).
- `Makefile`: test_gui enlaza gtest_core; `asan` = oráculo + fuzz
  instrumentados (ASan+UBSan limpio 377/377); objetivo viejo retirado.
- `make demo` 7/7 + pixel_oracle OK sobre `../../examples/gui/captura_final.png`;
  rlcheck intacto; evidencia completa en `../../test/gui/ultima_corrida.log`.

## Extensión iconos SDF

- `gui_sdf.h/c`: rasterizador SDF a RGBA8 con fill/glow/alpha
  deterministas, sin malloc ni texturas externas.
- Verificado: `../../test/gui/test_sdf.c` 78 checks + suite gui y ASan limpios.
