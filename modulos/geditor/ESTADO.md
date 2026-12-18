# ESTADO — geditor (P-06, ALFA)

## Unidad M3-5 (S4) — inspector integrado a gmotor: edición EN RUNTIME

- `demo/demo_ged_runtime.c` (+ `make demo-runtime`, golden en `make
  test`): un mundo mínimo (bola en [0,100]) corre SOLO sobre la fachada
  gmotor (P-17, paso fijo 60 Hz, reloj falsificado); la velocidad de la
  bola VIVE en geditor (schema tipado) y el mundo la lee por tick con
  `GED_GetFloat`. El "usuario del inspector" edita EN VIVO en el tick
  300 (`GED_SetFloat` vel 1→2) y deshace en el tick 450 (`GED_Undo`):
  el mundo cambia de comportamiento en el tick exacto de la edición y
  vuelve con el undo, sin recompilar ni reiniciar (criterio S4:
  "editar entidad en runtime").
- Verificación con números: golden espejo de la línea final
  (tests/golden/geditor_runtime_v1.txt: ticks=600 edits=1 undoes=1
  vel_final=1.00, hash FNV-1a de la traza fb04a17c3e3b8ff3, estable
  entre corridas); A/B medido con `--ab`: traza con edición ≠ traza sin
  edición (hashes fb04a17c… ≠ aa4a7342…, distintos=1). Suite íntegra
  verde (161/0 + 148/0 + 340/0 + 80/0 + fantasmas + runtime golden).
- Nota de semántica descubierta: el merge de arrastre del undo fusiona
  ops consecutivas de la MISMA propiedad — la demo separa la pila con
  una segunda prop (skin) para que el undo de la edición runtime
  vuelva al valor de setup y no al cero inicial.

## v0.1.0 — UNIDAD 1 (B11, contrato S5 §orden 1): núcleo del inspector

- Módulo NUEVO `modulos/geditor/`. Núcleo headless del INSPECTOR de escena
  en vivo (época Cube/Sauerbraten), antes de la capa Nuklear (decisión
  U69: Nuklear desde el día 0 — la capa llega en la unidad 2).
- `src/ged.h` + `src/ged_core.c`: schemas de componentes tipados
  (INT/FLOAT/BOOL/ENUM/STR-recurso) como dato inmutable, entidades con ids
  de ranura estables y presupuesto fijo (128/8/8, cero malloc), edición
  validada (prop/tipo/rango; valor igual = sin op ni dirty), dirty por
  entidad para el guardado redondo T4, selección única, undo/redo de una
  historia con MERGE determinista por objetivo contiguo (el arrastre
  continuo de Godot G3 = UNA op que deshace al valor previo al arrastre),
  invalidación de redo al editar, presupuesto de 256 ops.
- Oráculo: **84/0** con números exactos + ESPEJO GOLDEN de sesión completa
  verificado a mano (`tests/golden/geditor_inspector_trace.golden`) +
  modo fantasma (`-DGED_DISABLED`). `make test` íntegro. ASan limpio.
- **Coste medido: 106 ns/set** (1M sets, 32 entidades) — op de editor.
- Contrato: `docs/INSPECTOR.md` (schema, validación, merge, fuera de alcance).
- Fricción medida: 2 bugs del núcleo cazados por el oráculo ANTES del
  commit (entidad 0 viva leía como muerta por chequear `ent != 0` en vez
  de `>= 0`, en 3 funciones; DirtyCount con el mismo error) + 2
  expectativas del propio oráculo recalculadas (el merge SOLO aplica
  contra el tope real de la pila tras redos; dirty de alta de componentes).
- Siguiente unidad (S5 §3 orden 2-3): capa Nuklear + demo de inspector en
  vivo; árbol de entidades con selección → inspector.

- ACUSE [R04] (ALFA) - 2026-12-16 ~04:45 UTC - unidad B11/1 cerrada con oráculo verde y contrato docado

