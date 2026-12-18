# ESTADO — ProtoLab/gtiles (módulo 24, P-10 Tilemaps)

## v0.1.0 — B5 (BACKLOG): capas + renderer + colisiones + autotile (2026-12-16)

**Qué**: tilemaps en C99 puro — hasta 8 capas de celdas índice+máscara
(flip H/V, rot90) sobre arrays planos, tileset de una fuente de atlas
(margin/spacing/grid) con custom data, solid/one-way, terreno con patrones
de 8 vecinos y autotile por consulta (empate: índice menor; fuera del mapa
casa), animación por tile (frames+fps resueltos en el cull por tiempo
inyectado), renderer por quads con culling por cámara en orden fila-fila,
colisiones por rect (SolidRect + QuerySolids con AABBs), y rebatch por
regiones sucias de 32×32 (bitmask por capa).

**Bugs cazados por el oráculo y la demo (corregidos)**:
1. Autotile: la puntuación de patrón comparaba máscaras sin popcount (un
   pattern con más bits no era "mejor") — corregido con popcount de bits
   iguales.
2. Demo del jugador: aterrizaba en la plataforma flotante (fila 34), no en
   el suelo — expectativa corregida; y se añadió velocidad terminal (480
   px/s) para eliminar tunneling (el paso debe ser < 1 tile).
3. Rect que TERMINA en el borde de un tile: el -0.001 del límite evita
   colisiones fantasma con la fila siguiente.

**Evidencia**:
- Oráculo **93/93** checks, limpio bajo ASAN+UBSAN (incluye cull con cámara
  fuera del mapa y negativa, buffer corto truncado sin desbordar, capas
  inválidas, tiles no definidos, determinismo memcmp de quads entre mundos
  gemelos).
- Demo **8/8**: mapa de plataformas 256×64 con foso, autotile de coronación
  (>200 celdas), agua animada 6×2 con frame exacto por tiempo, paseo de
  cámara de 60 frames con checksum idéntico al repetirlo, jugador que cae y
  aterriza en py exacto (530.0), one-way consultable, regiones sucias
  (editar 1 celda = 1 región), cull completo del mapa 0.011 ms.
- Fusión documentada de Godot G3 / Defold D3 / Phaser PH1 (fichas del
  cuartel). Sin GPL: cero código externo.

**Pendiente**: poligonales de física por tile (cuando gphys las pida),
orientaciones isométrica/hex (estrategias de Phaser), loader de Tiled JSON.

- B28 (BRAVO, jornada 1): golden GTLD1.
  - tests/gen_golden_gtld.c (mundo fijo con los 3 tipos de tile: sólido,
    one-way, animado con 2 frames) genera el blob de referencia
    tests/golden/gtld1_v1.bin (2520 bytes, determinista: dos corridas
    distintas = idénticas). Target `golden` en el Makefile: regenera y
    cmp byte a byte — si falla, el formato cambió y debe documentarse.

- v0.3.0 — B25 (BRAVO, jornada 1): serialización GTLD1 (guardar/cargar
  mundo completo).
  - `GTL_Save(w, buf, cap, sizeOut)` / `GTL_Load(w, buf, size)`: formato
    GTLD1 little-endian sin padding — cabecera de 27 bytes (magic "TLD1",
    mapW/mapH/layerCount, texId, geometría del atlas, tileCount),
    definiciones del tileset (solo las usadas, 31 bytes/tile con los 8
    frames de animación) y celdas tile+máscara (3 bytes) por capa, fila a
    fila. GTL_Load exige la MISMA config (mapW/mapH/layerCount) y
    sobreescribe tileset y celdas; deja las regiones limpias
    (cargado = sin suciedad). Códigos: 0 ok, -1 args/size < 27, -2 buffer
    pequeño (con tamaño pedido en sizeOut), -3 formato/config/truncado.
  - Bugs cazados por el oráculo y ASAN (corregidos en el camino):
    1. Tamaño por definición mal calculado (29 vs 31 bytes reales): el
       guardado desbordaba el buffer del llamador — caught por SEGV de
       ASAN; ahora la fórmula es única para save y load.
    2. If de validación de defs redundante/mal escrito en GTL_Load —
       eliminado, queda el check de longitud exacto.
  - Oráculo 128/128 (antes 105): gemelos memcmp byte a byte,
    save→modificar→load→celdas restauradas y dirty limpia, config distinta
    -3, buffer pequeño -2 con sizeOut, truncado -3, size < 27 -1, magic
    inválido -3, defensiva NULL. ASAN+UBSAN limpio. Demo 10/10 (fase 10:
    mapa salvado, vandalizado y recargado, 2489 bytes).
