# ProtoLab — rlight

Prototipo de **motor de iluminación retro** para raylib: muy ligero,
reciclable como módulo para proyectos pequeños. Sin shaders, sin FBO, un
buffer CPU de baja resolución reutilizado por frame.

- Análisis de origen: [docs/ANALISIS-RETRO.md](docs/ANALISIS-RETRO.md)
  (velo de oscuridad de LttP, lightmaps por tile de Ultima Underworld,
  blending aditivo de SNES, paletas de 8-bit — y por qué este motor es
  exactamente eso).

## API (src/rlight.h)

```c
RL_Init(ancho, alto, 0.25f, (Color){10,10,28,255}); // ambient = azul nocturno
RL_SetQuality(5);                                   // 0 = suave; n = niveles discretos retro
int id = RL_AddTorch(pos, radio, color, intensidad, 0.2f); // parpadeo
int id = RL_AddLight(pos, radio, color, intensidad);       // estable
RL_Get(id)->pos = nueva_pos;                        // mover una luz
RL_Composite();                                     // tras dibujar la escena
```

Dos capas por frame: velo de oscuridad (blending alpha) + brillo de color por
luz (BLEND_ADDITIVE). La fuerza del brillo se ajusta con `RL_GLOW`
(0.4 por defecto, 0 = sin brillo).

## Build

```bash
make run    # demo (mazmorra + 3 antorchas de colores + luz del jugador)
make shot   # variante headless: captura /tmp/rlight_demo.png y sale
```

Flags del demo: `--shot out.png [n]` (captura tras n frames), `--quality n`
(cuantización retro de la luz), `--scale f` (resolución del lightmap).

![demo](docs/demo.png)

Nota sandbox: con el renderer GL por software (rlsw) el PNG capturado sale
volteado en Y y con R/B intercambiados — quirks del lector de pantalla de
rlsw, no del motor (en GPU real el volcado es correcto).

## Estado

Ver [ESTADO.md](ESTADO.md). PENDIENTE v0.3: luces cónicas, LOS/sombras por
tiles, dithering Bayer del lightmap, camino multiply opcional para GPU real.
