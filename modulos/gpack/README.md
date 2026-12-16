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
demo/demo_gpack.c     demo de 6 fases: export -> disco -> releer -> parche
tests/test_gpack.c    ORÁCULO: 50 checks (bytes idénticos entre builds, etc.)
docs/MOTOR.md         fusión Godot/Defold/LÖVE + hallazgos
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
make test      # oráculo: 83 + 62 checks (incluye test de carga gexport)
make demo      # 6 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN (ambos tests)
make export-demo  # end-to-end gexport: fixture -> paquete jugable
```
