# ROADMAP.md — de rlight v0.7 a un motor de iluminación completo

Dónde estamos, qué falta y en qué orden. El criterio que gobierna TODO el
roadmap es el mismo del prototipo: **muy muy ligero** (corre a 60 fps en un
Celeron 847 con 2 GB de RAM), **técnicas retro primero** (lo barato de
1996-2004 antes que lo caro de hoy), **reciclable** (el núcleo se comparte
entre 2D y 3D), y **API honesta** (límites declarados, números ajustables).

---

## Estado actual (v0.7.1) — lo que YA tenemos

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
| Telemetría de demo (FPS, unlock, lightmap, fases) | ✅ |
| Tests headless (27) + verificación por píxel en sandbox | ✅ |

**Lo que aún NO hace** (y define el roadmap): vertex light sin sombras, sin
GI, sin niebla/volumétricos, sin specular/reflejos, sin normal mapping 2D,
sin multi-habitación, sin herramientas de escena, sin presupuesto dinámico
de luces.

---

## FASE 2 — Consolidación: presupuesto y robustez
*(antes de añadir features, que el motor se sostenga solo)*

1. **Presupuesto dinámico de luces.** `RL_MAX_LIGHTS` es fijo (32). Añadir
   LOD de luces: las N más cercanas a la cámara se propagan completas, las
   siguientes con radio/rejilla reducida, las lejanísimas solo glow.
   - *Porqué retro:* los juegos de la época priorizaban luces por distancia
     (el "light budget" de Quake 3: 4 luces por superficie).
   - *Aceptación:* 64 luces activas en escena, 8 completas, sin bajón en el
     Celeron.
2. **Culling por habitación/portal.** Las luces no deben propagar fuera de
   su sala. Un `RL3D_Room(minX,minZ,maxX,maxZ)` que acota el splat.
   - *Aceptación:* 2 salas separadas, la luz de una no ilumina la otra
     (ni gasta).
3. **Tests con GPU real en el sandbox** (capturas automáticas con diff por
   umbral contra capturas de oro) para que un cambio del motor nunca vuelva
   a romper las paredes sin que nos demos cuenta (lección v0.6-0.7.1).
4. **Perfilado serio en la máquina objetivo** (Celeron 847): medir por fase
   (splat / sombras / pack / subidas) con la telemetría, y fijar los números
   como contrato en MOTOR.md.
5. **API freeze 0.8:** revisar nombres (`Apply*` vs `Draw*`), unificar
   convenciones 2D/3D, marcar lo interno como interno.

## FASE 3 — Material y superficie: que la luz RESPONDA al material

1. **Mapas emisivos.** Materiales con textura emisiva (letras de neón, lava,
   pantallas) que además SIEMBRAN luz en el campo desde su color medio.
   - *Porqué retro:* el "fullbright" de Quake: la textura brilla, la luz que
     emite se calcula una vez por frame, no por píxel.
2. **Specular falso.** Un término especular barato por VÉRTICE en
   `RL3D_VertexLight` (medio vector cámara, exponente fijo): brillos en
   metal/humedad sin shaders nuevos.
   - *Aceptación:* el suelo mojado "destella" al pasar la luz.
3. **Normal mapping 2D.** Normales por sprite (generadas desde heightmap o
   a mano) para que el velo 2D reaccione a relieves — LA técnica "moderna
   barata" del renacimiento pixel-art.
   - *Porqué:* reutiliza el campo existente; solo cambia el muestreo del
     nivel por celda según la normal del texel.
4. **Agua y superficies reflectantes falsas.** Reflejo barato: dibujo
     espejado del charco + wobble de UV (Water Effect de los 90), no
     cubemaps.
   - *Aceptación:* la antorcha se refleja en el charco de agua ondulando.

## FASE 4 — Sombras y oclusión de segundo nivel

1. **Sombras suaves con penumbra variable.** Ya hay penumbra 3×3 fija;
   ampliar el radio de penumbra con la distancia luz-objeto (los juegos
   modernos lo llaman PCSS; la versión retro es escalar el hull expandido
   que ya existe).
2. **Sombras para el vertex light.** El vertex lighting no ocluye. Opción
   barata: factor de oclusión por luz vía los shapes existentes (muestrear
   el segmento luz→vértice contra los oclusores XZ del suelo) activable por
   mesh ("este NPC proyecta hasta en su propio shading").
