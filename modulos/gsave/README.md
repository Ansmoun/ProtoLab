# ProtoLab — gsave (módulo 13: Guardado de datos)

Contenedor de guardado con garantías para raylib y para cualquier proyecto
del ecosistema: **atómico** (sobrevive al corte de luz), **íntegro** (CRC32
de archivo completo), **versionado** (migraciones declarativas). Un solo
contenedor con dos usos: clave-valor tipado (configuración y datos globales,
lo que consumirá el módulo 17) y bloques binarios opacos con versión
(partidas, economía, campeonatos).

C99 puro, **sin raylib ni dependencias**: vive fuera del render, funciona
igual en 2D, 3D y herramientas de consola. Reciclable = extraíble: copia la
carpeta y usa `src/gsave.h`.

```
src/gsave.h            API pública completa (ciclo, KV, bloques, migraciones)
src/gsave_core.c       núcleo: contenedor binario, CRC32, atómica, arena de
                       presupuestos fijos, cadena de migraciones
../../examples/gsave/demo_save.c       demo "la partida que sobrevive al apagón" (7 fases,
                       sin ventana: el guardado no es visual)
../../test/gsave/test_gsave.c     ORÁCULO: 94 checks + golden determinista del formato
../../test/gsave/golden.sh        golden del formato: ver / regenerar a propósito
docs/MOTOR.md          qué ES el guardado aquí: fusión de los dos mundos
docs/API.md            referencia completa + recetas + errores comunes
ESTADO.md              log por versión (qué / por qué / evidencia)
```

## En 10 líneas

```c
GSvConfig cfg = { .path = "partida.bin", .integrity = GSV_INTEGRITY_MIRROR };
GSv_Init(&cfg);
if (GSv_Load() != GSV_OK) { /* primera partida */ }

GSv_SetInt("nivel", 7);
GSv_SetString("jugador", "BRAVO");
GSv_PutBlock("progreso", 2, &progreso, sizeof progreso);

GSv_Commit();                              // atómica: tmp -> rename (+ espejo)
GSv_Tick(GetFrameTime());                  // autosave por presupuesto
GSv_Shutdown();
```

Referencia completa y recetas: [docs/API.md](docs/API.md). Diseño y fusión
de los dos mundos: [docs/MOTOR.md](docs/MOTOR.md).

## Compilar y verificar

```sh
make test      # oráculo gtest: 390 checks + golden determinista + fuzz gtest 100k
make demo      # demo de 7 fases; sale 0 solo si TODO pasó
make glshot    # demo visual raylib 6: memory card con corrupción + espejo
```

## Demo visual (madurez autónoma)

Pantalla de memory card estilo PSX sobre el contenedor REAL (CRC32 +
espejo `.bak`): el juego avanza (xp, nivel, bloque de progreso en órbita)
y comitea cada 45 ticks. En el tick 150 se corrompe un byte del archivo EN
DISCO (corte de luz): el CRC deja de casar y en el tick 155 `GSv_Load`
recupera del espejo y repara solo (banner RECUPERADO DEL ESPEJO, contador
`recoveries` en verde). Todo determinista.

```sh
make glshot   # corre 240 ticks, deja ../../examples/gsave/captura_final.png y pasa
              # ../../test/gsave/pixel_oracle.py (oráculo de píxeles, stdlib)
```

## Presupuesto de rendimiento

