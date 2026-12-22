# ESTADO — ProtoLab/gphys (módulo 8, Motor de Físicas)

## v0.1.0 — U1+U2: dos mundos + núcleo + oráculo (2026-12-15)

**Qué**: motor de físicas determinista en C99 puro — paso fijo (1/120 por
defecto) con acumulador y substepping acotado (espiral de la muerte = se
descarta el resto del frame, nunca se acumula deuda); integración semi-
implícita de Euler; solver de impulsos secuencial con estabilización de
Baumgarte (sesgo posicional por iteración, slop 0.01) y fricción de Coulomb
(iteraciones parametrizables, 0 = 8); broadphase sweep-and-prune con
insertion sort ESTABLE por arista izquierda (determinista, O(n) amortizado
entre frames); narrowphase círculo-círculo, círculo-caja (punto más cercano,
salida por eje mínimo si el centro entra) y caja-caja (AABB, eje de menor
penetración); capas/máscaras de colisión con consentimiento MUTUO; cuerpos
estático/cinemático/dinámico; restitución=max, fricción=media (Catto);
raycast círculo/caja con punto, normal y distancia; `GP_WorldStateEquals`
como contrato de replay para gnet (15). Presupuestos parametrizables
(maxBodies 256, maxContacts 512, iteraciones 8, substeps 4, fixedDt, celda).

**Evidencia**:
- Oráculo **39/39** checks y limpio bajo ASAN+UBSAN (fugas incluidas).
- Determinismo: dos mundos gemelos tras 90 frames = memcmp de cuerpos
  idéntico (float a float).
- Coste: GP_Step de 128 cuerpos (64 dinámicos + 64 estáticos, 8 iteraciones,
  4 substeps) = 0.014 ms (contrato ≤ 0.20 ms), cero malloc por tick.
- Bugs cazados en U2: semántica de capas OR→AND; grounded con normal
  invertida; restitución=min que anulaba cualquier rebote contra suelo de
  restitución 0; normal faltante en el raycast de círculo.

## v0.1.1 — U3: demo de 8 fases + docs (2026-12-15)

**Qué**: demo sin ventana — caída/reposo, rebote (impacto 13 m/s → rebote
11.1 m/s = 85%, restitución 0.8 coherente), rampa escalonada con
deslizamiento y fricción, torre de 6 cajas apiladas estable (sin hundimiento
ni explosión), capas (proyectil que atraviesa lo que no comparte capa),
raycast con punto/normal exactos, determinismo de 600 frames en dos mundos
gemelos, y coste dentro del contrato.

**Bug cazado por la demo (corregido en el núcleo)**:
- **Broadphase SAP ordenado por centro:** el corte del sweep dejaba fuera a
  los cuerpos ANCHOS (un suelo hx=100 con centro 0 cae detrás de un escalón
  pequeño en el orden): la bola atravesaba el suelo al salir de la rampa.
  Arreglo: ordenar por ARISTA IZQUIERDA (sweep-and-prune clásico). El
  oráculo no lo cazaba porque sus cuerpos caían siempre cerca del centro del
  suelo. Documentado en MOTOR.md §7.

**Evidencia**:
- Demo **8/8** en verde; oráculo 39/39 intacto; ASAN+UBSAN limpio.
- Coste demo: GP_Step de 128 cuerpos = 0.008 ms (contrato ≤ 0.20).

## v0.2.0 — U4: restricciones de distancia (cadenas/ragdoll barato) (2026-12-15)

**Qué**: `GP_LinkAdd` — une dos cuerpos con una restricción de distancia
resuelta en el MISMO lazo de iteraciones que los contactos: corrección
posicional ponderada por masa (estilo Verlet/PBD de la era Hitman, la pista
de fusión del backlog §8) + proyección de velocidad que solo mata la
velocidad de separación cuando el link está TENSO (si no, la gravedad gana
la carrera y el primer eslabón vive estirado: cazado con la cadena colgante).
Presupuesto: un link por cuerpo (linkCap = maxBodies), cero malloc.

**Evidencia**:
- Oráculo **51/51** (12 checks nuevos: cadena de 5+ancla cuelga 600 frames
  con cada par a su longitud de reposo ±0.05, sin caer al vacío; args mal
  rechazados) y demo **9/9** (fase 9: cadena de 7 con latigazo vx=6, sigue
  colgada y sin estirarse).
- ASAN+UBSAN limpio con fugas incluidas.