3. **Auto-oclusión de paredes.** Hoy una pared no proyecta sobre otra pared
   ni sobre sí misma; extender el raster de muros para que las esquinas
   interiores den sombra de contacto (ambient occlusion falsa: oscurecer el
   vértice/con la geometría cercana — el "baked AO" de toda la vida).
4. **Sombras de contacto (blob + decal).** Además de las planares: elipse
   suave bajo cada cuerpo (Thief, PS1) para cuerpos que no quieren hull.

## FASE 5 — Atmósfera: lo que hace que una sala se SIENTA iluminada

1. **Niebla retro por distancia** (fog por vértice con curva ajustable,
   color ligado al ambient) — casi gratis en vertex light.
2. **Light shafts falsos.** Billboards/conos aditivos alineados a la luz
   (los "god rays" de Silent Hill son billboards, no raymarching).
3. **Partículas iluminadas.** Un mini sistema de partículas (polvo, brasas)
   que muestrea EL CAMPO: cada partícula lee el nivel de luz de su celda y
   se dibuja con ese color. Cero luces nuevas; el polvo brilla donde hay luz.
4. **Luz volumétrica barata en el campo.** El charco actual es plano (y=0);
   añadir "grosor": splat con altura (ya existe `dy` en el splat) para
   columnas de luz suaves alrededor de la fuente.
5. **Estela 3D de cuerpos luminosos** (la estela del pool ya existe; faltan
   los ribetes: la 2D la hace mejor que la 3D hoy).

## FASE 6 — Global illumination barata

1. **Baked GI de 1 rebote.** El motor ya tiene raycast LOS y bake de
   estáticas: hornear además el REBOTE (cada celda iluminada re-emite una
   fracción de su luz a sus vecinas, N iteraciones a nivel load-time).
   Es radiosity de manual, la técnica con la que se iluminaba Quake.
   - *Aceptación:* un pasillo en L recibe luz en el codo sin luz directa.
2. **Color bleeding horneado.** La pared roja tiñe el suelo vecino: sale
   gratis del rebote si el rebote transporta COLOR.
3. **Re-bake incremental.** Cambiar una estática sin re-hornear todo el
   nivel (bake por luz, guardar aportes separados y fusionar por max()).

## FASE 7 — Herramientas y v1.0 "motor completo"

1. **Visor/editor de escena.** Un binario `editor` que carga una sala,
   coloca/mueve luces con el mouse, elige estilos de una lista, y exporta la
   escena como código C o JSON. Sin editor, cada prueba es recompilar la
   demo (así hemos vivido hasta ahora).
2. **Generador de normal maps** para el 2D (desde sprites, mediana de
   gradientes) y helper de teselado 3D (`RL3D_GenLitWallMesh` ya como API
   pública en vez de receta).
3. **Vertical slice jugable.** Una sala real con gameplay mínimo (recoger
   una llave a oscuras con una linterna de batería) usando TODO el motor:
   es la prueba de que la API sirve para un juego y no solo para demos.
4. **v1.0:** API congelada y documentada, presupuesto publicado, tests de
   oro con GPU, demos 2D/3D como referencia de estilo.

---

## Orden y porqués del orden

**2 antes que 3-6** porque cada feature nueva multiplica el coste por frame;
sin presupuesto dinámico y culling, el motor se degrada justo cuando más
luces tiene el juego. **3 (material) antes que 4 (sombras avanzadas)** porque
la queja recurrente fue "la luz no responde al material" (albedo, bloom,
especular); las sombras ya existen y son decentes. **6 (GI) al final de las
features** porque hornea: depende de que las estáticas y las salas estén
maduras. **7** cierra porque un motor sin editor no es un motor: es una
librería de demos.

## Riesgos conocidos

- El **software renderer** del sandbox miente respecto de la GPU real (la
  historia v0.6→v0.7.1): toda feature de Fase 2+ debe validarse en las DOS
  rutas.
- El **Celeron 847** es juez y parte: cada fase debe demostrar su coste en
  él antes de fusionarse (telemetría F1).
- `RL_MAX_LIGHTS` y las rejillas están en arreglos estáticos: la Fase 2
  (budget/LOD) debe decidir si crecen a heap o quedan fijos (fijo = cache
  friendly = retro; recomendación inicial: quedan fijos).