- v0.2.0 — B21 (BRAVO, jornada 1): movimiento de caja por ejes.
  - `GTL_MoveBox(w, layer, rect, dx, dy, outX, outY)`: resolución POR EJES
    determinista (primero X, luego Y), ejes bloqueados en el retorno
    (GTL_BLOCK_X/Y), posición final sin penetrar; no recorta al mapa;
    one-way NO bloquea (el aterrizaje filtrado es decisión del host).
  - `GTL_OneWayRect`: solapamiento de tiles one-way con un rect.
  - Oráculo 105/105 (antes 93), ASAN+UBSAN limpio, demo fase 9 (cajón que
    se desliza hasta el muro y cae al suelo).
  - Nota de diseño descubierta: GTL_SetSolid exige solid=true para oneWay
    (una plataforma one-way siempre es sólida); MoveBox bloquea contra
    ella y el host filtra por dirección.
- v0.4.0 — M2-2 (BRAVO, jornada 2): cargador JSON Tiled real.
  - `src/gtiles_tiled.c` + `GTL_FromTiledJson(texto, len, err, errcap)`:
    parseador JSON mínimo C99 (sin dependencias) para el subconjunto que
    emite Tiled al exportar (map/tilelayer/tileset + properties). Gids con
    bits de flip mapeados a GTL_FLIP_H/V/ROT90; tiles locales creados
    perezosamente con coords de atlas calculadas (margin/spacing/columns);
    propiedades "solid"/"oneway" → GTL_SetSolid. Solo el PRIMER tileset
    (contrato: una textura por mundo); objectgroup/imagelayer descartados.
    Sin I/O: el host pasa el texto (estilo gassets/gsave). Errores por
    cadena, jamás exit. Hallos: Tiled escribe claves ordenadas
    alfabéticamente ("layers" ANTES que "width") → las capas se difieren
    con sus gids y se validan al final; las properties llegan antes de que
    existan los tiles → se difieren y se aplican tras el volcado.
  - Fixture real de Tiled: tests/fixtures/tiled_plataformas.json (20x10,
    2 capas: suelo sólido en fila 9, bloque con FLIP H en (6..8,4),
    sólidos sueltos en (2,7)/(12,7), one-way en (4..6,3)).
  - Oráculo +47: test_gtiles_tiled (47/47) — carga, atlas coords, props,
    flip preservado, one-way, SolidRect, MoveBox con barrido del host
    (aterrizaje y=128 exacto), determinismo (dos cargas → GTLD1 byte a
    byte), errores (NULL/truncado/no-objeto/sin tileset). Total 175 checks.
    ASAN+UBSAN limpio. Demo 10/10 y golden GTLD1 intactos.

## 2026-12-17 — Demo visual autónoma + paquete de evidencia (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola +
  captura verificada por oráculo de píxeles + presupuesto en README +
  oráculo/ASan verdes + log de corrida. Hecho para gtiles.
- `demo/demo_gtiles_visual.c` (nueva) + `make glshot`: el mapa de la
  demo headless de 10 fases RENDERIZADO — suelo de tierra con coronación
  de hierba por autotile (GTL_Autotile), plataforma flotante, foso con
  agua animada (frames resueltos por tiempo inyectado en GTL_Cull) y
  jugador apoyado (GTL_SolidRect); cada quad del cull se pinta por tile
  (el módulo decide qué y dónde, la capa solo pinta). Cámara en paseo
  lineal determinista, paso fijo 60 Hz, `--shot` tras EndDrawing.
- Makefile: fallback de libs X11/GL cuando X11ROOT no existe; target
  glshot con RAYLIB_HOME (raylib 6 real, GL 3.3 software / llvmpipe).
- `tests/pixel_oracle.py` (stdlib pura): 960x540, negro 0.0000, fondo
  51965 px, tierra 2880 px, hierba 2109 px, agua 320 px, jugador 16 px,
  overlay 96 px. Dos corridas: conteos idénticos.
