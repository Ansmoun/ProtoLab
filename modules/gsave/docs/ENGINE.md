# ENGINE.md — qué es el guardado en gsave (módulo 13)

Documento de diseño de gsave v0.1. Responde la pregunta central: **¿qué es un
"guardado" en el código y qué garantías debe dar?**, con la fusión de los dos
mundos (motores modernos y maduros × hardware limitado) hecha ANTES de
programar, como manda el principio raíz del laboratorio.

## 1. Qué ES un guardado aquí

Un guardado NO es "escribir un archivo": es un **contenedor con garantías**
que vive entre sesiones y sobrevive a fallos:

1. **Atómico**: si la luz se corta a mitad de escritura, el archivo anterior
   queda intacto o la carga recupera la última copia buena. NUNCA queda un
   archivo a medias presentándose como válido.
2. **Integro**: se detecta corrupción (bit podrido, archivo truncado) con un
   checksum de archivo completo, no confía en que "llegó entero".
3. **Versionado**: el formato lleva número de versión; los datos viejos se
   MIGRAN al abrir, no se descartan.
4. **Barato de predicción**: tamaño y coste acotados y declarables (bloques
   con presupuestos, cero asignaciones ocultas por clave).
5. **Un contenedor, dos usos**: clave-valor tipado para configuración/global
   (lo que consume el módulo 17) y bloques binarios versionados para datos
   estructurados (partidas, campeonatos, economía).

El núcleo es único y agnóstico: no conoce raylib, ni ventana, ni render.
Funciona igual para un juego 2D, uno 3D o una herramienta de consola — como
la telemetría, vive FUERA del plano.

## 2. Mundo moderno — qué hacen los motores maduros

| Motor | Qué hace | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Unity** `PlayerPrefs` | clave-valor tipado (int/float/string), `Save()` explícito | API de KV tipado con defaults, dirty-flag con flush explícito | backend en registro del sistema (no portable, invisible al usuario); sin versiones ni integridad |
| **Godot** `ConfigFile` | secciones + KV; patrón estándar de la comunidad: escribir `.tmp` y `rename()` encima | escritura atómica temp+rename como garantía base | formato de texto en runtime (parseo impredecible en tamaño y coste; el runtime nuestro es binario — el texto es trabajo del módulo 17) |
| **Unreal** `USaveGame` | versión del save + `Serialize` con switch por versión | cadena de migraciones registradas (v1→v2→v3 aplicada al cargar) | serialización por reflexión (requiere toolchain; aquí el bloque se declara con su versión y el migrador se registra a mano, coste cero en runtime) |
| **Bevy/Rust** (serde) | schema versionado + migración manual por campo | leer versión, transformar, continuar | schema completo en disco (pesa en bytes y parseo; los bloques son opacos para el contenedor) |
| **Consola moderna (Switch/PS5)** | writes atómicos garantizados por la API del sistema | la EXPECTATIVA: el sistema anfitrión puede no dárnosla (PC/archivos), así que el módulo la fabrica | depender de APIs propietarias |

Lección común moderna: **la atomicidad se fabrica con temp+rename, la
integridad con checksum de archivo completo, y la evolución con número de
versión + cadena de migradores.**

## 3. Mundo de época — cómo se hacía con hardware limitado

| Sistema | Técnica | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Memory card PSX** | bloques fijos de 8 KB; el hardware mantenía DOS copias del bloque de datos y usaba la buena; magic `'CB'` en el directorio | copia espejo (`.bak`) de la última copia buena + magic en cabecera + recuperación automática al cargar | bloques de tamaño fijo para TODOS los datos (desperdicio; aquí cada entrada es longitud-variable con tope de presupuesto) |
| **SRAM de SNES/Genesis** | dump crudo de structs + checksum 16-bit aditivo + magic "hay partida" | checksum de archivo completo + magic antes que cualquier parseo | checksum aditivo (débil: no ordena bytes; adoptamos CRC32 IEEE 0xEDB88320, coste casi cero con tabla) |
| **Controller Pak N64** | CRC por bloque + directorio con entradas fijas | directorio (cabecera) con número de entradas y validación estricta de límites ANTES de confiar en los datos | estructura rígida de 16 entradas (nuestro directorio es la cabecera + tabla de entradas longitud-variable, con tope parametrizable) |
| **Doom / Quake** | dump de structs con número de versión; el código de carga hace switch por versión | migración por versión como práctica desde los 90 | dumps de structs crudos (frágiles a ABI/compilador; aquí todo se serializa campo a campo little-endian fijo) |
| **Partidas de la era con 2-3 slots** | rotación de slots: si el nuevo falla, el viejo queda | el espejo `.bak` ES esa rotación, con una sola copia porque el rename ya protege la escritura | pedir al juego que gestione slots a mano (el módulo lo hace solo) |

Lección común de época: **formato binario compacto cargable de un tirón,
checksum y magic ANTES de parsear, copia doble contra el corte de luz, y
presupuestos fijos conocidos.**

## 4. La FUSIÓN — qué se toma de cada lado y por qué

### De lo moderno (comodidad y garantías)

- **Atómica real**: escribir a `path.tmp` → flush → `fsync` → `rename()`
  sobre el destino. El `rename` es la garantía del filesystem; el `fsync`
  acota la ventana de caché del disco. El archivo viejo sobrevive intacto
  hasta el rename.
- **Cadena de migraciones registradas**: `GSv_RegisterMigration(nombre, vN,
  fn)`; al cargar se aplican en orden hasta llegar a la versión actual del
  bloque. Igual que el switch de Unreal pero declarativo y sin reflexión.
