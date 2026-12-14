# ROADMAP.md — de rlight v0.7 a un motor de iluminación completo

Pasos desde donde estamos hasta un motor de iluminación completo. Todo lo
listado son capacidades de ILUMINACIÓN: propagar luz, bloquear luz, hornear
luz, emitir luz y responder a la luz. Criterios fijos del módulo: muy muy
ligero (Celeron 847, 2 GB RAM), técnicas retro primero, reciclable 2D/3D,
API honesta.

---

## Estado actual (v0.7.1)

| Capability | Estado |
|---|---|
| Luz-componente con estado (estilo Quake, fade, flicker, spot, dueño) | ✅ núcleo |
| Campo en rejilla con estela (fósforo) y oclusión por LOS | ✅ núcleo |
| Cuantizado retro + lightmap bilinear | ✅ |
| 2D: velo con sombras + emisores + glows | ✅ |
| 3D: charco del suelo + bloom + sombras proyectadas Blinn (box/sphere/points/model) | ✅ |
| Sombras POR LUZ (sombras de colores emergentes) | ✅ |
| Luces estáticas horneadas (coste cero) + apagón total dinámico | ✅ |
| Anclaje de luces a cuerpos (Attach) | ✅ |
| Paredes con luz y sombras (mini-lightmaps) | ✅ (bug raíz del xform resuelto en v0.7.1) |
| Vertex lighting agnóstico a planos (PS2/GCN) con albedo por pieza | ✅ |
| Tests headless (27) + verificación por píxel en sandbox | ✅ |

---

## FASE 2 — Presupuesto y robustez

1. **LOD de luces.** `RL_MAX_LIGHTS` es fijo (32) y el coste crece con el
   número de luces propagadas. Presupuesto dinámico: las N más cercanas a la
   cámara se propagan completas, las siguientes con radio reducido, las
   lejanísimas solo glow (el "light budget" de Quake 3).
   *Aceptación: 64 luces en escena, 8 completas, sin bajón en el Celeron.*
2. **Culling de propagación por sala.** `RL3D_Room(minX,minZ,maxX,maxZ)`
   acota el splat: la luz no propaga fuera de su sala ni gasta en hacerlo.
   *Aceptación: 2 salas separadas, coste cruzado cero.*
3. **Tests de oro con GPU** en el sandbox (capturas automáticas + diff por
   umbral): que un cambio del motor no vuelva a romper las paredes
   silenciosamente (lección v0.6→0.7.1).
4. **Perfilado en el Celeron 847** por fase (splat / sombras / pack /
   subidas) con la telemetría F1, publicado como contrato en MOTOR.md.
5. **API freeze 0.8**: nombres y convenciones 2D/3D unificados, lo interno
   marcado como interno.

## FASE 3 — Luces de área (superficies que emiten luz)

1. **Luces de área.** Hoy toda luz es un punto/spot. Añadir la luz que nace
   de una SUPERFICIE (una línea de neón, una boca de lava, un panel): se
   declara como segmento/rectángulo emisor y siembra el campo desde cada
   celda de la superficie.
   - Reciclaje directo: la pared ya es una rejilla con splat; el emisor de
     área usa la misma rejilla invertida (en vez de recibir, emite).
   - *Aceptación:* una línea de neón en el techo ilumina el suelo debajo con
     su forma (banda, no círculo).
2. **Color emisivo por celda** de esa superficie (una lava con zonas
   naranjas y zonas amarillas ilumina con su variación).

## FASE 4 — Sombras y oclusión de segundo nivel

1. **Penumbra variable.** La penumbra actual es un hull expandido 3×3 fijo;
   escalar su radio con la distancia luz-objeto (más lejos el receptor,
   sombra más blanda).
2. **Sombras en el vertex light.** El vertex lighting no ocluye. Factor de
   oclusión por luz muestreando el segmento luz→vértice contra los
   oclusores XZ existentes, activable por mesh.
3. **Auto-oclusión y AO horneada.** Esquinas interiores con sombra de
   contacto: ambient occlusion falsa horneada donde la geometría se cierra
   sobre sí misma (baked AO de toda la vida).

## FASE 5 — Iluminación global horneada

1. **GI de 1 rebote.** El motor ya tiene raycast LOS y bake: hornear el
   REBOTE (cada celda iluminada re-emite una fracción a sus vecinas,
   N iteraciones a load-time). Radiosity de manual, la técnica con la que
   se iluminaba Quake.
   *Aceptación: un pasillo en L recibe luz en el codo sin luz directa.*
2. **Color bleeding horneado.** El mismo rebote transportando COLOR: la
   pared roja tiñe el suelo vecino.
3. **Re-bake incremental.** Cambiar una estática sin re-hornear el nivel:
   aporte por luz guardado separado, fusión por max().

## FASE 6 — v1.0 del módulo

1. **API de lectura del campo.** `RL3D_Sample(x, y, z)` / `RL2D_Sample(x, y)`:
   nivel y color de luz en cualquier punto del mundo — el módulo expone su
   resultado y nada más.
2. **API congelada y documentada** (API.md al día, semántica y límites de
   cada llamada).
3. **Tests de oro con GPU** y presupuesto de coste publicado como contrato.
4. **Demos 2D/3D como especificación visual** del módulo.

---

## Orden y porqués

2 antes que 3-5: cada capacidad nueva multiplica el coste por frame; sin
presupuesto y culling el módulo se degrada cuando el nivel tiene más luces.
3 antes que 4-5: emitir luz desde superficies es la carencia conceptual más
visible (hoy un neón solo es un glow). 5 al final de las capacidades porque
hornea y depende de que estáticas y salas (Fase 2) estén maduras. 6 cierra
porque un motor sin API de lectura ni contrato de coste no está completo.

## Riesgos conocidos

- El software renderer del sandbox miente respecto de la GPU real (historia
  v0.6→v0.7.1): toda capacidad se valida en las DOS rutas.
- El Celeron 847 es juez y parte: cada fase demuestra su coste en él antes
  de fusionarse (telemetría F1).
- Arreglos estáticos (`RL_MAX_LIGHTS`, rejillas): la Fase 2 decide si crecen
  a heap o quedan fijos (fijo = cache friendly = retro; recomendación
  inicial: quedan fijos).
