# ENGINE.md — gphys (módulo 8): Motor de Físicas

## 1. Qué ES aquí

Un motor de físicas con **coherencia manda sobre realismo**: cuerpos
estáticos, cinemáticos y dinámicos; integración con paso fijo + substepping;
colisiones con resolución de impulsos parametrizable (restitución, fricción);
broadphase con presupuestos; raycast para disparos; todo determinista (misma
secuencia de ticks = mismo estado, requisito del ecosistema: gnet graba
sesiones y el replay DEBE reproducir la física). C99 puro, sin raylib en el
núcleo; la capa fina de raylib se construye encima, no dentro. Núcleo único
de simetría 2D/3D: el solver de impulsos es dimensionalmente neutro (vectores
de N componentes); las formas concretas (círculo/AABB 2D, esfera/AABB 3D) son
la capa fina del mismo motor.

## 2. Mundo moderno — motores maduros

- **Box2D (Erin Catto):** el orden secuencial del solver importa; la
  integración semi-implícita de Euler (velocidad primero, posición después)
  es MÁS estable que la explícita para gravedad+suelo; el Baumgarte
  stabilization (sesgo posicional fraccionado por iteración) evita el
  hundimiento sin separación posicional violenta. Warm starting (reusar el
  impulso del frame anterior) — se descarta en v1: complica el determinismo
  entre replays con distinto orden de creación.
- **Bullet/Jolt:** broadphase (AABB tree / grid) ANTES de narrowphase;
  substepping parametrizable (fixed dt interno, el frame real se trocea);
  capas/máscaras de colisión como filtro barato antes de cualquier test.
- **Randy Gaul / Impulse Engine (tutorial canónico):** un solver de impulsos
  secuencial con clipping es suficiente para juegos; la iteración (8-10) es
  un parámetro de calidad, no una constante sagrada.

Se toma: semi-implícito Euler, solver de impulsos secuencial iterado,
substepping, broadphase→narrowphase, capas de colisión, restitución y
fricción combinadas por regla simple (min/max).

## 3. Mundo de época — hardware limitado

- **Doom/Build (90s):** la "física" era coherente sin ser realista: movimiento
  con aceleración/fricción exponenciales, colisión por deslizamiento contra
  muros, SIN solver de contactos. Lección: el 90% del feel de un juego es
  movimiento + deslizamiento, no dinámica de cuerpos rígidos.
- **Mario/arcade:** constantes afinadas a mano (gravedad de subida ≠ bajada,
  fricción de suelo ≠ aire) — parametrización como característica, no
  como accidente.
- **Verlet + restricciones (Hitman/ragdolls de la era, Jak & Daxter):**
  integración de Verlet con restricciones de distancia relajadas por
  iteración: baratísimo, estable y suficiente para ragdolls y telas.
  Queda como modo v2 (las cadenas se construyen sobre el mismo mundo).
- **Consola 16-bit:** sin flotantes (o caros): paso fijo ENTERO y acumulador
  de tiempo — el patrón "fixed timestep + accumulator" (Glenn Fiedler) viene
  de ahí y sigue siendo LA respuesta al determinismo.

Se toma: paso fijo con acumulador y máscara de espiral de la muerte,
fricción/restitución como constantes de diseño, Verlet para cadenas,
deslizamiento contra estáticos.

## 4. La FUSIÓN — qué se toma de cada lado y por qué

| Decisión | De dónde | Por qué |
|---|---|---|
| Paso fijo + acumulador + substepping parametrizable | época (Fiedler) + moderno (Jolt) | determinismo primero; el juego llama una vez por frame |
| Semi-implícito Euler | moderno (Catto) | estable con gravedad, una línea, determinista |
| Solver de impulsos secuencial iterado (iteraciones = parámetro) | moderno (Catto/Gaul) | coherencia sin coste; 1 iteración = arcade, 8 = apilable |
| Baumgarte posicional (sesgo por iteración) | moderno | sin hundimientos ni teletransportes |
| Restitución=max, fricción media | moderno (Catto) | regla simple, predecible, parametrizable |
| Modo Verlet para cadenas (ragdoll barato) | época (Hitman) | el 90% de ragdoll es distancia+iteraciones |
| Broadphase uniform grid con presupuesto | moderno (Bullet) | O(cercanos), acotado; sin alloc por tick |
| Capas + máscaras de colisión (u32) | moderno (Box2D) | filtro barato antes de test alguno |
| Deslizamiento contra estáticos | época (Doom) | el feel de control que todo juego espera |
| Cuerpos: estático / cinemático / dinámico | moderno | la tríada universal, sin sorpresas |

