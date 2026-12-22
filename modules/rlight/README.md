# ProtoLab — rlight

Prototipo de **motor de iluminación retro** para raylib: muy ligero y
reciclable, con variantes **2D y 3D** que comparten el mismo núcleo.

La luz es un **componente con estado** (tipo punto/spot, light styles de Quake,
fade, dueño, bloqueo) que se propaga como un **campo** sobre una rejilla y es
**bloqueada por la geometría** (sombras por LOS). Los emisores (braseros, lava,
lámparas) son objetos con su luz atada, capaces de subir/bajar intensidad,
parpadear y hacer fade-in/out. Al moverse, las luces dejan **estela**
(persistencia tipo fósforo de CRT).

```
src/rlight_core.h/.c   nucleo reciclable: luz-componente, campo con estela y
                       oclusion, styles de Quake, fade, cuantizacion, splat LOS
src/rlight2d.h/.c      componente 2D: velo con sombras + emisores + brillo aditivo
src/rlight3d.h/.c      componente 3D: recepcion de luz por VERTICE para cualquier
                       mesh (PS2/GCN, agnostica a planos) + charcos en suelo y
                       paredes con sombras + billboards + velo (Diablo 1, 2.5D)
../../examples/rlight/demo2d.c          "la sala oscura": SOLO el puntero del mouse es luz; moverse
                       rapido deja estela; columnas proyectan sombras suaves
../../examples/rlight/demo3d.c          "la galeria": sala COMPLETAMENTE oscura donde TODA la
                       geometria (muros, pilares, pedestal, farolas, esfera)
                       RECIBE las luces por vertice; farola roja + azul con
                       sombras de colores, emisor central ciclando efectos
                       (fade-in, pulso, fluorescente, vela, strobe, apagon),
                       antorcha estatica HORNEADA que sobrevive al apagon,
                       esfera con luz anclada; F1 telemetria nombra la fase
../../examples/rlight/telemetry.h       tablon de telemetria de los demos (F1/F2/F3)
../../test/rlight/test_core.c      prueba sin ventana: styles, fade, sombras LOS, spots, cuantizado
../../test/rlight/test3d.c         prueba sin ventana de rlight3d: vertex light (falloff,
                       mezcla aditiva, anclaje), 10 checks
docs/ENGINE.md          que ES la luz en este motor y como funciona
docs/ANALYSIS-RETRO.md fundamentos: tecnicas retro + mapeo de motor moderno a retro
```

- Diseño del motor: [docs/ENGINE.md](docs/ENGINE.md)
- Referencia de la API y decisiones: [docs/API.md](docs/API.md)
- Roadmap hasta motor completo: [docs/ROADMAP.md](docs/ROADMAP.md)
- Análisis de origen: [docs/ANALYSIS-RETRO.md](docs/ANALYSIS-RETRO.md)

## Componente 2D (src/rlight2d.h)

```c
RL2D_Init(ancho, alto, 0.25f, (Color){10,10,28,255}); // ambient = azul nocturno
RL2D_SetQuality(5);       // 0 = suave; n = escalones discretos retro
RL2D_SetTrail(0.85f);     // 0 = sin estela (defecto); 0.9 = larga

RL2D_CarveOccluder(rect);                       // muros/columnas -> sombras
int id = RL2D_AddTorch(pos, radio, color, 1.0f, 0.0f);
RL2D_SetSpot(id, (Vector2){0,1}, 0.8f);         // convertir en cono
RL2D_PlayStyle(id, RL_STYLE_FLICKER2, 12.0f);   // light style de Quake
RL2D_Fade(id, 0.1f, 2.0f);                      // subir/bajar intensidad
RL2D_SetBlocked(id, false);                     // luz que atraviesa (lava)
RL2D_Move(id, pos);                             // mueve y deja estela

BeginDrawing();
    ...tu escena...
    RL2D_ApplyDarkness();  // velo de oscuridad con sombras
    ...tus emisores...     // lava, llamas, neon: se ven auto-iluminados
    RL2D_ApplyGlows();     // brillo aditivo de color
EndDrawing();
```

![demo 2D](docs/demo2d.png)

## Componente 3D (src/rlight3d.h)

