# ESTADO — ProtoLab/rlight

- Unidad actual: rlight v0.3 completa — refactor en núcleo reciclable (rlight_core) + componentes 2D (rlight2d) y 3D (rlight3d); estelas por decaimiento (SetTrail) verificadas en ambos (área iluminada x1.16 en 2D, x1.63 en 3D con órbita); cuantización intacta.
- Siguiente: pendiente de revisión del admin. Candidatas v0.4: luces cónicas, LOS/sombras por tiles, dithering Bayer, cámara libre 3D (la luz cubre solo el rect del suelo), multiply opcional para GPU real.
- Bloqueos: ninguno. Notas: bajo rlsw, BLEND_MULTIPLIED/BLEND_CUSTOM no se aplican y la captura de pantalla sale volteada+BGRA (anotado en README); el velo 3D es uniforme con factor RL3D_VEIL=0.5 para que el charco atraviese.
