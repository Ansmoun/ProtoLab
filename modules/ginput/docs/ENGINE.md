# ENGINE.md — qué es el input en ginput (módulo 12)

Documento de diseño de ginput v0.1. Responde la pregunta central: **¿qué es
una "acción" en el código y de dónde sale su estado?**, con la fusión de los
dos mundos hecha ANTES de programar.

## 1. Qué ES el input aquí

El input NO es "leer el teclado": es una **capa de señales** entre el
hardware y el juego.

1. **Señales crudas** → **acciones con nombre**: el juego nunca pregunta
   "¿está pulsada la W?", pregunta "¿está DOWN `saltar`?". Lo binario y lo
   analógico son la MISMA mónada: una acción tiene un valor 0..1 y un
   umbral; "down" es valor ≥ umbral.
2. **Un snapshot por frame**: el estado se lee UNA vez y se congela; el juego
   consulta el snapshot todo el frame sin coste. Es el espejo de controles
   de la era (SNES leía el pad una vez por frame a RAM).
3. **Bordes explícitos**: `Pressed`/`Released` son parte del contrato, no un
   truco del consumidor (comparar contra el frame anterior a mano es un bug
   esperando ocurrir).
4. **Remapeable en datos**: cambiar controles es tocar la tabla de bindings,
   nunca el código del juego.
5. **Agnóstico de plataforma y de render**: el núcleo no conoce raylib ni
   teclado: los ADAPTADORES (teclado/gamepad de raylib, stub de tests, una
   red) entregan señales crudas a la misma API.

## 2. Mundo moderno — qué hacen los motores maduros

| Fuente | Qué hace | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **SDL2** | acciones abstractas, dead zone radial ESCALADA (no recorte duro), gamepad DB por GUID, haptics | dead zone escalada (reaparece de cero suave, sin salto en el borde), curvas de respuesta por acción | base de datos de dispositivos por GUID (pesa; aquí la tabla es del proyecto consumidor) |
| **Unity new Input System** | action maps, bindings por asset, interacciones (tap/hold), procesado por pipeline de fases | acciones con bindings múltiples (OR: tecla Y gamepad disparan `saltar`), capas por perfil | asset pipeline y Reflection (los bindings aquí son datos planos serializables) |
| **Godot InputMap** | acciones en el editor, eventos vs polling | polling explícito con snapshot (el juego manda el ritmo, no el SO) | el sistema de eventos de Godot (aquí los eventos son el módulo 10, que consume ESTE módulo) |
| **Steam Input** | remapeo en caliente por dispositivo | re-bind EN VIVO sin reiniciar (el demo lo hace) | capas de捷径s de Steam (fuera de alcance) |

Lección común moderna: **acción abstracta + múltiples bindings + dead zone
escalada + curvas**, todo parametrizable.

## 3. Mundo de época — cómo se hacía con hardware limitado

| Sistema | Técnica | Qué tomamos | Qué descartamos |
|---|---|---|---|
| **SNES/NES** | lectura del pad UNA vez por frame a RAM espejo; el juego lee el espejo | snapshot congelado por frame: coste O(acciones), cero lecturas repetidas | registros del pad fijos (aquí las fuentes son dinámicas y remapeables) |
| **Option screens de la era (Mega Man X, GoldenEye)** | remapeo por tablas fijas por jugador/plataforma | perfiles: la tabla de bindings es un bloque de datos intercambiable | 2 perfiles hardcodeados (aquí: N perfiles, serializables) |
| **Arcade** | ejes analógicos con centros mecánicos (dead zone física) y respuesta por curva (volantes con zona muerta + expo) | dead zone + expo como parámetros por acción | calibración por potentiómetro (fuera de alcance) |
| **Joysticks digitales de la era** | 8 direcciones discretas | curva BINARIA: analógico a digital con umbral parametrizable | máscara de direcciones fija |

Lección común de época: **snapshot barato, tablas en datos, curvas y zonas
muertas conocidas de antemano.**

## 4. La FUSIÓN — qué se toma de cada lado y por qué

### De lo moderno (comodidad y garantías)