```c
RL3D_Init(minX, minZ, maxX, maxZ, 120, (Color){10,10,28,255}); // rect del suelo
RL3D_SetTrail(0.9f);
RL3D_SetVeil(0.35f);       // oscuridad del velo (defecto 0.5)
RL3D_CarveColumn(x, z, w, d);                  // huella XZ -> sombra en el suelo
int id = RL3D_AddTorch((Vector3){x, altura, z}, radio, color, 1.0f, 0.0f);
RL3D_PlayStyle(id, RL_STYLE_FLUORESCENT, 12.0f);
RL3D_Fade(id, 0.9f, 2.0f);
RL3D_Get(id)->selfR = 0.65f; // el emisor no se hace sombra a si mismo
RL3D_GLOW_RADIUS 1.4f;   // radio del halo de presencia (no neblina)
RL3D_BLOOM_THRESHOLD 120; // nivel a partir del cual el neon sangra (bloom)
RL3D_BLOOM_RADIUS 2;      // radio del blur del bloom (en celdas)

// sombras proyectadas planares (Blinn 1988): forma real del objeto en el suelo
RL3D_ClearShadows();                            // cada frame, antes de anadir
RL3D_AddShadowBox(centro, semiejes);            // cubo/pilar -> cuñas nitidas
RL3D_AddShadowSphere(centro, radio);            // esfera -> elipse proyectada
RL3D_AddShadowPoints(pts, n);                   // cuerpo generico (sus puntos)
RL3D_AddShadowModel(modelo, pos);               // AABB del mesh en 1 call

// anclaje: la luz SIGUE a cualquier cuerpo del juego (solo su posicion)
Vector3 posBala;
RL3D_Attach(id, &posBala, (Vector3){0, 0.2f, 0}); // recolocada cada frame
RL3D_Detach(id);                                  // soltarla

// luces estaticas: hornear 1 vez, coste por frame CERO
RL3D_SetStatic(idFarola, true);
RL3D_BakeStatics();         // tras crear la escena (re-hornear si cambias)

// paredes: reciben luz y sombras (normal = izquierda de A->B visto desde arriba)
RL3D_AddWall((Vector3){-12,0,-10}, (Vector3){12,0,-10}, 4.0f);
RL3D_SetWallDepthTest(true); // plan B: false = quad sin depth test (GPU tercas)

// recepcion de luz AGNOSTICA A PLANOS: cualquier mesh se ilumina por VERTICE
// (via PS2/GCN); sin declarar receptores. Llamar por frame, antes de dibujar
RL3D_VertexLight(&miMesh, miTransform); // escribe mesh->colors (reserva y
DrawMesh(miMesh, mat, miTransform);     // re-subida 1a vez; VBO al dia)

BeginMode3D(cam);
    RL3D_ApplyShadows(cam); // tick de luces del frame (antes de ApplyFloor)
    RL3D_VertexLight(&muroMesh, xf); DrawMesh(muroMesh, mat, xf); // geometria
    RL3D_ApplyFloor();      // charcos aditivos + bloom + sombras POR LUZ
                            // (roja+azul -> violeta; la sombra de una la pinta la otra)
    RL3D_ApplyWalls();      // charcos verticales + sombras en los muros
    RL3D_ApplyGlows(cam);   // billboards aditivos en cada luz (opcional)
EndMode3D();
RL3D_ApplyVeil();           // velo de oscuridad (opcional: con geometria
                            // vertex-lit puede no hacer falta)
```

![demo 3D](docs/demo3d.png)

![neon de area (F8)](docs/demo3d_neon.png)

![apagon colectivo](docs/demo3d_apagon.png)

Tuning 3D (defines en rlight3d.h): `RL3D_POOL_GAIN` (fuerza del charco, 3.0),
`RL3D_VLIGHT_GAIN` (fuerza del vertex light, 3.0), `RL3D_GLOW` (billboards,
0.35), `RL3D_VEIL` (fracción de ambient que oscurece la pantalla, 0.5).

## Build

```bash
make test                  # prueba del nucleo sin ventana
make test-golden           # FASE 2: tests de oro con GPU (captura + diff por pixel)
make run2d && make run3d   # demos
make shot2d && make shot3d # capturas headless (Xvfb) y sale
```

Flags comunes: `--shot out.png [n]`, `--frames n`, `--quality n`, `--trail f`,
`--scale f` (2D), `--quieto` (2D: luz estatica para ver el halo sin
promediar). Demo 3D: `--t0 s` (desfase temporal), `--noblackout`, `--steady`,
`--noorb` (quitar la esfera orbital), `--lights n` + `--budget f,m` +
`--room 0|1` (FASE 2: carga, LOD y sala), `--quiet` (sin panel F1: captura
determinista). Telemetria en ambos demos: **F1** panel (FPS, ms por frame,
luces, LOD/sala en 3D), **F2** liberar los FPS, **F3** lightmap
bilinear/bloques.

Nota sandbox: con el renderer GL por software (rlsw) el PNG capturado sale
volteado en Y y con R/B intercambiados — quirks del lector de pantalla de
rlsw, no del motor (en GPU real el volcado es correcto). Las capturas de
docs/ están corregidas.

## Estado

Ver [STATUS.md](STATUS.md). Actual: **v0.8.0** — FASE 2 del
[roadmap](docs/ROADMAP.md) completa (presupuesto de luces, culling por sala,
tests de oro con GPU, contrato de coste). Siguiente: FASE 3 (luces de área).
