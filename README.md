# ProtoLab — rlight

Prototipo de **motor de iluminación retro** para raylib: muy ligero y
reciclable, con variantes **2D y 3D** que comparten el mismo núcleo, y
**estelas** de luz al moverse (persistencia tipo fósforo de CRT).

```
src/rlight_core.h/.c   nucleo reciclable: luz comun, rejilla de niveles con
                       estela, cuantizacion, empaquetado velo/charco, gradiente
src/rlight2d.h/.c      componente 2D: velo de oscuridad + brillo aditivo (pantalla)
src/rlight3d.h/.c      componente 3D: charcos de luz en el suelo + billboards
                       + velo uniforme (tecnica Diablo 1, 2.5D)
demo/demo2d.c          mazmorra 2D con antorchas y luz orbitando
demo/demo3d.c          patio 3D con camara fija y luz orbitando con estela
docs/ANALISIS-RETRO.md fundamentos: como manejaban la luz los juegos retro
```

- Análisis de origen: [docs/ANALISIS-RETRO.md](docs/ANALISIS-RETRO.md)

## Componente 2D (src/rlight2d.h)

```c
RL2D_Init(ancho, alto, 0.25f, (Color){10,10,28,255}); // ambient = azul nocturno
RL2D_SetQuality(5);       // 0 = suave; n = escalones discretos retro
RL2D_SetTrail(0.85f);     // 0 = sin estela (defecto); 0.9 = larga
int id = RL2D_AddTorch(pos, radio, color, intensidad, 0.2f);
RL2D_Get(id)->x = ...;    // mover una luz (deja estela)
RL2D_Composite();         // tras dibujar la escena
```

![demo 2D](docs/demo2d.png)

## Componente 3D (src/rlight3d.h)

```c
RL3D_Init(minX, minZ, maxX, maxZ, 120, (Color){10,10,28,255}); // rect del suelo
RL3D_SetTrail(0.9f);
int id = RL3D_AddLight((Vector3){x, altura, z}, radio, color, intensidad);

BeginMode3D(cam);
    ...tu escena (suelo incluido)...
    RL3D_ApplyFloor();      // charcos de luz aditivos sobre el suelo (con estela)
    RL3D_ApplyGlows(cam);   // billboards aditivos en cada luz (opcional)
EndMode3D();
RL3D_ApplyVeil();           // velo de oscuridad en pantalla
```

![demo 3D](docs/demo3d.png)

Tuning 3D (defines en rlight3d.h): `RL3D_POOL_GAIN` (fuerza del charco, 2.0),
`RL3D_GLOW` (billboards, 0.35), `RL3D_VEIL` (fracción de ambient que oscurece
la pantalla, 0.5).

## Build

```bash
make run2d && make run3d   # demos
make shot2d && make shot3d # capturas headless (Xvfb) y sale
```

Flags comunes: `--shot out.png [n]`, `--frames n`, `--quality n`, `--trail f`
(2D y 3D), `--scale f` (solo 2D).

Nota sandbox: con el renderer GL por software (rlsw) el PNG capturado sale
volteado en Y y con R/B intercambiados — quirks del lector de pantalla de
rlsw, no del motor (en GPU real el volcado es correcto). Las capturas de
docs/ están corregidas.

## Estado

Ver [ESTADO.md](ESTADO.md). PENDIENTE v0.4: luces cónicas, LOS/sombras por
tiles, dithering Bayer del lightmap, camino multiply opcional para GPU real.
