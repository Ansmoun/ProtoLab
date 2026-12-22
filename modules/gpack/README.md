# ProtoLab — gpack (módulo 25: Empaquetado del Juego, P-11)

Formato de paquete **GPK1** (cabecera versionada + tabla ordenada + blob
alineado a 16), constructor determinista y lector **zero-copy** (las
consultas devuelven punteros dentro del buffer montado). Herramienta
`pack_tool` que empaqueta un directorio en un solo archivo. C99 puro,
sin malloc por consulta.

```
src/gpack.h           API pública (builder, lector, búsqueda binaria, errores)
src/gpack_core.c      núcleo: formato GPK1, builder ordenado, lector zero-copy
tools/pack_tool.c     empaquetador de directorios (POSIX, recursivo)
../../examples/gpack/demo_gpack.c     demo de 6 fases: export -> disco -> releer -> parche
../../examples/gpack/demo_visual.c    demo visual: galería .gpk en memoria + --shot
../../test/gpack/test_gpack.c    ORÁCULO gtest: 89 checks + golden del paquete en disco
../../test/gpack/fuzz_gpack.c    fuzz gtest: 12k ops LCG + golden + presupuestos duros
../../test/gpack/pixel_oracle.py oráculo de píxeles de la demo visual (solo stdlib)
../../test/gpack/ultima_corrida.log  evidencia de la última corrida completa
docs/MOTOR.md         fusión Godot/Defold/LÖVE + hallazgos
docs/REFERENCIAS.md   puerta 1: fichas del cuartel, adopta/descarta
docs/DISENO.md        puerta 2: formato, API contrato, límites, presupuesto
ESTADO.md             log por versión
```

## En 10 líneas

```sh
make build/pack_tool
./build/pack_tool assets/ juego.gpk     # directorio -> un solo archivo
```

```c
GPKPack* p = GPK_Mount(bufferDelPaquete, tamaño);   // el host lee el archivo
int32_t i = GPK_Find(p, "mapa_principal_bin");
dibujar(GPK_Data(p, (uint32_t)i), GPK_Size(p, (uint32_t)i));  // zero-copy
GPK_Unmount(p);
```

Formato v1: `magic "GPK1" | version u32 | count u32 | dataOffset u32` +
entradas `nameLen u16 | nombre | size u32 | offset u32` (ordenadas por
nombre → búsqueda binaria) + blob con cada archivo alineado a 16.

## Compilar y verificar

```sh
make test      # oráculo gtest 89 + carga gexport 62 + fuzz 12k (gtest)
make fuzz      # fuzz determinista 12k + goldens + presupuestos (gtest)
make demo      # 6 fases; sale 0 solo si TODO pasó
make asan      # oráculo + fuzz + carga bajo ASAN+UBSAN
make export-demo  # end-to-end gexport: fixture -> paquete jugable
make glshot    # demo visual + captura + oráculo de píxeles (ver abajo)
```

## Demo visual (protocolo de madurez)

`../../examples/gpack/demo_visual.c` monta UN `.gpk` GPK2 construido en memoria (8
entradas: 6 texturas RGBA 96×96 procedurales + 2 etiquetas de texto),
lo verifica (`GPK_Verify`) y pinta la galería leyendo cada asset POR
ID del paquete (`GPK_Find` + `GPK_Data`, zero-copy): un mosaico 12×12
de `DrawRectangle` por textura (rlsw no rasteriza quads con textura
RGBA). HUD con GPK_Count, bytes presupuestados y resultado de verify.

```sh
make glshot  # o, a mano:
cc -O2 -std=c99 -D_GNU_SOURCE -Isrc -I$(RAYLIB_HOME)/src \
    ../../examples/gpack/demo_visual.c src/gpack_core.c -o build/demo_visual \
    -L$(RAYLIB_HOME)/src -lraylib $(RLIBS)
build/demo_visual --shot ../../examples/gpack/captura_final.png --frames 240
python3 ../../test/gpack/pixel_oracle.py ../../examples/gpack/captura_final.png
```

El oráculo (`../../test/gpack/pixel_oracle.py`, solo stdlib) decodifica el PNG y
exige: no-pantalla-negra, fondo dominante (acepta el quirk BGR del
rasterizador software), las 6 zonas de mosaico visibles (≥15 colores
por zona, inmune al swap) y el HUD de stats. Evidencia de la última
corrida: `../../test/gpack/ultima_corrida.log`.

