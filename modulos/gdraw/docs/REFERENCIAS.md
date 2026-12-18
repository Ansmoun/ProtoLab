# gdraw — REFERENCIAS (puertas 1-2, unidad F2 #8 del catálogo §6.10)

Unidad: **líneas/AABB/OBB/esferas/texto con presupuesto**. Notas del
catálogo (persistente vs instantáneo, profundidad debug) entran al diseño.
Referencia del catálogo: Godot (debug shapes) — **SIN ficha cuartel**
(anotado honestamente, precedente Irrlicht en gmesh): lo que sigue cruza
las fichas que SÍ existen y aplican.

## Qué adoptamos (fichas cuartel, con citas)

**id Tech 4 T7 `alfa-T7-frame-memory.md` — canales desechables por frame.**
"todo lo temporal se asigna de la cadena y se recicla de golpe cambiando el
puntero de alloc al inicio del frame siguiente" y el highwater de memoria
por frame "se AUDITA gratis". ADOTAMOS: la lista de primitivas de gdraw es
memoria de frame — Begin la reinicia de golpe (cero frees individuales, cero
fragmentación) y el contador de descartes por presupuesto es el highwater
auditable de la unidad. NO copiamos: bump allocator con cadena de bloques
(nuestros pools son fijos y estáticos), lista de comandos con inserción al
frente (no hay backend aquí).

**bgfx B2 `alfa-B2-views-orden-frame.md` — orden determinista del frame.**
"el juego encola draw calls con un encoder y bgfx ordena todo el frame con
una clave de 64 bits"; SortSequence = "orden de envío — determinista".
ADOTAMOS: las primitivas de gdraw conservan el ORDEN DE ENVÍO exacto (el
consumidor dibuja lo que el programador apiló, sin reordenar) y cada
primitiva lleva su flag de profundidad como dato (el backend decide
depth-test; gdraw no interpreta). NO copiamos: claves de 64 bits ni views
(eso es del orden del frame del backend, no del contenedor de debug).

**camera S3 `alfa-S3-sintesis-camera.md` — frustum como dato.** La cámara
alimenta la view; gdraw es consumidor análogo a gbatch: jamás recalcula
proyección. El texto flotante guarda su posición 3D como dato (el ancla la
proyecta el backend). NO copiamos: anchor modes 2D ni smoothing (fuera de
alcance de debug draw).

**gsprite / gbatch (módulos de la casa) — contratos verificados de la
casa.** De gbatch: techo honesto con error contable (Push fuera de techo =
LLENO, el frame sigue válido) y consultas que congelan el frame cerrado
(nunca estado a medias). De gsprite/gprofile: pools fijos, cero malloc,
determinismo bit a bit verificado con reloj/azar ausentes.

**Godot (debug shapes) — SIN ficha cuartel.** Del conocimiento general del
catálogo (referencia declarada): canales separados de shapes instantáneos
(un frame) y persistentes (sobreviven hasta clear). Se ADOPTA la idea de
dos canales con lifetime explícito; la verificación será contra NUESTRO
modelo espejo, no contra código de Godot (no hay ficha que lo cite).

## Qué descartamos y por qué

- **Mallas de debug arbitrarias / triggers con física**: gdraw dibuja
  primitivas geométricas de la casa; la colisión es de gphys.
- **Texto con rasterizador propio**: gdraw encola entradas de texto
  (posición + cadena + color); los glifos los pone el backend con la fuente
  del motor. El núcleo no toca píxeles.
- **Antialiasing / grosor de línea**: decisión del backend; gdraw emite
  segmentos.
- **Culling de primitivas de debug**: el presupuesto de la cola ES el
  control de coste (0.3 ms del catálogo, traducido a techo de segmentos
  auditado); cullear debug contra el frustum añade estado que el dibujante
  no pidió (Godot dibuja todo lo encolado).
- **Crecimiento dinámico de la cola**: techo fijo honesto, filosofía de la
  casa; LLENO es información, no excepción.
