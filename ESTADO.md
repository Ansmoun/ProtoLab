# ESTADO — ProtoLab/rlight

- Unidad actual: rlight v0.2 completa — velo de oscuridad alpha (CPU low-res) + brillo aditivo SNES + ambient + quality + flicker; verificado con capturas en Xvfb (posiciones, colores y falloff monotónico correctos; cuantización por escalones).
- Siguiente: pendiente de revisión del admin. Candidatas v0.3: luces cónicas, LOS/sombras por tiles, dithering Bayer del lightmap, camino multiply opcional para GPU real.
- Bloqueos: ninguno. Nota: bajo rlsw, BLEND_MULTIPLIED/BLEND_CUSTOM no se aplican y la captura de pantalla sale volteada+BGRA (anotado en README).
