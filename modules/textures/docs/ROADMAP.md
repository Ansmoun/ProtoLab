# ROADMAP — Texturas (5)

## Cerrado

- [x] Decal = entidad con transform editable en vivo (UV, tamaño, rotación,
      capa, blending ALFA/ADITIVO/MULTIPLICATIVO, visibilidad).
- [x] Almacén estático tipo atlas (8 textures 128×128, 64 decals).
- [x] Picking con rotación (el sticker se agarra con el ratón).
- [x] Persistencia completa versionada con CRC (Save/Load idempotente).
- [x] Compositor software por scanline afín con escalones de calidad.
- [x] Oráculo 30/30; ghost compile-out; presupuesto verificado.
- [x] Demo "la pared de pegatinas" (drag/rueda/rotar/importar PNG/K/L)
      verificada por píxeles bajo RLSW/Xvfb: las 3 pegatinas presentes.

## Pendiente (siguientes unidades, en orden)

1. ~~**Importación desde disco en el núcleo de demo**~~ — **HECHO
   (2026-12-15)**: `--png` repetible (hasta 8); cada importado entra en
   la bandeja Y se pega como decal en fila superior (evidencia por
   píxeles: 3 PNGs de colores = 3 decals visibles).
2. ~~**Decals proyectados en 3D**~~ — **CUBIERTO POR PUENTE
   (2026-12-15)**: `../../../test/textures/test_bridge_terrain.c` demuestra el hook con
   Representación 3D existente: terreno fBm → malla RLR3, altura
   consultada por la malla pública, decal proyectado al XZ del terreno
   (UVs normalizadas, 4 esquinas coherentes, reproyección bit a bit).
   El render 3D del quad lo hace el consumidor con esas UVs; la
   matemática de proyección queda sellada (9/9, 0.00004 ms).
3. ~~**Atlas dinámico**~~ — **HECHO (2026-12-15)**:
   `RL_TEX_AtlasBuild/AtlasPixels/AtlasSize/AtlasRegion` — shelf packing
   determinista (orden de registro) en buffer propio de 512² (no gasta
   la bandeja); regiones UV sin solape y píxeles verificados contra la
   fuente; rebuild bit a bit. 8×128² = 0.031 ms.
4. ~~**Modo "envolver" al borde**~~ — **HECHO (2026-12-15)**: campo
   `wrap` en `RL_TEX_Decal` — la parte que sobresale del lienzo sale por
   el lado opuesto (toroidal, como el repeat wrap del sampler). Con el
   quad dentro del lienzo, wrap es IDENTIDAD bit a bit (verificado).
5. ~~**Animación por capas**~~ — **HECHO (2026-12-15)**:
   `RL_TEX_AddAnim/SetAnim/RemoveAnim/AnimCount/AnimTick` + `RL_TEX_Anim`
   (keyframes A/B, easing lineal|smooth, ciclo ping-pong A→B→A de
   `duration` s, pausa por canal; dueña de u,v,w,h,rotDeg). 16 canales
   por AnimTick = 0.00014 ms. La pausa la cazó el oráculo: estaba sin
   implementar en el primer pase.

## Fuera de alcance deliberado (ver ENGINE.md §4)

- Editor de UVs por vértice.
- Formatos de imagen propios (el PNG lo trae el consumidor).
- Proyección con depth buffer de escena (sin Representación 3D aún).