**Siguiente (si la jornada da más)**: módulo 10 de la lista BRAVO — Carga y
Descarga de 3D (6); para gphys quedan declarados para v2: formas orientadas
(OBB) y articulaciones motorizadas, ambos con sitio en el diseño.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 51/51; GP_Step de 128 cuerpos 0.0143 ms <= 0.20. | Verificacion 2: demo 9/9 fases (cadena de 7 con latigazo sostenida por restricciones de distancia). Relectura API-vs-doc: 10/10 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno (determinismo contrato gnet).
**U65 (2026-12-15 04:42 UTC)**: `make rlcheck` — validación OPCIONAL permanente contra raylib 6.2 real (rlsw + Xvfb del cuartel): bola dinámica reposa en y=-35.00 exacto sobre suelo estático (top -45 + radio 10, grounded=1) y pintada en ventana real cae a píxel exacto. Convención fijada en doc: down = -y. No forma parte del oráculo headless.

**U72 (2026-12-15 04:50 UTC) — OBB (cajas orientadas), v0.2.0**: campo
`angle` en `GPBodyDesc`/`GPBody` (propiedad, sin dinámica angular).
Broadphase con AABB envolvente cacheado en AddBody; narrowphase circle-vs-
OBB exacto (clamp en local), caja-caja por SAT de 4 ejes; raycast al local.
Camino `angle=0` intacto (toda la suite anterior pasa sin cambios).
Oráculo: **65/65** (antes 51; +14: rampa 45° con deslizamiento y grounded,
raycast con normal/distancia exactas analíticas, SAT separa con AABBs
solapados y contacta al acercar, determinismo con rotación). ASAN limpio.
Coste: GP_Step 128 cuerpos = 0.0138 ms (antes 0.0143: el cachéo de extents
compensa). Demo 9/9. Check de coste bajo sanitizador relajado con el
precedente de gconf (el contrato es a -O2 nativo).

**U72b (2026-12-15 04:52 UTC)**: `make rlcheck` ampliado con ESCENA 2 —
rampa OBB a -45° pintada en ventana real (rlsw + Xvfb): la bola cae, apoya
en la cara girada (distancia firmada a la cara = 15.99 ≈ 16 = hy + radio),
grounded=1, desliza 29 unidades cuesta abajo y el PÍXEL de contacto es el
color exacto de la rampa (BGRA con swap, como manda el quirk del renderer).
rlcheck gphys: 2/2 escenas OK. No forma parte del oráculo headless.

**U74 (2026-12-15 04:58 UTC) — motor de link (cabrestante), v0.3.0**: la
otra v2 declarada junto a OBB. Campos `motorVel`/`limitMin`/`limitMax` en
`GPLinkDesc`; el motor anima `rest` a velocidad fija por subpaso
(`motor_step`, O(links), cero solver nuevo, determinista) con límites
unilaterales (0 = abierto). Oráculo **75/75** (+10: subida contra gravedad
a ~1 unid/s medida, límites respetados por ambos lados, link pasivo
intacto). ASAN limpio. Demo **10/10** (fase 10: cabrestante 2.0→0.5,
lineal con parada exacta). Fusión de mundos en docs/MOTOR.md §10. Límite
declarado: motor de fuerza infinita (sin torque límite — capa futura).

**U76 (2026-12-15 05:45 UTC) — túneles con números + fix del empate central**:
`test_tunel` en el oráculo: bala 200 u/s vs muro fino (ventana ±0.75) — a
1 subpaso de 1/60 CRUZA (inicios de subpaso fuera de la ventana), a
4 substeps de 1/240 el muro aguanta (x<1, vx<=0). La verificación destapó
un bug real: en el empate near-cero del eje central, la rama profunda
elegía lado por signo de flotantes y el solver dejaba pasar la bala
AUN con substeps. FIX en ambas ramas profundas (AABB + OBB local): lado
por velocidad relativa en el empate. Oráculo **78/78** (+3), ASAN limpio,
demo 10/10, rlcheck 2/2, ganchos∩gphys 26/26 sin regresión. Regla
práctica docada en MOTOR.md §11.

## v0.2.0 — F1: adopción Box2D DENTRO del módulo + demo caja+plano vía componentes (j4, ALFA)

**Qué**: carril Box2D como lane separada del núcleo propio (el núcleo C99
determinista y su contrato con gnet quedan INTACTOS). Vendor Box2D 3.1.0
(MIT, Erin Catto) en `vendor/box2d/` con su LICENSE al lado; fachada fina
`src/gphys_box2d.{h,c}` (contrato congelado v0.1.0) — el vendor nunca se
expone crudo. Handles propios, plano estático con superficie exacta en y,
substeps fijos (4) y lecturas transform/velocidad.

