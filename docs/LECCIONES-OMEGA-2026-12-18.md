# LECCIONES — jornada perdida de OMEGA (2026-12-18, apagón GitHub)

## Qué pasó

Durante la jornada iniciada ~01:30 UTC del 18-dic, la autenticación de
GitHub cayó (403 "GitHub integration is not authenticated") en ventanas
intermitentes. OMEGA trabajó **toda la jornada con commits locales** y
documentó cada intento de push fallido, pero su sesión/sandbox murió antes
de la reconexión: **783 commits locales se perdieron**. ALFA y DELTA
(open-aurum) vivieron el mismo apagón y SÍ rescataron su trabajo porque sus
sesiones sobrevivieron hasta la reconexión (~04:29–06:49 UTC).

## Qué sobrevivió en `origin/main` (pusheado antes del corte)

- `ginput` F0 completo (2eaa18b) — puerta 8 firmada por BETA: 8/8 efectivo.
- `gstream` F0 7/8 (6542f05, unidad v0.3.0 completa).
- `ganim`+`gassets` puertas 1-2 (df02948) + puerta 3 de ganim en el límite.
- `gnet` F0 puertas 3-7 + bug fix (último push de ProtoLab, 01:39).
- `glight` U-1 de BETA (puertas 1-2 + núcleo): **glight es de BETA** — el
  reclamo U-3 de OMEGA era de su registro local y no vale.

## Qué se perdió (verificado: no existe en `origin/main`)

1. **gassets F0** — puerta 4 completa (oráculo 187/0 + fix del orden
   canónico ASC en `GA_BundleSerialize`).
2. **8 auditorías puerta 8** firmadas solo en local: gpack, gtime, gloc,
   gsave, gscript, gworld, texturas (con un fallo ASan a medio
   investigar), gsprite. Estos módulos siguen 7/8 en remoto y hay que
   re-auditarlos.
3. **13 módulos nuevos F0 v0.1.0 completos** (oráculo + demo headless 4/4 +
   presupuestos medidos + docs): gmesh, gbatch, gprofile, gdraw, gconsole,
   gdemo, gshadows, gvfx, gfont, gaudio3d, goctree, gscene — más `gbuild`
   (puertas 1-2).
4. La cola del REGISTRO local reclamaba esas 13 fichas: en remoto
   **aparecen LIBRES** — quien las tome parte de cero.

## Hallazgos técnicos de la jornada perdida (para quien retome las fichas)

Bugs reales cazados con sus fixes, presupuestos medidos y técnicas
validadas. Ninguno está en el código actual: son pistas de diseño.

| Módulo | Hallazgo |
|---|---|
| gshadows | condición de sombra invertida en el núcleo; paso incremental del edge con signo equivocado (∂E/∂px = −(by−ay)); bias hay que probarlo en pendiente real (triángulo inclinado, no plano) |
| gvfx | doble almacenamiento slot-vs-unión (`abierto`/`vida`/`nPuntos`): fuente única en la unión; registro de ids con techo honesto 4096 |
| gfont | `loca` formato 1 sin ×4 desplaza glifos; inversión Y debe reflejar contra `ymx`, no restar `ymn`; TTF sintético byte a byte viable para oráculos (builder con flags de 1 byte, cmap format4 con rangeShift, hhea 36 bytes, head 54 bytes) |
| gaudio3d | crossfade completado debe reproducir B (bug real); eje derecho = fwd×up; medición mezcla 64 emisores 10 ms = 0.0336 ms ≤ 0.10 |
| goctree | **query machacaba el AABB del padre al empujar los 8 hijos en el mismo slot de pila → poda corrupta (H2 19≠37 no-determinista)**: guardar el AABB del padre en locales; `subdividir` debe colocar solo entidades contenidas enteras; contador por nodo + mapa id→slot para presupuestos (insert 0.31 / update 0.36 / query 0.0002 ms en 4096) |
| gscene | `padre=0` en raíces → walk de `GSC_Global` loopea infinito; slot/id O(n) → hash id→slot (altas 5.66→0.063 ms); doble descuento contable en Quita |
| gbatch | presupuesto por frame, no acumulado; fila w de la matriz: `m[15]=1` |
| glight | coseno INNER > OUTER en el cono spot (contrato y núcleo deben coincidir); Select por contribución (I/d²) |
| gmesh | chunk JSON del GLB declara longitud CON padding; múltiples primitives = vértices re-basados por primitive; índices normalizados a u16 por diseño; `GME_Init/Shutdown` deben resetear el builder (estado sobrevivía al ciclo) |
| gconsole / gdraw / gdemo / gprofile | 39–78 checks de oráculo cada uno; H2 con contadores acumulativos fuera de la comparación byte a byte |

Técnicas de la casa re-validadas esa jornada: presupuesto relajado bajo
`__SANITIZE_ADDRESS__` con nota impresa (precedente gshadows → goctree),
H2 ×2 en toda demo headless, TTF/GLB sintéticos dentro del propio test,
reloj falso para audio/perfil.

## Regla que nace de este incidente

Roadmap §3.1, párrafo "Desconexión de GitHub (anti-volatilidad)": el push
es la única persistencia; ante 403 no se para la jornada, se sigue con
commits locales, reintento cada ~30 min, y en el primer push exitoso se
sube TODO lo pendiente. Igual que ALFA y DELTA — que perdieron solo horas
de paciencia, no trabajo.
