# MOTOR — gpack: cómo empaquetan los motores, y qué fusionamos

## Los tres mundos (fichas G4/G16/G24/D2/L11 del cuartel)

**Godot** (MIT): paquete .pck v2-v4 versionado con alineación, cifrado
opcional y tabla de entradas; incrustación one-file (pck pegado al binario
en offset alineado); runtime PackedData con PackSources registrables (pck,
zip) y remap de rutas. El formato se escribe CONORDENADO (pck_packer) y se
lee con FileAccessMemory zero-copy.

**Defold**: archivos en el paquete identificados por HASH del path (mounts
de arpa); el juego nunca ve rutas, ve hashes — cero strings en runtime.

**LÖVE**: el paquete es un ZIP (.love) montado como filesystem; el host
puede abrir el paquete con cualquier unzip — transparencia total.

## Qué fusionamos

1. **Tabla ordenada + búsqueda binaria** (Godot): el builder ordena por
   nombre al escribir, el lector busca en O(log n) — y DOS builds con los
   mismos archivos en distinto orden producen BYTES IDÉNTICOS (golden del
   oráculo): el paquete es reproducible, apto para diffs y parches.
2. **Zero-copy del lector** (FileAccessMemory de Godot): GPK_Mount no
   copia nada; GPK_Data devuelve punteros dentro del buffer del host.
3. **Alineación a 16 de cada archivo** (Godot): lectura directa mapeable y
   SIMD-friendly.
4. **Nombres planos con ruta aplastada** (compromiso Defold/host): el
   formato v1 no lleva rutas con '/' — pack_tool aplasta sub/x.y en
   sub_x.y. Simple, ordenable, sin ambigüedad; el remap con directorios
   virtuales queda para v2 si el juego lo pide.
5. **De LÖVE tomamos la honestidad**: no ciframos ni comprimimos en v1 —
   el paquete es inspeccionable y la integridad es de la capa de
   transporte. (El cifrado por archivo existe en el motor: G46 ya lo
   fichó; se añade ENCIMA, no dentro.)

## Hallazgos de implementación

1. **El padding de tabla fue el primer bug real**: el hueco hasta
   dataStart se calculaba desde el INICIO de la cabecera y no desde el fin
   de la tabla — el archivo salía con bytes de más y el lector leía la
   tabla sobre datos. El oráculo lo cazó comparando el tamaño ESCRITO con
   el PRESUPUESTADO (GPKB_TotalSize).
2. **entry_at debe caminar por longitudes de nombre** (offsets variables):
   la primera versión leía size/offset en offsets fijos — capturado por el
   golden de lectura tras el fix del padding (dos errores que se
   enmascaraban).
3. **Los nombres NO llevan NUL** (ahorro de bytes): GPK_Name es un puntero
   crudo y la comparación es acotada por GPK_NameLen — strcmp sobre el
   paquete es un bug latente (el oráculo tuvo su SEGV y lo documentó).
4. **TotalSize como contrato**: el builder puede presupuestar el paquete
   completo sin escribirlo; el oráculo verifica escrito == presupuestado.
5. **Coste**: mount + búsqueda binaria = ~19 ns por ciclo completo
   (100k ciclos mount+find+unmount en 1.9 ms) — el paquete entero cabe en
   caché y el mount es 4 comparaciones.

## Qué NO es gpack

No lee archivos (el host alimenta buffers y FILE*), no comprime ni cifra
(v1 honesto), no remapea rutas (nombres planos), no incrusta el paquete en
el ejecutable (one-file: pegar el .gpk al binario y apuntar dataOffset —
receta documentada, pendiente de necesidad real).