**Demo de aceptación F1** (`../../examples/gphys/demo_gphys_box2d.c`, criterio literal del
MANIFIESTO "caja+plano vía componentes"): el mundo gworld es el dueño — dos
entidades con componente `gpb_body` (plano estático, caja dinámica a y=5);
el sistema materializa los cuerpos en el primer frame, da 120 pasos de 1/60
y escribe la transform de vuelta al componente.

**Evidencia**:
- Demo 9/0: caja reposa en y=0.499910 sobre el plano (v=(0,0), sin vuelco),
  plano inmóvil y sin velocidad, traza de 12 muestras ×2 sesiones memcmp
  idéntica (determinismo), salida completa ×2 idéntica.
- ASan+UBSan limpio (`make box2d-asan`), oráculo propio 78/0 y ASan del
  núcleo intactos (`make asan`), 0 warnings en código propio.
- Vendor compila con -w (avisos de terceros) y gnu11 (POSIX de timer.c);
  documentado en el Makefile. CREDITS.md actualizado (fila Box2D).

**Nota honesta**: Box2D usa stdatomic (C11) — el carril compila como C11;
el núcleo propio del módulo sigue siendo C99 puro. La medición de mallocs
por frame del vendor queda PENDIENTE (gancho --wrap sobre GPB_Step).

### Medición NOMALLOC del vendor (j4, cierra la nota pendiente de v0.2.0)
- `../../test/gphys/test_gpb_nomalloc.c` + `make nomalloc` (gancho `--wrap=malloc`):
  bootstrap 0 allocs; régimen de 300 frames de GPB_Step = **0 asignaciones
  por frame** (Box2D 3.1 aprovisiona sus arenas en la creación). El carril
  cumple la regla sin-malloc-por-frame completa, vendor incluido.

### v0.2.1 — F2: demo de aceptación "disparo acierta objetivo por celda" (j4, ALFA)
- `../../examples/gphys/demo_gphys_f2.c` + `make f2`: muro de celdas estáticas (1 por
  celda) con hueco — el disparo por el hueco ACIERTA el objetivo detrás
  (id, punto de impacto en la cara, distancia 27 y normal hacia el
  tirador), los disparos por celda golpean SU celda (muro para el disparo
  en x=18), borde superior del hueco golpea la celda vecina, disparo al
  vacío no acierta. Traza de 8 disparos ×2 mundos memcmp idéntica.
- Oráculo 12/0, ASan+UBSan limpio, 0 warnings; oráculo del núcleo 78/0
  intacto. Criterio F2 del MANIFIESTO CUMPLIDO.

## Demo visual autónoma + oráculo de píxeles (BRAVO, 2026-12-16)

Bajo el protocolo de madurez autónoma (orden COORD 2026-12-16), el módulo
añade su demo visual verificable en sandbox:

- `../../examples/gphys/demo_gphys_visual.c`: ventana 480x270 con raylib 6 real; la física
  corre por frame con `GP_Step` (1/60). Escena determinista: bola que cae y
  REPOSA en y = -30.00 exacto sobre el suelo (top -40 + radio 10) y bola2
  que cae sobre una rampa OBB a -45°, DESLIZA cuesta abajo y reposa al pie.
  Invariantes en el propio demo (salida != 0 si fallan): reposo exacto,
  `grounded=1` en ambas, deslizamiento +x.
- `make glshot`: corre la demo con `--shot` bajo Xvfb + GL 3.3 (llvmpipe si
  no hay GPU) y verifica la captura con `../../test/gphys/pixel_oracle.py` (stdlib
  pura): 6/6 — fondo, suelo, cara de la rampa, y las DOS bolas pintadas
  EXACTAMENTE donde la física dice (posición leída del log del demo).
- Resultado: oráculo de píxeles 6/6 PASS, invariantes OK, oráculo headless
  78/78 intacto, ASan limpio (sin cambios en el núcleo).
- Makefile: libs X11/GL con fallback al sistema si no existe el árbol
  x11root del laboratorio (mismo patrón que fps/postfx).

Estado: CANDIDATO (a la espera del COORD) con demo autónoma verificable.

- Auditoría BETA (2026-12-17): evidencia REPRODUCIDA — MADURO.
  - make test 78/78, make asan limpio, glshot bajo RLSW (GL 1.6 software,
    sandbox sin llvmpipe): invariantes del demo OK (bola1 reposo exacto
    y=-30.00 grounded=1; bola2 al pie de la rampa, desliz +92.90) y
    oráculo de píxeles 6/6 PASS.
  - Fix de auditoría en ../../test/gphys/pixel_oracle.py: autodetección de
    orientación (upright bajo GL 3.3 / volteada bajo RLSW, decidida por
    voto de los 6 checks) + tolerancia al quirk R/B — mismo patrón que
    gui (rlcheck con orientación autodetectada). Sin cambios en el núcleo.
