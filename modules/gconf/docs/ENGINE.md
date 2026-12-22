# ENGINE.md — qué es la configuración en gconf (módulo 17)

Documento de diseño de gconf v0.1. Responde la pregunta central: **¿qué es
un "ajuste" en el código y quién manda sobre su valor?**, con la fusión de
los dos mundos hecha ANTES de programar.

## 1. Qué ES la configuración aquí

Un ajuste NO es una variable global: es un **contrato con tres capas de
autoridad** y una sola fuente de verdad en runtime.

1. **Schema primero**: un ajuste existe si está DECLARADO (nombre, tipo,
   default, límites). Nada se lee "por si acaso": lo que el archivo traiga
   de más se ignora CON CONTEO, lo que falte toma default. Es la lección de
   Lane (lib.config con schema): el schema es la ley, no el archivo.
2. **Autoridad por capas**: default del schema ← overrides del usuario
   (persistidos con gsave/13) ← sesión en vivo (`Set` en runtime). La
   lectura O(1) SIEMPRE consulta el valor vigente, nunca el disco.
3. **Validación en la frontera**: todo valor que entra (Set, archivo, texto)
   pasa por tipo + límites; fuera de rango se SATURA (clamp) o se RECHAZA
   (modo estricto) — parametrizado, nunca silencioso.
4. **Recarga en caliente explícita**: el módulo no espía el disco (no es
   portable ni determinista); el juego llama `GC_Reload` cuando sabe que el
   archivo cambió, y los SUSCRIPTORES de cambio se enteran en el punto
   fijo. El watcher del filesystem es política del proyecto, no del módulo.
5. **Texto de la era para humanos, binario para la máquina**: el INI plano
   se parsea/dump para editar a mano; el estado vivo y los overrides viajan
   por gsave (binario compacto, checksum, atómico).

## 2. Mundo moderno — qué hacen los motores maduros

| Fuente | Qué hace | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Lane `lib.config`** (ecosistema) | schema compartido + validación + hot-reload E2E en barra/launcher/greeter | schema como ley, hot-reload con notificación, defaults derivados | su acoplamiento a Lua/DBus del entorno Lane; aquí núcleo C99 puro |
| **Godot ProjectSettings** | overrides por capa (proyecto/editor/usuario) | capas de autoridad default←usuario←sesión | globals de editor; un solo camino de lectura |
| **Unreal CVars/IniSettings** | registro tipado con límites y help, consola en vivo | límites (min/max) por ajuste + reset a default | reflection y generación de código |
| **Bevy/config crates (serde)** | deserializar a struct validado | validación de TIPO en la frontera | reflejar structs (C99: la tabla de schema ES la verdad) |
| **Systems con reload en vivo** | watcher + apply seguro | aplicar en punto fijo + callbacks de cambio | watcher de FS dentro del módulo (política del proyecto) |

Lección común moderna: **schema validado, capas de autoridad, límites
declarados, cambio notificado.**

## 3. Mundo de época — cómo se hacía con hardware limitado

| Sistema | Técnica | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **Doom/Quake (cvars)** | registro tipado en tabla fija, console variables en vivo | tabla fija de ajustes + Set/Get por id, sin malloc en caliente | consola interactiva (el juego decide su UI) |
| **.cfg de la era (setup.exe, DOS)** | INI/plano parseable a ojo, una pasada | parser INI de UNA pasada, tolerante a espacios/comentarios, líneas malas CON CONTEO (nunca abortar todo el archivo por una) | secciones anidadas y herencia (innecesarias en el tamaño del ecosistema) |
| **Opts de consola (PSX/N64)** | valores limitados por hardware (volumen 0-100, filtros on/off) | min/max por ajuste + saturación | menús duros (la UI es del juego) |
| **CRC de settings de la era** | bloque de settings con checksum (prototipo del módulo 13) | persistencia NO aquí: gsave (13) ya da atomicidad+CRC; gconf solo produce/consume bloques | reimplementar integridad (duplicación prohibida por el laboratorio) |

