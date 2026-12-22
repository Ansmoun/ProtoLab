# ROADMAP.md — de rlight v0.7 a un motor de iluminación completo

Pasos desde donde estamos hasta un motor de iluminación completo. Todo lo
listado son capacidades de ILUMINACIÓN: propagar luz, bloquear luz, hornear
luz, emitir luz y responder a la luz.

**La optimización es el eje del roadmap, no un remate.** Cada fase se mide
primero por su coste y después por su capacidad: una técnica que no demuestra
su coste en el Celeron 847 (2 GB RAM) antes de fusionarse no entra. Las
técnicas retro no son estética: son las únicas cuyo coste es conocido,
acotado y predecible frame a frame.

---

## Principios de optimización (aplican a TODA fase)

Heredados de cómo iluminaban Quake, Doom 3, PS2 y GameCube, y ya en uso en
v0.7.1. Toda decisión nueva se justifica contra esta lista:

1. **Presupuesto fijo, no "lo más rápido posible".** Frame objetivo: 16.6 ms
   en Celeron 847 (2 núcleos, sin SSE4). El motor reserva su trozo (splat,
   sombras, pack, subidas) y cada fase declara cuánto consume de ese trozo.
   Si una capacidad excede su reserva, se recorta o no entra.
2. **Hornear lo estático (coste cero por frame).** Todo lo que no se mueve
   se calcula una vez en load-time: lightmaps de paredes, apagones, AO, GI.
   El tiempo de carga se paga una vez; el frame nunca lo paga.
3. **Culling antes de calcular.** El píxel/celda/luz más barato es el que no
   se procesa. Salas, LOD de luces y radio de propagación son recortes
   previos al trabajo, no después.
4. **Rejilla y arreglos estáticos = cache friendly.** Sin malloc en el frame
   (v0.7.1 ya cumple: `RL_MAX_LIGHTS` fijo, campos en arreglos contiguos).
   Los datos calientes (celda activa, luz activa) viven juntos en memoria.
5. **Cuantizar todo.** Bytes, no floats, en el campo y en los lightmaps:
   4× menos ancho de banda en subidas y en lecturas de caché. La cuantización
   retro (127 niveles de caída) es también un límite de memoria.
6. **Reciclaje 2D/3D.** Un algoritmo escrito dos veces es un algoritmo
   optimizado a medias. Splat, LOS, bake y campo son UNA lógica con dos
   salidas; optimizarla una vez optimiza ambas demos.
7. **Medir antes de creer.** Ninguna optimización entra "porque debería ser
   más rápido": telemetría F1 + perfilado por subsistema en el Celeron,
   capturas por píxel en sandbox (llvmpipe miente respecto de la GPU real).

---

## Estado actual (v0.7.1) y coste ya pagado

| Capability | Estado | Coste actual |
|---|---|---|
| Luz-componente con estado (estilo Quake, fade, flicker, spot, dueño) | ✅ núcleo | O(luces) por frame |
| Campo en rejilla con estela (fósforo) y oclusión por LOS | ✅ núcleo | splat por luz |
| Cuantizado retro + lightmap bilinear | ✅ | bytes, no floats |
| 2D: velo con sombras + emisores + glows | ✅ | 1 render target |
| 3D: charco del suelo + bloom + sombras proyectadas Blinn | ✅ | 1+1 subsistemas |
| Sombras POR LUZ (sombras de colores emergentes) | ✅ | por luz activa |
| Luces estáticas horneadas (coste cero por frame) | ✅ | 0 en frame |
| Vertex lighting agnóstico a planos (PS2/GCN) | ✅ | O(vértices visibles) |
| Tests headless (27) + verificación por píxel en sandbox | ✅ | fuera del frame |

---

## FASE 2 — Presupuesto de luces y culling (el frame escalable)

> **COMPLETA en v0.8.0** (budget LOD + salas + tests de oro + perfilado +
> freeze de API; contrato medido en ENGINE.md 5j; Celeron pendiente del admin).

**Objetivo de optimización: que el coste NO crezca linealmente con el número
de luces del nivel.** Hoy cada luz viva propaga completa; con 64 luces el
Celeron cae. Esto es exactamente el problema que Quake 3 resolvió con el
*light budget*, y es previo a toda capacidad nueva porque cada una de las
siguientes multiplica el coste.

1. **LOD de luces (light budget).** N luces más cercanas al receptor se
   propagan completas; el siguiente grupo con radio recortado (potencia de
   2, así el splat es un desplazamiento de bits); las lejanísimas quedan en
   glow ya horneado. Sin mallocs, sin listas dinámicas: índices en arreglo
   fijo reordenados por distancia (insertion sort de 32 elementos = nanosegundos).
   *Aceptación: 64 luces en escena, 8 completas, mismo frame budget que hoy
   con 8 — medido en el Celeron.*