- Hallazgo del oráculo: el primer intento FALLÓ — el jugador quedaba
  fuera de la vista al final del paseo (la captura es del último frame).
  Reubicado a x=34 tiles (visible en todo el paseo). El oráculo cazó un
  error de composición que ningún check headless podía ver.
- Suite intacta: oráculo 128/128 + Tiled 47/47, golden GTLD1 byte a
  byte, demo headless 10/10, ASan+UBSan limpio. Presupuesto: cull
  completo 0.011 ms (README).
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

## v0.5.0 — pase F0 (2026-12-18, BRAVO): culling, capas, autotiling

Cierre de la línea F0 del roadmap ("culling de tiles, capas animadas,
autotiling") adoptando los extras de las fichas D3 (Defold), G3 (Godot) y
PH1 (Phaser). Todo ADITIVO: campos al final de GTLTile/GTLWorld, la
captura por defecto queda pixel a pixel igual (md5 verificado), golden
GTLD1 y los 175 checks previos intactos.

- **Visibilidad por capa** (D3: "capas... con visibilidad conmutable"):
  `GTL_SetLayerVisible` con máscara de 8 bits en el mundo; cull de capa
  invisible = 0 sin recorrer; la máscara es del mundo (persiste tras
  Save/Load, no viaja en GTLD1).
- **Cull padding** (PH1: "padding configurable (cullPaddingX/Y)"):
  `GTL_SetCullPad(padX, padY)` agranda el rango de tiles del cull por
  lado; 0 por defecto = quads idénticos a v0.4 (I1 verificado con memcmp);
  nunca emite quads fuera del mapa; truncado por max intacto.
- **Autotile por wang-ids** (PH1: "leer wang-ids por tile da autotiling
  SIN inventar formato propio"; G3: autotile por CONSULTA): 8 colores de
  peering por tile (0 = sin requisito). El color exigido en el bit i es
  el que el vecino colocado exige en el bit opuesto (i+4)%8; vecino
  vacío/fuera del mapa = color 0 exacto (un candidato que exija color
  ahí NO vale); vecino sin wang = no restringe. Gana el candidato con
  más restricciones satisfechas, empate = índice menor. Celda sin
  candidato no se toca. Hallazgo del oráculo: el mapa 64x64 lleno de
  wang deja 128 celdas sin pintar (los bordes E/O exigen color hacia
  fuera del mapa) — comportamiento documentado, no bug.
- **WeightedRandomize** (PH1): xorshift32 con estado DEL HOST
  (*rngInOut): la aleatoriedad entra por parámetro — regla de
  determinismo. Réplica exacta del algoritmo verificada celda a celda en
  el oráculo; pesos 0 nunca aparecen; misma semilla = mapa idéntico.
- **Oráculo test_f0**: 49 checks + golden de traza FNV 3653025949
  (3 corridas idénticas, idéntico bajo ASan/UBSan). Presupuestos con
  límite duro (ASan x10): cull vista 960x540 x2 = 0.007 ms (≤ 0.05),
  cull mapa completo = 0.062 ms (≤ 0.10), pad 2 = 0.004 ms (≤ 0.10),
  autotileWang 64x64 = 0.128 ms (≤ 2.0), weighted 64x64 = 0.070 ms
  (≤ 1.0). Suite completa: 128 + 47 + 49 = 224 checks, 0 fallos;
  demo headless 10/10; golden GTLD1 byte a byte.
- **Demo --wang**: lago 10x4 resuelto por AutotileWang (centro + 4
  bordes + 4 esquinas wang) y rocas por WeightedRandomize (pesos 1:3,
  rng 20261218) en el suelo visible del paseo; captura por defecto
  SIN CAMBIOS (md5 657e2dd5b7edef4699cec01f815c7192); captura_wang.png
  con 3 corridas idénticas, oráculo de píxeles PIXEL_ORACLE_OK+WANG
  (lago=1188, roca=258 muestras).
- Estado: **F0 CERRADO 8/8** (auditoría entre pares abierta). Queda para
  el techo: vecindario 16-bit iso/hex (G3), caras interesantes para
  gphys (PH1), wangsets dentro del loader Tiled JSON.