Lección común de época: **tabla fija, parser de una pasada, límites duros,
una sola fuente de verdad en RAM.**

## 4. La FUSIÓN — qué se toma de cada lado y por qué

### De lo moderno (comodidad y garantías)

- **Schema como ley**: `GC_Define(nombre, tipo, default, min, max)`; leer un
  ajuste no declarado es error explícito (`GC_ERR_NOT_FOUND`), nunca 0 mudo.
- **Capas de autoridad**: default ← override del usuario (bloque binario
  serializable, pensado para gsave) ← valor de sesión. `GC_Reset` por
  ajuste y global.
- **Validación con dos modos parametrizables**: `GC_MODE_CLAMP` (satura al
  límite y avisa) o `GC_MODE_STRICT` (rechaza con error). El consumidor elige
  por ajuste la política del juego.
- **Cambio notificado**: `GC_OnChange(nombre, fn, ud)` + `GC_Reload` — el
  hot-reload real: el juego detecta el cambio de archivo (como quiera),
  llama Reload, y los sistemas se ajustan en el punto fijo sin reiniciar.

### De la época (coste acotado y robustez)

- **Tabla fija pre-reservada** (presupuesto en Init): id = índice = lectura
  O(1) garantizada; cero malloc tras Init; pasarse = `GC_ERR_FULL`.
- **Parser INI de una pasada**: `clave = valor`, `#`/`;` comentarios,
  espacios libres, strings con o sin comillas; línea inválida se SALTA con
  conteo (`stats.badLines`) — un archivo maltratado a mano no mata la carga.
- **Dump INI**: el estado completo sale como texto editable a mano (la era
  editaba su setup.cfg en el bloc de notas) y vuelve a entrar por Reload.
- **Overrides binarios compactos**: solo lo no-default (la era no guardaba
  lo que ya sabía); roundtrip verificado.

### Lo que se DESCARTA y por qué

- **Watcher de filesystem dentro del módulo**: no portable, no
  determinista; el juego decide CUÁNDO recargar (poll de timestamp, evento
  del módulo 10, botón). El módulo hace el apply seguro.
- **JSON/XML/YAML**: peso de parser y tamaño impredecible; el INI de la era
  cubre el caso humano y el binario de gsave cubre la máquina.
- **Secciones/herencia**: el ecosistema no las necesita; aplanar es gratis.
- **Encriptar settings**: no son secretos; es config.
- **Persistencia propia**: gsave (13) existe exactamente para esto —
  dependencia por API pública declarada (la demo la demuestra). Duplicar
  atomicidad/checksum aquí violaría el laboratorio.

### Coste declarado (contrato, verificado en el oráculo)

- `GC_Get*` por id: O(1) (índice de tabla). `GC_Set*`: O(1) + validación.
- `GC_Reload(texto)`: O(bytes), una pasada, cero mallocs (buffers fijos).
- Presupuesto medido: 64 ajustes definidos, dump+reload completo ≤ 0.05 ms.

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **Lane**: lo que el admin señala como "la pieza que más veces se
  re-implementó mal" — el schema compartido y el hot-reload E2E son el
  estándar a igualar, sin heredar su acoplamiento a Lua/DBus.
- **rlight**: sus `--cells`, `--budget` como flags demostraron que cada
  sistema reparte ajustes a su manera; gconf da el único registro.

## 6. Límites honestos (lo que gconf NO hace, v0.1)

- Sin watcher de FS (Reload explícito); sin secciones ni herencia INI.
- Strings con tope fijo por ajuste (presupuesto de la era), sin realloc.
- Un solo registro global (singleton); perfiles múltiples = varios sets de
  nombres o el consumidor guarda/restaura overrides con gsave.
- Sin tipos compuestos (listas/structs): int/float/bool/string cubren el
  ecosistema actual.
- El override binario no incluye el schema (el schema es código del
  proyecto); cargar overrides sin schema = error explícito.
