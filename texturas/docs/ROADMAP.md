# ROADMAP — Texturas (5)

## Cerrado

- [x] Decal = entidad con transform editable en vivo (UV, tamaño, rotación,
      capa, blending ALFA/ADITIVO/MULTIPLICATIVO, visibilidad).
- [x] Almacén estático tipo atlas (8 texturas 128×128, 64 decals).
- [x] Picking con rotación (el sticker se agarra con el ratón).
- [x] Persistencia completa versionada con CRC (Save/Load idempotente).
- [x] Compositor software por scanline afín con escalones de calidad.
- [x] Oráculo 30/30; ghost compile-out; presupuesto verificado.
- [x] Demo "la pared de pegatinas" (drag/rueda/rotar/importar PNG/K/L)
      verificada por píxeles bajo RLSW/Xvfb: las 3 pegatinas presentes.

## Pendiente (siguientes unidades, en orden)

1. **Importación desde disco en el núcleo de demo**: cargar PNGs múltiples
   y redimensionarlos al registrar (hoy la demo importa 1 por --png).
2. **Decals proyectados en 3D**: cuando exista Representación 3D (7),
   proyectar el quad sobre la geometría con su UV (hook documentado en
   MOTOR.md §5).
3. **Atlas dinámico**: empacar texturas pequeñas en un atlas grande para
   reducir cambios de textura en GPU.
4. **Deformación del decal que sobresale**: recorte/deformación al borde
   del lienzo (hoy se recorta por scanline; falta el modo "envolver").
5. **Animación por capas**: interpolar transform entre decals (morph de
   bandeja) con la persistencia como formato de keyframes.

## Fuera de alcance deliberado (ver MOTOR.md §4)

- Editor de UVs por vértice.
- Formatos de imagen propios (el PNG lo trae el consumidor).
- Proyección con depth buffer de escena (sin Representación 3D aún).