- **Acción abstracta con valor continuo**: binaria y analógica unificadas
  (valor 0..1 + umbral por acción). El consumidor aprende UNA API.
- **Bindings múltiples por acción, OR**: tecla Y botón de gamepad disparan
  la misma acción; re-bind en caliente.
- **Dead zone ESCALADA** (SDL): `(|x| - dz) / (1 - dz)` — fuera de la zona
  muerta el valor reaparece suave, sin el salto del recorte duro.
- **Curvas por acción**: LINEAL (defecto), EXPO (`x·|x|`, control fino
  cerca del centro, estilo volante), BINARIA (analógico a digital de la era).
- **Sensibilidad e inversión por acción** (ejes analógicos).

### De la época (coste acotado y robustez)

- **Snapshot único por frame**: `GI_Update()` evalúa TODAS las acciones una
  vez; el resto del frame consulta valores ya calculados (O(1) por
  consulta). Coste declarado: O(acciones + bindings) por frame, medido.
- **Presupuestos fijos**: pool de acciones, bindings y fuentes
  parametrizable en `GIConfig`; pasarse es error explícito. Cero
  asignaciones por frame.
- **Tablas en datos**: los bindings se serializan a un bloque de bytes
  (`GI_SerializeBindings`) — la era guardaba sus tablas en ROM/RAM; aquí el
  proyecto las persiste con el módulo 13 (gsave) si quiere, por API
  pública.

### Lo que se DESCARTA y por qué

- **Eventos de input** (callbacks del SO): el ritmo lo manda el juego con su
  snapshot; los eventos "si X ocurre, ejecutar Y" son el módulo 10 (Eventos),
  que consumirá `Pressed/Released` de ESTE módulo. Capa separada, no mezcla.
- **Detección de dispositivos por GUID/DB** (SDL): base de datos pesada para
  un laboratorio; los nombres de fuente los pone el adaptador.
- **Vibración/haptics, gestos táctiles**: unidades futuras si el ecosistema
  las pide; la base de señales ya las soporta (son solo más fuentes).
- **Interacciones compuestas** (tap/hold/doble tap de Unity): son LÓGICA de
  juego; el módulo 10 puede construirlas sobre estos bordes. Aquí: primitivas
  limpias.

### Coste declarado (contrato, verificado en el oráculo)

- `GI_Update` con 16 acciones y 32 bindings: presupuesto ≤ 0.01 ms por frame
  (medido; en el Celeron 847 objetivo queda dentro del frame de 16.6 ms con
  margen enorme).
- Consultas (`Down/Pressed/Released/Value`): O(1), búsqueda por índice
  devuelto en `GI_AddAction` o por nombre O(acciones) — el consumidor que
  consulta por nombre en hot-path puede cachear el índice.
- `GI_Update` es determinista: mismos inputs → mismos valores (el oráculo
  lo verifica; sirve para el NetCode del módulo 15).

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **Musi**: el teclado falló en su dispositivo Android sin detalle — lección:
  la capa de señales debe ser sustituible por completo (una fuente nueva no
  toca el núcleo). El núcleo aquí es inyectable por diseño.
- **LaneTK**: su entrada XTEST es intermitente — lección: separar captura de
  semántica. ginput separa fuente (cruda) de acción (semántica con curvas).
- **ShakoTan/Musi**: input propio cada uno re-implementado — exactamente el
  sistema repetido que este módulo elimina del ecosistema.

## 6. Límites honestos (lo que ginput NO hace, v0.1)

- Sin captura propia: NO abre dispositivos; los adaptadores entregan señales
  (en raylib: `ginput_raylib.h`; en tests: stub; en otro SO: otro adaptador).
- Sin ratón relativo acumulado, sin gestos, sin haptics, sin interacciones
  compuestas (tap/hold) — primitivas + módulo 10.
- Un solo snapshot global (sin per-jugador separado en v0.1; los perfiles
  de bindings ya existen para montar N jugadores encima).
- Nombres de acción/fuente ≤ 31 bytes, case-sensitive.
- La serialización de bindings no incluye curvas/sensibilidad (parámetros de
  tuning del proyecto, no del remapeo del jugador) — decisión documentada.