Descartes explícitos: warm starting (rompe replays si el orden varía),
continous collision CCD completo (raycast + substepping cubre el caso de
juego), JIT/SIMD (C99 puro, claridad primero), articulaciones motorizadas
completas (v2 si el ecosistema las pide).

## 5. Composición por capas

- El núcleo NO depende de raylib, ni de gnet, ni de gsave: cuerpos + mundo +
  step. La determinismo es el contrato con gnet (15): misma secuencia de
  `GP_Step` = mismos estados, sin estado oculto fuera del mundo.
- Depende de NADA de los módulos hermanos en v1. El raycast es la API que
  consumirá el módulo de armas/disparos; las capas, la que consumirá el
  gameplay.
- La capa raylib (debug draw) vive en la demo, no en el núcleo.

## 6. Coste declarado (contrato, verificado en el oráculo)

- `GP_Step` O(cuerpos + pares cercanos × iteraciones), cero malloc por tick
  (pool fijo parametrizable).
- 64 cuerpos dinámicos + 64 estáticos, 8 iteraciones, 4 substeps: presupuesto
  ≤ 0.20 ms por `GP_Step` de frame (medido y registrado en el oráculo).
- Raycast contra N estáticos: O(N) sin broadphase extra en v1.

## 7. Hallazgos de la U3 (bugs cazados con la demo)

1. **Broadphase SAP por centro:** ordenar el sweep por el CENTRO de los
   cuerpos y cortar por arista izquierda deja FUERA del alcance del corte a
   los cuerpos anchos (un suelo hx=100 con centro 0 cae detrás de un escalón
   pequeño): los cuerpos lo atraviesan. Arreglo: ordenar por ARISTA
   IZQUIERDA, como manda el sweep-and-prune clásico. La demo de la rampa lo
   cazó; el oráculo no lo veía porque sus suelos eran anchos PERO los cuerpos
   caían siempre en el centro del rango.
2. **Restitución=min mata rebotes:** combinando por mínimo, una bola
   elástica contra un suelo de restitución 0 nunca rebota. Regla correcta:
   restitución = MAX, fricción = media (Catto).
3. **Capas de consentimiento mutuo:** basta UNA dirección de consentimiento
   para colisionar (OR); la semántica útil exige las DOS (AND): cada uno
   debe querer ver la capa del otro. Con OR, las máscaras selectivas son
   imposibles de razonar.
4. **Fricción del solver "pegajosa":** la fricción de Coulomb aplicada en
   CADA iteración sobre-somete (8 iteraciones = frenado muy por encima de
   mu). Es coherente pero el feel pide mu bajos; queda documentado como
   característica de tuning, no como bug.

## 8. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

LaneTK/open-aurum arrastran integraciones de Bullet/Box2D enteras con
dependencias de build que nunca llegaron a compilar limpio: lección inversa —
el núcleo aquí es C99 sin dependencias y con presupuestos explícitos; si un
día se integra Bullet real, será DETRÁS de esta API, como transporte
alternativo, igual que gnet aísla el socket.

## 9. Cajas orientadas (U72, v0.2): la rotación que la era no simulaba

**Mundo moderno (Box2D/Chipmunk):** los cuerpos tienen transform completo
con rotación; el narrowphase trabaja en espacio local (clamp del círculo al
OBB, SAT de ejes para caja-caja) y el broadphase usa el AABB envolvente del
cuerpo girado.

**Mundo de la era:** colisión = AABB contra AABB; la "rotación" se horneaba
en el sprite y la colisión seguía siendo una caja; donde hacía falta una
rampa se usaban escalones o sectores con normal fija (build engine).

**Fusión adoptada:** la rotación entra como PROPIEDAD del cuerpo
(`GPBodyDesc.angle`, fija tras `AddBody`), no como dinámica: sin velocidad
angular, sin torsión, sin parejas de inercia — el determinismo al float del
replay no se toca. Dentro: circle-vs-OBB exacto (clamp en local, normal
rotada de vuelta), caja-caja por SAT de 4 ejes y raycast transformado al
local (la rotación conserva distancias: t no cambia). El broadphase ordena
por el AABB envolvente cacheado (`exW/eyW`, calculado UNA vez en AddBody:
cero cos/sin en el camino caliente). Con `angle = 0` el código ejecuta el
mismo camino matemático de siempre.