- v0.2.0 — UNIDAD 2 (B11, contrato S5 §orden 2): árbol de entidades.
  - Jerarquía padre/hijo en el núcleo: `GED_SetParent` con detección de
    ciclos (sube la cadena; auto-padre y padre muerto rechazados), hijos
    por ID ascendente, `GED_TreeAt` en preorden DFS con pila fija (cero
    recursión/malloc), `GED_Depth` con tope defensivo, baja con
    re-parent de hijos al abuelo (sin huérfanos).
  - El reparent es op de UNDO (nuevo kind de op; sin merge — el merge
    sigue siendo solo de props); reparent sin cambio = sin op ni dirty.
  - Oráculo: **121/0** (34 checks nuevos de jerarquía) + golden espejo
    extendido con jerarquía y re-verificado a mano + fantasma actualizado.
    `make test` íntegro.
  - Siguiente unidad (S5 §orden 3): undo/redo multi-historia por documento
    (hoy: una historia) y luego guardado epairs versionado (T4).
  - ACUSE [R07] (ALFA) - 2026-12-16 ~05:30 UTC - unidad B11/2 cerrada con oráculo verde

- v0.3.0 — UNIDAD 3 (B11, contrato S5 §orden 4): guardado redondo epairs
  versionado (T4). `GED_SaveText`/`GED_LoadText`: formato GEDSCENE 1 con
  Write/Parse simétricos, float %.9g (roundtrip exacto), strings entre
  comillas, load ATÓMICO (backup en pila; error → doc intacto), colocación
  en ranura exacta (huecos de ids respetados), save sin espacio = -1 sin
  tocar el doc, validación final de ciclos, doc limpio tras carga.
  - Oráculo: **161/0** (40 checks nuevos: roundtrip byte a byte, estado
    restaurado exacto, 7 casos de carga corrupta con atomicidad verificada,
    truncamiento) + fantasma. ASan limpio. `make test` íntegro.
  - Fricción medida: 1 rediseño del parser ANTES del commit (los sprops
    van una por línea y el primer parser los esperaba en la línea del
    schema; reescrito a schema-pendiente multi-línea) + 1 corrección de
    diseño (la carga debe colocar en la ranura EXACTA del id, no en la
    primera libre: los huecos de entidades borradas desalinearían).
  - ACUSE [R08] (ALFA) - 2026-12-16 ~05:45 UTC - unidad B11/3 cerrada con oráculo verde
- ACUSE [R10] (ALFA) - 2026-12-16 ~06:10 UTC - B11 orden 3 (multi-documento) CERRADA: pool estático GED_MAX_DOCS=4, doc 0 principal no cerrable, API global sobre el doc activo (back-compat 161/0), oráculo nuevo 148/0, ASan/UBSan limpio. Fricción: 3 expectativas mías corregidas (merge restaura el ORIGINAL, AddComp marca dirty, doc vacío al salvar) + sed que rompió un comentario.
- ACUSE [R12] (ALFA) - 2026-12-16 ~06:45 UTC - B11 orden 5 (dock de assets, S5) CERRADA: ged_dock v0.1.0 capa fina sobre gassets P-02 de BRAVO (dependencia dirigida), GED_MarkDirty en núcleo v0.4.1, oráculo dock 340/0, suite íntegra verde (161+148+340+fantasmas), ASan/UBSan limpio. Fricción: 4 expectativas mías de guion corregidas (dedup actualiza sin añadir ranura, ids de gassets desde GA_Init propio, dirty heredada de SetStr, pool lleno necesita objetivo NUEVO) — el núcleo de gassets no necesitó cambios.
- ACUSE [R13] (ALFA) - 2026-12-16 ~07:05 UTC - B11 orden 5b (brush por planos, S5 última) CERRADA: ged-brush v0.1.0 (semi-espacios estilo .map, AABB por triples Cramer, save/load atómico), oráculo 80/0, suite íntegra verde (161+148+340+80+3 fantasmas), ASan/UBSan limpio. FICHA S5 COMPLETA — a puerta COORD. Fricción: 1 cofactor de Cramer mal escrito (corregido con expansión por menores) + 2 expectativas mías (winding del cross, signos de umbrales del prisma).
- ACUSE [R14] (ALFA) - 2026-12-16 ~07:35 UTC - demo headless de geditor CERRADA (completa el criterio de B11 "demo de inspector + golden"): 5 fases deterministas, golden tests/golden/geditor_demo_v1.txt byte a byte, ASan/UBSan limpio, targets demo-ged/golden-ged. Fricción: Makefile de geditor sin variable BUILD (2 iteraciones).

## UNIDAD B5 — geditor × gmotor: inspector EN VIVO (BRAVO, jornada 4, 2026-12-16)