- **KV tipado con defaults**: `GSv_GetInt(clave, defecto)` no falla jamás al
  consumidor — el camino feliz de PlayerPrefs/ConfigFile, con
  `GSv_HasKey`/`GSv_GetKind` para desambiguar (límite honesto documentado).

### De la época (coste acotado y robustez)

- **Binario compacto de un tirón**: cabecera de 20 bytes (magic `GSV1`,
  versión de formato, flags, CRC32, longitud, nº de entradas) + entradas
  longitud-variable. Un `fwrite`, un `fread`. Tamaño predecible, parseo de
  coste lineal conocido, sin lexer.
- **Checksum CRC32 de archivo completo** (con el campo CRC a cero) y magic
  ANTES de parsear; validación estricta de límites en cada campo aunque el
  CRC diga que está bien (defensa en profundidad: el CRC se comprueba, los
  límites TAMBIÉN).
- **Espejo estilo PSX por rotación de slots**: en modo
  `GSV_INTEGRITY_MIRROR`, el commit escribe a `path.tmp` y hace DOS
  renombres atómicos: el archivo bueno actual pasa a `path.bak` y el nuevo
  ocupa `path`. CERO copias de datos por commit (la copia entera se probó
  A/B y se descartó: 1.12 -> 0.75 ms por commit de 4 KB, -33%, con salida
  byte-idéntica — golden intacto). La ventana entre renombres la cubre
  `GSv_Load`: si el principal falta o está podrido, el espejo se recupera
  automáticamente y repara el principal (contado en `recoveries`). Es la
  rotación de slots de la era hecha módulo, sin el coste de copiar.
- **Presupuestos fijos, cero asignaciones ocultas**: pool de entradas
  (capacidad parametrizable, defecto 64) y arena de datos de tamaño fijo
  (defecto 256 KB) que se rellena con un bump allocator. Pasarse el
  presupuesto es un error explícito (`GSV_ERR_FULL`), no un crecimiento
  silencioso. Escanear claves es O(entradas), medible.

### Lo que se DESCARTA de ambos y por qué

- Formato de texto (INI/JSON/XML) en runtime: tamaño y coste de parseo
  impredecibles, y una comilla mal puesta es corrupción. El binario es el
  camino de la época y el que Unity/Unreal usan para saves. (El módulo 17
  hará el texto del `config.ini` ENCIMA de este contenedor.)
- ~~Compresión (LZMA como open-aurum)~~ → RESUELTO en v0.2 con el camino de
  la época: RLE adaptativo POR ENTRADA (pares cuenta+valor, O(bytes), cero
  bufetes de memoria), solo si gana bytes (dataset aleatorio se queda
  crudo). Medido: mapa con runs de 64 → 4.8% del tamaño. LZMA se queda
  descartado: coste de CPU impredecible para un frame y dependencia nueva
  sin justificar.
- Encriptación/hashing fuerte (HMAC): el guardado de configuración y datos
  globales no es un problema de seguridad contra el usuario; el checksum es
  integridad, no firma. Se documenta como límite honesto.
- Backend en registro/plataforma (Unity): mata la portabilidad y la
  inspección del usuario. Un archivo, un camino.

### Coste declarado (contrato, se verifica con números en el oráculo)

- `GSv_Commit` medido (sandbox, 4 KB + KV, espejo por doble renombre):
  **0.75 ms sin fsync** (CPU del módulo, contrato < 1 ms) y **2.2 ms con
  fsync** (el suelo lo pone el I/O del disco: durabilidad máxima). La
  durabilidad es PARAMETRO (`syncWrites`: 0 = fsync en cada commit por
  defecto; 1 = sin fsync para el camino rápido), nunca una sorpresa.
- `GSv_Load` es parseo lineal O(bytes); el CRC32 con tabla es ~4 ciclos/byte.
- `GSv_Tick` con autosave y flag limpio: **coste cero** (una comparación).
  El guardado nunca escribe en el frame salvo por su presupuesto de tiempo.

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **open-aurum** (save.c porteado: `checkSaveFile`, `decapData`, LZMA):
  integridad primero — buena lección, adoptada a nivel de contenedor. Fallo
  a evitar: la integridad vivía dentro del código del juego, acoplada; aquí
  es garantía del módulo, el consumidor no la escribe.
- **ShakoTan**: persiste campeonatos y economía con sus propias
  estructuras — el caso de uso exacto de los bloques versionados; cada
  sistema marca su bloque con nombre y versión y migra solo.
- **Lane** (`lib.config`: schema + hot-reload): demostró la lectura validada
  y caliente — pero eso es PERSISTENCIA DE CONFIGURACIÓN, el módulo 17, que
  se apoyará en este contenedor (schema = bloque versionado; hot-reload =
  re-`Load` + notificación). Aquí no se reimplementa; se declara la
  dependencia futura por API pública.
- **Musi/LaneTK**: sus fallos (extractor de audio, input intermitente) no
  tocan al guardado; la lección transversal es que los módulos pequeños y
  primordiales deben estar maduros ANTES de que los grandes los necesiten.

## 6. Límites honestos (lo que gsave NO hace, v0.1)

- Sin cifrado, sin firma HMAC. Compresión: RLE adaptativo por entrada
  (v0.2); no hay LZMA ni diccionarios (coste impredecible en frame).
- Sin sincronización entre procesos/hilos (un contenedor = un dueño).
- Sobrescribir una clave con datos más grandes reserva espacio nuevo en la
  arena; la arena no se compacta hasta el próximo `GSv_Init`/`GSv_Load`
  (presupuesto conocido; documentado, no oculto).
- Los nombres de clave/bloque son case-sensitive y ≤ 31 bytes.
- Un solo archivo por `GSv_Init`; varios archivos = varias instancias no
  soportadas en v0.1 (singleton global, como rlight).