**Descartado:** integrar Box2D como dependencia (lección LaneTK §8);
cuerpos con rotación dinámica (rompe el contrato de determinismo barato que
gnet consume); SAT de 6+ ejes con polígonos convexos genéricos (presupuesto:
2D de plataformas y top-down, no escena de físicas general).

## 10. Motor de link — el cabrestante (U74, v0.3)

**Los dos mundos.** En los motores modernos (Box2D `b2PrismaticJoint` con
`motorSpeed`, PhysX `D6Joint` drive, Bullet `btSliderConstraint`) el motor es
una restricción de VELOCIDAD: el solver aplica impulso para mantener una
velocidad objetivo en un grado de libertad, con fuerza máxima parametrizada.
En la era de hardware limitado (Joints de verlet de las demos flash, el
"constraint" de Hitman, juegos de grúa tipo Ishido/cabrestantes de psx) el
truco era más barato: mover el OBJETIVO de la restricción y dejar que la
corrección posicional arrastre los cuerpos — ni un impulso nuevo.

**Lo que se toma.** De la época: la vía barata — animar `rest` (el objetivo)
a velocidad fija por subpaso y reutilizar la corrección posicional +
proyección de velocidad que ya existen; coste O(links) trivial, cero código
de solver nuevo, determinista por construcción (subpasos fijos). De los
modernos: la parametrización honesta — velocidad (`motorVel`, signo =
dirección) y límites (`limitMin`/`limitMax` unilaterales, 0 = abierto), que
es la mitad del valor de un joint motorizado real.

**Lo que se descarta (por ahora).** Fuerza máxima del motor (torque límite:
un cabrestante real cede si la carga pesa demasiado) — aquí el motor es
infinitamente fuerte, como toda corrección posicional de este core. Motor
angular (ruedas). Si algún proyecto exige ceder bajo carga, es una capa
fina sobre este mismo punto: comparar `motorVel*dt` con el desplazamiento
real y degradar.

**Evidencia.** Oráculo 75/75 (+10): subida contra gravedad a ~1 unid/s
medida, `limitMin`/`limitMax` respetados, link pasivo intacto. Demo 10/10:
cabrestante 2.0→0.5 muestreado cada 0.5 s, lineal y con parada exacta.

## 11. Túneles — el límite del continuo, con números (U76)

**La regla práctica.** Sin CCD barrido, el solver solo ve SOLAPES al inicio
de cada subpaso. Ventana de contacto de un círculo r contra muro de media
extensión h: |x| < h + r. Un cuerpo que avanza más que la ventana entera
por subpaso (2*(h+r)) puede cruzarla entre dos subpasos sin ser visto
jamás. Verificado en el oráculo: bala a 200 u/s contra muro hx=0.25
(ventana ±0.75): a 1 subpaso de 1/60 (avance 3.33) CRUZA siempre que
ningún inicio de subpaso caiga en la ventana; a 4 substeps de 1/240
(avance 0.83) los inicios caen dentro y el muro aguanta. Substeps y
tamaños de cuerpo ATENÚAN, no eliminan: eso es lo que declara el README.

**Bug cazado (y arreglado) — el empate del centro exacto.** Con el cuerpo
clavado a ±1e-9 del eje central del muro, la rama de "centro dentro de la
caja" elegía el lado de salida por el SIGNO del offset — que en el empate
es puro ruido de flotantes. Con el signo malo el solver creía el par
"separándose" (rvn > 0) y no aplicaba NI la corrección posicional: la bala
atravesaba incluso con substeps suficientes. FIX: en el empate near-cero
(|offset| < 1e-3 de la semi-suma de extensiones) el lado lo decide la
VELOCIDAD RELATIVA — salir contra el movimiento —, en ambas ramas
profundas (AABB y OBB local). Determinista igualmente (función pura del
estado); el resto de trayectorias no cambia (mismo signo que por posición).

**Lo que NO se hace (declarado).** CCD barrido (ray vs muro por subpaso
grueso) — capa futura si un proyecto dispara balas de verdad; la receta
hoy es: substeps proporcionales a la velocidad o cuerpos gordos.
