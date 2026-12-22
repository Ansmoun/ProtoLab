# INSPECTOR — contrato S5 del núcleo de geditor (P-06)

Documento de contrato de la unidad v0.1.0 (ficha alfa-S5, cuartel Central-).
Lee `src/ged.h` (API completa). Este núcleo es lo que la capa Nuklear
(siguiente unidad) leerá y escribirá.

## 1. Qué decide este núcleo

El INSPECTOR de escena en vivo (época Cube/Sauerbraten: editar el juego
corriendo). Tres piezas: schema de componentes, entidades con valores, y
edición validada con undo/redo. C99 puro, cero malloc, cero relojes.

## 2. Inspector por SCHEMA, no property-list dinámica (S5 §2, Godot G3)

El widget genérico de Godot se dirige por la lista de propiedades del
objeto; aquí lo dirige el SCHEMA del componente, registrado antes de
editar: `GED_RegisterSchema` con props tipadas (INT/FLOAT/BOOL/ENUM/STR —
el STR es el id de recurso para gassets). El schema es un DATO inmutable:
la capa Nuklear dibuja un widget por tipo sin conocer componentes.
ENUM lleva tabla de nombres (índice validado 0..enum_count-1).

## 3. Entidades y componentes

- Ids estables por ranura: quitar libera la ranura y el siguiente alta la
  reutiliza (el id NO es un contador de generación en v0.1: documentado).
- Componentes por entidad: orden de alta, sin duplicados, presupuesto
  fijo (128 entidades, 8 componentes/entidad, 8 props/componente).
- Defaults = 0. Añadir componente marca dirty (cambia el documento).

## 4. Edición validada

`GED_SetX` valida: entidad viva, componente presente, propiedad
existente, tipo coincidente, enum en rango, str con truncamiento seguro.
- Valor INVÁLIDO → false, sin cambio de estado.
- Valor VÁLIDO e IGUAL → true, sin op ni dirty (Godot: no-op no ensucia).
- Valor VÁLIDO y DISTINTO → op de undo + dirty.

## 5. Undo/redo con merge determinista (S5 §2, Godot G3)

Una historia por documento (multi-historia por documento abierto llega
con el multi-documento). MERGE: si el TOPE de la pila es la MISMA
(entidad, componente, propiedad), la op existente toma el nuevo valor en
lugar de apilar — el arrastre continuo de un slider es UNA operación que
deshace al valor previo al arrastre. Sin timestamps: merge por objetivo
contiguo, reproducible byte a byte. Editar tras undo invalida el redo
(semántica estándar). Presupuesto: 256 ops (cae la más vieja).

## 6. Dirty y guardado redondo (T4)

`GED_Dirty(ent)` / `GED_DirtyCount` / `GED_ClearDirty`: el guardado por
epairs versionados (T4, gworld) llegará como unidad propia; el núcleo ya
deja el flag por entidad listo para el save selectivo.

## 7. Coste y verificación

- Coste medido: **106 ns/set** (1M sets sobre 32 entidades; op de editor,
  no de frame). Cero malloc por operación.
- Oráculo `../../../test/geditor/test_ged.c` (**84 checks**): schemas inválidos, ids de
  ranura, duplicados, defaults, validación completa (prop/tipo/rango),
  no-op sin op, merge de arrastre (3 ediciones = 1 op, undo al valor
  previo al arrastre), no-merge entre props distintas, invalidación de
  redo, selección, dirty, y ESPEJO GOLDEN de una sesión completa
  (`../../../test/geditor/golden/geditor_inspector_trace.golden`; regenerar con
  `-DGED_GEN_GOLDEN` solo ante cambio de contrato).
- Fantasma `../../../test/geditor/ghost.c` con `-DGED_DISABLED`. `make test` = ambos.

## 8. Qué NO entra en v0.1.0 (S5 §3 y orden de construcción)