2. **Culling de propagación por sala.** `RL3D_Room(minX,minZ,maxX,maxZ)`
   acota el splat: la luz muere en el borde de su sala y no gasta ni un
   splat fuera. Recorte O(1) por luz (comparación de coordenadas) que
   elimina trabajo O(celdas).
   *Aceptación: 2 salas separadas, coste cruzado cero en la telemetría.*
3. **Tests de oro con GPU** (capturas automáticas + diff por umbral): el
   guardián de optimización — que ningún "ajuste" de velocidad rompa
   silenciosamente la salida visual (lección v0.6→v0.7.1: el bug del xform
   sobrevivió porque nada comparaba píxeles).
4. **Perfilado publicado como contrato.** Telemetría F1 desglosada por
   subsistema (splat / sombras / pack / subidas GPU / vertex), medido en el
   Celeron y escrito en ENGINE.md como número que las siguientes fases no
   pueden romper.
5. **Decisión de memoria sellada: arreglos estáticos.** `RL_MAX_LIGHTS` y
   rejillas quedan fijos (heap solo si un nivel real lo exige, y entonces
   reservado UNA vez en load-time, nunca por frame). Fijo = direcciones
   estables = cache friendly = retro.
6. **API freeze 0.8** con sus convenciones de coste documentadas (qué
   función cuesta qué, qué es llamable por frame y qué solo en load-time).

## FASE 3 — Luces de área (superficies que emiten luz)

> **COMPLETA en v0.9.0** (emisor de segmento con splat de origen extendido,
> 1 slot del budget, vertex light por segmento, horneado de estáticas, golden
> propio `area_neon`; contrato medido en ENGINE.md 5k: +0.13 ms / ~6× más
> barato que 20 luces puntuales). Item 2 (color emisivo por celda) queda
> documentado para fase posterior.

**Objetivo de optimización: la forma de la luz sin coste de forma.** Una
lámpara de área real (n far-lights por superficie) destroza el budget; la
solución retro es hornear la ESTRUCTURA y propagar barato.

1. **Emisor de área = splat desde una rejilla, no N luces.** La pared ya es
   una rejilla con splat: el emisor de área invierte esa misma rejilla (en
   vez de recibir, emite). Coste: un solo pase de splat con origen extendido,
   NO un bucle de luces por celda.
   *Aceptación: una línea de neón en el techo ilumina el suelo con su forma
   (banda, no círculo) y cuesta como UNA luz, no como 20.*
2. **Color emisivo por celda** horneado en load-time (una lava con zonas
   naranjas y amarillas): la variación es una textura de emisión leída en el
   mismo pase, coste marginal cero.
3. **Reutilización del LOD:** un emisor de área cuenta como 1 luz en el
   budget de la Fase 2, no como sus celdas.

## FASE 4 — Sombras y oclusión de segundo nivel

> **COMPLETA en v0.10.0/v0.11.0.** (1) Penumbra variable por triángulos
> semejantes — un float por shape, cero pasadas nuevas (v0.10.0). (2)
> Oclusión del vertex light por muestreo de segmento con early-out, F9 en
> la demo, OFF por defecto (v0.10.0). (3) AO horneada en load-time —
> `RL3D_BakeAO`: contacto de esquinas multiplicado en la base horneada,
> coste por frame CERO verificado (base=0.04 ms sin cambio, v0.11.0). Bono
> medido: LOS horneado por luz + DDA + culling por bloques — tener sombras
> reales en el campo cuesta +0.12 ms (ENGINE.md 5l).

**Objetivo de optimización: sombra blanda sin buffers extra.** Shadow maps
(estándar moderno) cuestan una pasada de render + una textura por luz:
inaceptable aquí. Las técnicas retro obtienen la penumbra de los datos que
ya existen.

1. **Penumbra variable desde el LOS existente.** El hull expandido 3×3 fijo
   se escala con la distancia luz-objeto: la sombra ya sabe dónde está, solo
   hay que ensanchar su borde en función de un radio precalculado por luz
   (un float por luz, un multiplicador en el hull — sin nuevas pasadas).
2. **Oclusión en el vertex light por muestreo de segmento.** Muestrear el
   segmento luz→vértice contra los oclusores XZ YA existentes (los mismos
   del LOS del campo): 3-4 muestras por vértice con early-out cuando la
   primera muestra ya bloquea. Activable por mesh; meshes sin oclusores
   cercanos pagan cero (culling por rejilla de oclusores).
3. **AO horneada (coste cero por frame).** Esquinas interiores con sombra de
   contacto calculada en load-time contra la geometría estática y horneada
   en el lightmap/vertex color que ya se sube. El frame no sabe que existe.

## FASE 5 — Iluminación global horneada