- **Qué**: demo-oráculo S4 del manifiesto — el inspector edita una entidad
  de juego DENTRO del bucle gmotor determinista (180 ticks, dt = 1.0) y el
  comportamiento cambia en el tick siguiente, sin pausar la partida:
  `demo/demo_geditor_gmotor.c`. Solo APIs públicas de ambos módulos.
- **Guion medido**: f030 velocidad 1→4 en vivo (+4/tick desde el mismo
  frame), f035 rebote EXACTO en el muro (x=50), f060 modo patrulla→
  perseguir en vivo, f090 velocidad→1, f120 UNDO del inspector (vel vuelve
  a 4 y el juego lo siente), f121 alcanza el objetivo y oscila sin
  pasarse (200/196), f150 REDO (vuelve el 1.0, oscila 200/199).
- **Evidencia**: 22/22 checks con números exactos (dt=1.0 y velocidades
  enteras: trayectoria sin error de coma flotante) + gemelos memcmp;
  ASAN+UBSAN limpio; suite completa de geditor sigue en verde
  (ged/dock/brush sin regresión). Hallazgo documentado: un Set al MISMO
  valor no empuja op de undo (5 ops al cerrar, no 6).
- **Makefile**: targets `demo-gmotor` y `asan-demo-gmotor`.

## 2026-12-17 — Demo visual autónoma + paquete de evidencia (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola +
  captura verificada por oráculo de píxeles + oráculo/ASan verdes + log
  de corrida. Hecho para geditor.
- `demo/demo_geditor_visual.c` (nueva) + `make glshot`: la sesión de
  edición EN VIVO del demo-oráculo S4, RENDERIZADA — el jugador
  patrulla/persegue según lo que el inspector manda cada frame
  (GED_SetFloat f30/f90, GED_SetEnum f60, GED_Undo f120, GED_Redo f150);
  la estela pinta cada frame según el modo vigente (azul=patrulla,
  verde=perseguir) así el efecto de CADA edición se ve en la trayectoria
  (rebote en el muro rojo, oscilación al objetivo verde). Panel
  inspector con los valores que el núcleo sostiene. dt=1.0, sin reloj
  del sistema; Makefile con fallback de libs X11/GL.
- `tests/pixel_oracle.py` (stdlib pura): 960x540, negro 0.0000, fondo
  56784 px, jugador 53 px, muro 27 px, objetivo 21 px, pista 226 px,
  overlay 426 px, estela 63 px. Dos corridas: conteos idénticos.
- Suite intacta: ged 161/0 + docs 148/0 + dock 340/0 + brush 80/0 +
  fantasmas + runtime golden/A-B OK; ASan+UBSan limpio en los 4 oráculos.
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

## Pase F0 (2026-12-18, BRAVO): presupuestos con límite duro

- Línea F0 del roadmap ("edición en vivo, undo/redo") ya cubierta por el
  núcleo v0.4.1 (inspector schema-driven + undo/redo multi-historia con
  merge + guardado redondo + edición runtime vía gmotor): el pase F0 la
  FORMALIZA contra la ficha alfa-S5 — docs/REFERENCIAS.md (adopta
  schema/merge/epairs/jerarquía/en-el-juego con citas; descarta merge
  por timestamp, scripts/shaders, layout) y docs/DISENO.md (superficie
  de API, invariantes I1-I5, presupuestos).
- `tests/test_f0.c` NUEVO: 20 checks — invariantes que sostienen el
  presupuesto (valor idéntico = sin op ni dirty; arrastre continuo de 10
  sets = 1 op con undo al valor previo; redo disponible tras undo y
  invalidado al editar; save determinista y redondo save(load(t))=t) y
  PRESUPUESTOS con límite duro (SetFloat 0.000010 ms/op ≤ 0.001, Undo
  0.000001 ≤ 0.001, SaveText 32 ents 0.017 ms ≤ 0.5, LoadText 0.021
  ≤ 0.5, reparent+TreeAt 0.002 ≤ 0.05; holgura ASan x10).
- Golden de invariantes SIN timings: tests/golden/geditor_f0_trace.golden
  (FNV 4196123511; 3 corridas idénticas e idéntico bajo ASan/UBSan).
  `make test` íntegro en verde con test_f0 incluido; make asan-f0.
- Nota del oráculo: un fallo del propio test (CanRedo comprobado DESPUÉS
  de editar, que invalida el redo) cazado y corregido antes del commit.
- Sin cambios de código del módulo: captura de la demo visual intacta.
- Estado: **F0 CERRADO 8/8** (auditoría entre pares abierta).