- Capa Nuklear + demo de ventana (siguiente unidad del contrato S5).
- Árbol de entidades con padres (la entidad de v0.1 es plana; el campo
  de jerarquía llega con gworld P-01), dock de assets, brush por planos.
- Multi-documento, layout persistente, editor de scripts/shaders.

## 10. Jerarquía (v0.2.0, S5 §orden 2)

`GED_SetParent(ent, padre)` con validación completa: entidad y padre vivos
(-1 = raíz) y SIN ciclos (sube la cadena del padre propuesto; auto-padre
rechazado). Los hijos se enumeran por ID ASCENDENTE (determinista);
`GED_TreeAt` recorre el subárbol en PREORDEN DFS con pila fija (sin
recursión, sin malloc). Quitar una entidad re-parenta sus hijos a su
abuelo (sin huérfanos colgantes); la BAJA no es undoable en v0.2
(documentado). El reparent SÍ es op de undo (sin merge: cada reparent es
una operación; el merge sigue siendo solo de props). Reparent sin cambio
= válido sin op ni dirty. Depth con tope defensivo de GED_MAX_ENTITIES.

## 11. Guardado redondo epairs versionado (v0.3.0, S5 §orden 4, T4)

Formato texto `GEDSCENE 1`, Write/Parse SIMÉTRICOS (toda línea que Write
emite, Parse la lee): schema/sprop (con nombres de enum), entity "nombre",
parent, comp, sval (float con %.9g → roundtrip EXACTO de float; str entre
comillas; enum por índice). Reglas T4 heredadas:
- **El schema manda**: registro desconocido, schema sin props, tipo
  desconocido → carga rechazada.
- **Load ATÓMICO**: backup del documento en pila; CUALQUIER error ( versión,
  id duplicado, padre muerto, ciclo de parent, truncamiento) deja el doc
  EXACTO como estaba. Carga exitosa = reemplazo total + doc limpio
  (dirty 0, undo/redo vacíos) + colocación en la ranura EXACTA del id
  guardado (los huecos de ids borrados se respetan).
- **Save no destructivo**: sin espacio devuelve -1 y el doc queda intacto
  (semántica del dump binario de gconf).
- Validación final de ciclos de parent tras la carga (defensa en
  profundidad; SetParent ya los impide en edición).

## 12. Multi-documento (v0.4.0, B11 §orden 3)

Pool estático de `GED_MAX_DOCS` documentos (4 por defecto, configurable).
Cada documento es un `GED_State` completo: entidades, schemas, valores,
undo/redo, selección y dirty son POR documento.

- El documento 0 es el PRINCIPAL: existe desde el arranque y no se cierra
  (`GED_DocClose(0)` = false). `GED_DocCount()` nunca baja de 1.
- `GED_DocOpen()` abre la ranura libre más baja (determinista), la deja
  LIMPIA (sin schemas, sin entidades, historias vacías) y la ACTIVA;
  devuelve su handle o -1 si el pool está lleno (el activo no cambia).
- Toda la API global (entidades, schemas, edición, undo/redo, save/load,
  selección, dirty) opera sobre el documento ACTIVO: compatibilidad total
  con el código de v0.1.0-v0.3.0 (un solo documento = el principal).
- `GED_DocClose(doc)` libera la ranura; si era el activo, vuelve al 0.
  Cerrar un documento descarta su historia de undo (semántica de editor).
- Los schemas son POR documento: cada doc registra los suyos. `GED_LoadText`
  reemplaza los schemas del documento ACTIVO (carga atómica, sin tocar
  los demás).
- `GED_Init()` reinicia SOLO el documento activo.
- El merge de arrastre no cruza entre documentos: el objetivo (ent, schema,
  prop) se compara dentro de la historia del doc activo.
- Coste: ~0,35 MB estáticos por documento (BSS, cero malloc en runtime).

Verificación: oráculo multi-doc (148 checks) + oráculo histórico (161)
+ modo fantasma, todos verdes con ASan/UBSan limpio.

