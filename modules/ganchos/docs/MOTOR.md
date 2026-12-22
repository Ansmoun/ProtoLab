# MOTOR.md — qué es un punto de enganche en ganchos (módulo 20)

## 1. Qué ES aquí

Un **ancla con nombre** (socket / hardpoint) montada sobre un hospedador
(modelo, malla, sprite) donde se acopla cualquier cosa y la sigue sin
costura: ruedas y alerones en un coche, ropa y armas en un personaje,
cámaras de cinemática, partículas de escape, luces, sonido posicional. El
ancla declara su transformada LOCAL (posición/rotación/escala) respecto de
su padre; el motor la resuelve a MUNDIAL una vez por frame y los acoplamientos
la consumen. Núcleo único de matemáticas, dos salidas: 3D (matriz/quat) y
2D (x, y, rotación, escala plana) — el camino de rlight.

## 2. Mundo moderno — motores maduros

- **Unreal (sockets)**: el socket vive en el hueso con transformada
  relativa; `AttachToComponent` compone `world = parentWorld × local`. La
  herencia de escala NO uniforme es un problema conocido: skew en los
  hijos; Unreal ofrece `KeepWorld` y compensación manual.
- **Unity (attach points / GetSocketTransform)**: empty nodes como anclas;
  `TransformPoint` para hijos; misma composición jerárquica.
- **Blender/Godot (bones, empties)**: el ancla es un nodo más del árbol;
  resolver el árbol = una pasada topológica.
- De lo moderno se toma: **declaración en datos** (la tabla de anclas por
  modelo no es código), **transformada local + composición mundial por
  frame**, **múltiples acoplamientos por ancla** (slots), y el **modo con
  retardo** (spring/damp hacia el objetivo) para prendas con física ligera.

## 3. Mundo de época — hardware limitado

- **Juegos de coches de la era**: tablas de hardpoints por modelo con
  offsets fijados A MANO, arrays fijos, cero asignación en carrera.
- **Anclas de sprites por frame**: la hoja de sprites trae el punto de
  anclaje de cada frame; se compone con la transformada del sprite en un
  solo pase.
- **Slots de equipo por bitmask** (RPGs): presupuesto fijo de slots, nada
  dinámico: si está lleno, se rechaza — nunca se crece.
- De la época se toma: **presupuestos fijos** (maxAnchors / maxAttachments,
  parametrizados), **cero malloc tras Init**, **una sola pasada O(anclas +
  acoplamientos)** resolviendo padres antes que hijos (los padres se
  declaran antes: error honesto si no), y **matemáticas propias mínimas**
  (vec3/quat/mat4, sin dependencia de GLM ni de raylib).

## 4. La FUSIÓN — qué se toma de cada lado y por qué

**De lo moderno (expresividad):**
1. Ancla = transformada local respecto del padre; el acoplamiento añade SU
   propia local encima (dos capas, como el socket de Unreal).
2. Declaración en datos: `GA_Define` suelto o tabla completa
   (`GA_DefineAll`) — la tabla viaja con el modelo, no con el código.
3. Acoplamiento rígido O con retardo (`GA_MODE_SMOOTH` con tasa
   parametrizable): posición con lerp exponencial, rotación con nlerp de
   quats — barato, estable y sin gimbal lock.
4. Compensación de escala del padre parametrizable por acoplamiento:
   `INHERIT` (multiplica, lo normal) o `COMPENSATE` (el hijo ignora la
   escala del padre en sus ejes; la posición sigue escalada) — la lección
   anti-skew de Unreal hecha opción explícita.

**De la época (coste acotado):**
5. Presupuestos fijos declarados en Init (`maxAnchors` 0=128,
   `maxAttachments` 0=128); desborde = `GA_ERR_FULL`, nunca crece.
6. Resolución en UNA pasada por frame (`GA_Resolve`): los padres se
   declaran antes que los hijos (si no, `GA_ERR_ARG` — orden topológico
   gratis por orden de declaración, como las tablas de la era).
7. El hospedador (raíz) recibe su transformada del motor cada frame
   (`GA_SetHostTransform`): ganchos NO hace culling, NO consulta al
   renderizador, NO anima huesos — Animaciones (2) mueve los huesos y este
   módulo solo compone.
8. Matemáticas propias en float: la era no podía pagar librerías
   generales; aquí tampoco hacen falta (100 líneas).

**Lo que se DESCARTA y por qué:**
- **Watcher/consultas al renderizador**: ganchos es matemática pura; quien
  alimenta hospedadores es el juego o la capa raylib.
- **Animación de huesos aquí**: módulo 2; si no existe, hospedadores
  alimentados a mano (la demo lo demuestra).
- **Físicas de tela/verlet en el retardo**: el modo SMOOTH es damp
  exponencial (coste fijo por acoplamiento); física real es módulo 8.
- **Jerarquía arbitraria con ciclos**: se rechaza por orden de declaración;
  la era no pagaba detección de ciclos y aquí tampoco hace falta.
- **Persistencia de anclas**: son datos del modelo, no del jugador; gsave
  no entra aquí.

### Coste declarado (contrato, verificado en el oráculo)
- `GA_Resolve` con 128 anclas + 128 acoplamientos: **≤ 0.05 ms** por frame.
- Cero malloc tras `GA_Init`; cero asignación por frame.
- Consulta mundial O(1) por id (valores cacheados en la última Resolve).

## 5. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

- **rlight**: metodología de núcleo único con dos salidas (2D/3D) y
  matemáticas propias mínimas; se sigue el mismo camino.
- **open-aurum**: tenía hardpoints como números mágicos dispersos por el
  código; aquí la tabla es data y el código es el resolvedor genérico.
- **Lane**: el schema explícito venció al guess; aquí el schema es la tabla
  de anclas y su validación (nombre único, padre declarado antes).

## 6. Límites honestos (lo que ganchos NO hace, v0.1)

- No anima huesos ni carga modelos (módulo 2 / capa raylib después).
- No física: el retardo es damp exponencial, no muelles.
- Sin ciclos ni padres declarados después: se rechaza con error honesto.
- No dibuja: entrega transformadas; el renderizador decide qué hacer.
- La resolución asume que los hospedadores se alimentan ANTES de
  `GA_Resolve` cada frame (contrato del motor, documentado y demostrado).
