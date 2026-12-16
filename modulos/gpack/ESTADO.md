# ESTADO — ProtoLab/gpack (módulo 25, P-11 Empaquetado)

## v0.1.0 — B6 (BACKLOG): formato GPK1 + pack_tool + lector (2026-12-16)

**Qué**: empaquetado del juego en C99 — formato GPK1 (magic/version/count/
dataOffset + tabla ordenada por nombre con nombre plano, size, offset +
blob con archivos alineados a 16), builder in-memory determinista (qsort
por nombre; dos builds con igual contenido = bytes idénticos), lector
zero-copy con búsqueda binaria acotada (nombres sin NUL + NameLen),
presupuesto exacto de tamaño (GPKB_TotalSize), y herramienta pack_tool
(POSIX, recursiva, aplasta rutas sub/x.y -> sub_x.y).

**Bugs cazados por el oráculo (corregidos en el núcleo)**:
1. Padding de tabla calculado desde la cabecera en vez de desde el fin de
   la tabla: el archivo crecía de más y el lector desalineaba.
2. entry_at leía size/offset en offsets fijos, ignorando la longitud del
   nombre (layout real: nameLen, nombre, size, offset).
3. Fotos del oráculo con padding sin inicializar (memcmp no determinista).

**Evidencia**:
- Oráculo **50/50** checks, limpio bajo ASAN+UBSAN (incluye paquete
  truncado a mitad del blob: mount ok y dato fuera del buffer => NULL sin
  crash, magic/versión malos, nombres de 300 chars, duplicados rechazados).
- Demo **6/6**: export de 3 recursos (4144 bytes, tamaño escrito ==
  presupuestado), carga con contenido íntegro, orden binario verificado,
  hot-swap de parche (config v2), magic corrupto rechazado, 100k ciclos
  mount+find+unmount en 1.9 ms.
- Herramienta probada end-to-end: directorio con subdirectorio -> .gpk ->
  test de carga externo que encuentra sub_b.txt (TEST_DE_CARGA_OK).
- Fusión documentada de Godot G4/G16/G24, Defold D2, LÖVE L11. Sin GPL:
  cero código externo.

**Pendiente**: cifrado por archivo (sobre G46), compresión por archivo
(sobre G47), remap de directorios virtuales, one-file (pegar al binario).