> Items 1, 2 y 3 **COMPLETOS en v0.12.0/v0.14.0** (`RL3D_BakeGI`: cada celda
> iluminada de la horneada re-emite una fracción a sus vecinas REUSANDO el
> splat con su LOS — el rebote respeta oclusores y transporta COLOR; todo en
> load-time, el frame no cambia ni un ms — verificado base=0.04 ms).
> Aceptación medida: codo en L recibe luz sin ruta directa (0 → 11).
> Item 3 (re-bake incremental): `RL3D_RebakeStatic(id)` — planes por luz,
> mover una estática re-hornea SOLO su trozo; pixel-idéntico al bake completo.

**Objetivo de optimización: GI barata por construcción — todo en load-time,
cero por frame.** La radiosity de manual (Quake) es la única GI cuyo coste
en runtime es literalmente nulo: se hornea.

1. **GI de 1 rebote reusando el bake.** El motor ya tiene raycast LOS y
   bake: cada celda iluminada re-emite una fracción a sus vecinas, N
   iteraciones en load-time. Arreglos contiguos, orden de barrido secuencial
   (prefetch gratis), sin estructuras dinámicas.
   *Aceptación: un pasillo en L recibe luz en el codo sin luz directa, y el
   frame budget no cambia ni un milisegundo.*
2. **Color bleeding horneado** en la misma iteración (el rebote transporta
   color: la pared roja tiñe el suelo): mismo pase, mismo coste.
3. **Re-bake incremental.** Aporte por luz guardado separado en load-time y
   fusionado con techo: cambiar una estática re-hornea SOLO su trozo, no el
   nivel. El coste de edición se paga por luz tocada, no por mapa.
   *COMPLETO en v0.14.0: planos L/R/G/B por luz (`stOne`), `bake_one` +
   `merge_statics` (suma con techo, asociativa — pixel-idéntica al bake
   secuencial), `RL3D_RebakeStatic(id)` re-aplica AO/GI si estaban horneadas.*

## FASE 6 — v1.0 del módulo

**Objetivo de optimización: cerrar el contrato.** Un motor sin números
publicados no está terminado.

1. **API de lectura del campo — COMPLETA en v0.13.0 (3D).**
   `RL3D_Sample(x, z)` / `RL3D_SampleColor(x, z, &out)`: lectura O(1)
   indexando la rejilla ya cuantizada (gameplay: sigilo, IA que ve la luz,
   mecánicas). Verificada pixel-idéntica (goldens 3/3 sin regenerar).
   `RL2D_Sample` pendiente (el 2D está congelado en v0.4.3).
2. **API congelada y documentada** (API.md al día) con el coste de cada
   llamada: qué es O(1), qué es O(luces), qué es load-time only. — AL DÍA
3. **Presupuesto publicado como contrato** en ENGINE.md: ms por subsistema
   medidos en sandbox; **Celeron 847 pendiente del admin** (la v1.0.0
   espera ese número).
4. **Tests de oro con GPU** como puerta de toda fusión futura. — ACTIVA
5. **Demos 2D/3D como especificación visual** del módulo. — EN docs/
6. **Spot en vertex light y cabeceo 3D** (mejora anotada, v0.14): hoy el cono
   del spot (`RL3D_SetSpot`) moldea el campo del suelo/muros, pero la vía
   vertex light trata TODA luz como omnidireccional, y la dirección vive en
   XZ (sin cabeceo: una linterna no apunta arriba/abajo). Mejora en dos
   piezas: (a) el vertex light evalúa el MISMO test de cono (dot ≥ cosAp)
   por vértice — 2 mults y un compare por luz y vértice, barato en low-poly;
   (b) `dir` pasa a Vector3 con pitch (el cono en el campo XZ se acota con
   el proyectado). Caso de uso: faros de coche y linternas que iluminan los
   cuerpos de forma direccional, no solo el suelo.

---

## Orden y porqués (orden de optimización, no de características)

- **2 primero** porque cada capacidad posterior multiplica el coste por
  frame; presupuesto y culling son el suelo sobre el que todo lo demás se
  puede pagar. Optimizar después de añadir capacidades es rehacerlas.
- **3 después** porque su diseño (splat único, no N luces) SOLO es correcto
  si el budget de la Fase 2 ya existe para medirlo.
- **4 y 5** son las que más temptation tienen de coste moderno (shadow maps,
  SSAO); su razón de ser aquí es demostrar que las técnicas retro logran el
  efecto con los datos ya existentes. Por eso van tarde: requieren que
  bake, salas y budget estén maduros para no duplicar datos.
- **6 cierra** porque un motor sin API de lectura ni contrato de coste
  medido no está completo.

## Riesgos conocidos

- El software renderer del sandbox miente respecto de la GPU real (historia
  v0.6→v0.7.1): toda capacidad y toda optimización se valida en las DOS
  rutas, con capturas por píxel como red de seguridad.
- El Celeron 847 es juez y parte: cada fase demuestra su coste en él antes
  de fusionarse (telemetría F1, contrato de la Fase 2). Una optimización que
  no mejora el número medido no se fusiona.
- Arreglos estáticos: la Fase 2 sella la decisión (recomendación: fijos,
  cache friendly, retro).
