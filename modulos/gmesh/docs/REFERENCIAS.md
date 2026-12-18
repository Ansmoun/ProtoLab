# gmesh — REFERENCIAS (puertas 1-2, unidad F1 #4 del catálogo §6.10)

Unidad: **formatos de vértice declarativos (P/N/UV/T/color), index buffers
(16/32 bits), 3 LODs, carga glb**. Notas del catálogo (compresión de
vértice, cache de draw) quedan FUERA de esta unidad — descarte al final.

## Qué adoptamos (fichas cuartel, con citas)

**Defold D27 `bravo-D27-buffer.md` — declaración de streams.**
`StreamDeclaration{m_Name (dmhash_t), m_Type (uint8..float32, 9 tipos),
m_Count, m_Flags}` (dmsdk/buffer.h:65-74) y layout `CalcStructSize`
(buffer.cpp:160): offsets acumulados interleaved, tamaño final alineado al
tipo mayor (:160-183). ADOTAMOS el mecanismo: el formato de vértice de
gmesh es un DATO (máscara de atributos) y los offsets/stride se derivan con
una función pura, nunca a mano. Errores como valores con códigos
específicos (GUARD_INVALID, STREAM_MISSING, STREAM_TYPE_MISMATCH — tabla
GetResultString :199+): ADOTADO (cada rechazo de gmesh devuelve un código
distingible, contrato claro para quien integra).
NO copiamos: single-allocation header+streams+data con guard bytes y
contexto global index-pool (gmesh usa pools fijos de la casa, sin canary).

**Filament F1 `alfa-F1-docs-materiales.md` — atributos requeridos.**
El material declara "atributos requeridos" (docs/Materials.md.html:1041-1051,
bloques material/vertex/fragment :1053-1070): el formato de vértice es
contrato declarado, no convención implícita. ADOTAMOS: la máscara de
atributos (P/N/UV/T/COLOR) es parte del handle y toda consulta la respeta;
verificación de formato en carga (un glb sin POSITION es rechazado con
código honesto). NO copiamos: bloques de shader ni modelos de shading
(eso es gmat, ya construido).

**bgfx B1 `alfa-B1-arquitectura-abstraccion.md` — handles con generaciones.**
"Recursos por handle: todos los recursos son índices de 16 bits en arrays
planos con generación (Handle alloc/free con generaciones para detectar
handles muertos)" (B1:30-32). ADOTADO: los meshes de gmesh son handles
{índice, generación}; usar un handle tras Destroy devuelve error con
generación vieja (no cuelga, no aliasing). La relectura F2 de la ficha
representa3d AB (`alfa-AB-representa3d.md:17-22`) ya marcó este ABSORBER
para los buffers generados y sugiere generación en el CHUNK del pool
transitorio y reciclaje por 60 frames (B4) — el reciclaje por frames es
de backends transitorios y NO aplica a un contenedor de meshes estáticos:
descartado aquí, vigente en quien suba a GPU.

**Irrlicht (mesh) — apunte del roadmap §6.10.** El catálogo cita
"Irrlicht (mesh)" como referencia principal. Las fichas cuartel
disponibles de Irrlicht (alfa-I1 partículas, alfa-I2 materiales
fixed-function) NO cubren mallas: se anota honestamente y se toman los dos
conceptos Irrlicht de malla que el catálogo señala — malla como contenedor
de buffer de vértices + índices por LOD (IMesh/IMeshBuffer) y selección de
LOD por distancia de cámara (IMeshSceneNode con LODDistance). Sin ficha
verificada, se implementan como contrato propio (abajo), no como cita de
API.

## Qué descartamos y por qué

- **Cache de draw / subida a GPU**: gmesh es el CONTENEDOR de datos
  (representa3d lo apunta, no lo resuelve — roadmap:90). La subida y el
  cache de draw son del backend; unidad posterior.
- **Compresión de vértice (Q16/octaedral)**: nota del catálogo para una
  unidad posterior; aquí los formatos son float32 interleaved (el diseño ya
  deja los offsets derivados por dato, la compresión se añadirá como
  variante de formato sin tocar clientes).
- **Buffers SoA (planos)**: Defold D27 es interleaved only y así lo
  copiamos — un solo layout, cero conversiones ocultas.
- **Escena/jerarquía**: gworld ya la tiene; gmesh no duplica.
- **Patches curvos y patchDef mesh de control**: T4 los deja "fuera de v1"
  (masa de mesh) — mismo veredicto aquí.

## Contrato que sale de esto (resumen; detalle en DISENO.md)

Formato = máscara de bits → stride/offsets por función pura (D27). Mesh =
handle con generación (B1) sobre pool fijo, cero malloc por operación.
Index buffer 16/32 bits con techo honesto (16 bits ⇒ ≤ 65536 vértices).
3 LODs por mesh con umbrales por distancia, selección determinista
(empate = LOD más bajo). Carga glb (contenedor glTF 2.0: cabecera 12
bytes, chunk JSON, chunk BIN — el contenedor que ganim ya lee para
.vrm/.vrma) limitada a POSITION/NORMAL/TEXCOORD_0/índices, errores como
valores. Todo el núcleo sin raylib, determinista, con golden de traza
sin timings.