Commit medio (4 KB + KV + espejo): 0.758 ms sin fsync (contrato < 1 ms);
1.361 ms con fsync (I/O de disco, durabilidad máxima). Defrag: 27 ns/KB
(65 KB vivos en ~1.7 µs). Bajo ASan/UBSan los presupuestos corren a -O1
instrumentado: los contratos se certifican a -O2 nativo (precedente
gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/gsave/captura_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/gsave/pixel_oracle.py` (falla si pantalla negra o falta
la memory card / banner de recuperación), `../../test/gsave/ultima_corrida.log`
(oráculo gtest 390/390 + golden CRC 0x55EA3170 + fuzz gtest 100k + demo
7/7 + ASan limpio + presupuesto del commit, con fecha; unidad F0
2026-12-18).

## Garantías (verificadas por el oráculo)

- **Atómica**: `Commit` escribe a `.tmp` (fsync opcional) y renombra; nunca
  queda un archivo a medias presentándose como válido.
- **Espejo estilo memory card PSX**: la copia buena anterior vive en
  `.bak` (por doble renombre, cero copias por commit); si el principal
  falta o está podrido, `Load` recupera y repara solo, contándolo en
  `recoveries`.
- **Detección de corrupción**: magic + versión de formato + CRC32 de
  archivo completo + validación estricta de límites aunque el CRC diga que
  está bien.
- **Migraciones**: el bloque viejo se transforma al cargar con migradores
  registrados (`v1 -> v2 -> v3`), nunca se descarta; un migrador que falla
  deja el bloque en su versión. Y el FORMATO también migra: un archivo v1
  (sin compresión) se sigue leyendo en v2.
- **Compresión opcional** (v0.2): RLE adaptativo por entrada, solo si gana
  bytes, transparente en memoria. Medido: tilemap con runs de 64 → 4.8%
  del tamaño.
- **Presupuestos de época**: pool de entradas + arena de datos de tamaño
  fijo (parametrizables); pasarse es un error explícito, no un crecimiento
  silencioso. `Tick` con flag limpio: coste cero.

## Límites honestos

Sin cifrado ni firma; compresión solo RLE adaptativo por entrada (sin LZMA:
coste impredecible en frame); un contenedor = un dueño (sin hilos); la
arena no se compacta hasta el próximo `Init`/`Load`; nombres case-sensitive
≤ 31 bytes. Detalles y porqués: docs/MOTOR.md §6.

## API pública completa

La capa de sesión (arena, KV, contenedor atómico, espejo, apagón) está en
"En 10 líneas" y "Garantías". Las primitivas de stream acotado y el CRC
completan la superficie (referencia canónica: `src/gsave.h`):

| Símbolo | Papel |
| --- | --- |
| `GSv_ReadU16` / `GSv_ReadU32` / `GSv_ReadU64` / `GSv_ReadF64` | lectura little-endian acotada del `GSvReader`: toda lectura verifica límites y falla limpio si se pasa |
| `GSv_ReadStr` | cadena con longitud prefijada al buffer (`cap`) |
| `GSv_ReadBytes` | `len` bytes crudos verificados |
| `GSv_WriteU16` / `GSv_WriteU32` / `GSv_WriteU64` / `GSv_WriteF64` | escritura little-endian en el `GSvWriter` |
| `GSv_WriteStr` / `GSv_WriteBytes` | cadena con longitud / bytes crudos |
| `GSv_WriterFree` | libera el buffer del writer |
| `GSv_KeyAt` | iteración de claves en orden de inserción (volcado/diagnóstico); NULL fuera de rango |
| `GSv_Defrag` | compacta la arena a lo vivo exacto (O(bytes), en sitio, sin cambiar contenido ni dirty); devuelve lo reclamado |
| `GSv_Crc32` | CRC32 IEEE 0xEDB88320 expuesto: el oráculo y los consumidores verifican integridad sin reimplementarlo |
- Fuzz bajo gtest (`make fuzz`, PARTE del oráculo desde F0): `GT_Fuzz`
  100k iteraciones (techo F0 módulos críticos), semilla 0x65A17E, ops
  set(5 tipos)/delete/verificar contra sombra clave a clave + defrag
  periódico + commit→apagón→load EXACTO; golden byte a byte del archivo
  final (`../../test/gsave/golden/fuzz_archivo_v1.bin`, regen estable) y presupuesto
  duro `GT_Budget` del commit sin fsync ≤ 1 ms.