## 13. Dock de assets (v0.4.1 + ged-dock v0.1.0, S5 §orden 5)

Capa fina `ged_dock.h` / `ged_dock_core.c` que enlaza las propiedades STR
del inspector con gassets (P-02). Dependencia DIRIGIDA: geditor → gassets
(el dock llama a GA_*; gassets no sabe que geditor existe).

- `GED_DockBind(ent, schema, prop, asset_name)`: valida entidad viva,
  componente presente, propiedad STR y asset registrado; guarda
  (objetivo → asset, versión vista). Re-bind del mismo objetivo ACTUALIZA
  en su sitio (mismo id, sin duplicado). Pool estático `GED_DOCK_MAX`
  (64 por defecto), id = ranura (estable), sin malloc.
- `GED_DockSync()`: recorre los bindings en orden de id; si la versión
  de gassets cambió (recarga del HOST), actualiza la versión, marca la
  entidad dirty vía `GED_MarkDirty` (nuevo en el núcleo v0.4.1: para
  capas externas que detectan cambios fuera de un Set) y cuenta.
  Bindings de entidades muertas o assets fuera se IGNORAN (sin crash).
- El binding apunta al documento ACTIVO: cambiar de doc aísla el sync.
- `GED_DockUnbind` libera la ranura (reuso por la más baja);
  `GED_DockCount` / `GED_DockAt` para la futura capa Nuklear.
- Compile-out: `-DGED_DOCK_DISABLED` (fantasma propio).

Verificación: oráculo dock 340/0 + oráculo histórico 161/0 + multi-doc
148/0 + fantasmas (ged y dock), ASan/UBSan limpio.

## 14. Brush por planos (ged-brush v0.1.0, S5 §orden 5, última)

Primitiva de autoría estilo .map de la época (Quake/TrenchBroom: concepto
citado, sin transcripción): brush = intersección CONVEXA de semi-espacios;
plano con normal EXTERIOR n y umbral d, interior = { x : n·x <= d }.

- `GED_BrushPlaneN(n, d)`: normal NO normalizada (queda como venga);
  normal nula = rechazo. `GED_BrushPlane3p(p0,p1,p2)`: estilo .map,
  normal = cross(p1-p0, p2-p0) — el autor ordena la winding para que
  quede exterior; colineales = rechazo. Techo `GED_BRUSH_MAX_PLANES` (8).
- `GED_BrushAABB(mn, mx)`: vértices = TODOS los triples de planos
  (Cramer 3x3, O(n³) ≤ 56 triples, cero malloc) que satisfacen todos los
  semi-espacios (eps fijo 1e-4); false si el brush no tiene volumen
  (< 4 planos o ningún vértice finito).
- `GED_BrushSave/Load`: epair de texto "BRUSH 1 / p nx ny nz d" (notación
  %g); Load ATÓMICO (respaldo en pila, error → brush intacto); roundtrip
  byte a byte verificado.
- Compile-out: `-DGED_BRUSH_DISABLED` (fantasma propio).

Verificación: oráculo brush 80/0 (cubos axiales exactos, prisma 2x1x3,
cap de planos, dependientes, save/load) + fantasmas, ASan/UBSan limpio.
Con esto la ficha S5 queda COMPLETA: inspector + jerarquía + multi-doc +
save epairs + dock de assets + brush por planos.

## 15. Demo headless de la sesión de edición

`build/demo_geditor` (o `make demo-ged`): una sesión en 5 fases
deterministas — documento (schema+2 entidades+selección), edición con
arrastre (3 sets = 1 op), undo/redo, save/load con roundtrip byte a
byte, y dock de assets con sync de recarga + brush por planos con
AABB. Captura dorada: `../../../test/geditor/golden/geditor_demo_v1.txt`
(`make golden-ged` la regenera solo ante cambio de contrato).
