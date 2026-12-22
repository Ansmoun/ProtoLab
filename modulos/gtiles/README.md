# ProtoLab — gtiles (módulo 24: Tilemaps, P-10)

Mapas de tiles por capas con **renderer por listas de quads** (culling por
cámara, recorrido fila a fila), **colisiones** por rectángulo (solid /
one-way), **autotiling por terreno** (patrones de 8 vecinos estilo Wang/
Tiled), **tiles animados** y **rebatch por regiones sucias de 32×32**
(Defold). C99 puro, sin raylib, sin malloc por frame. DETERMINISTA: el
tiempo entra por parámetro en el cull y la cámara es un dato.

```
src/gtiles.h           API pública (config, tileset, mapa, autotile, colisión, cull)
src/gtiles_core.c      núcleo: celdas índice+máscara, atlas con margin/spacing,
                       patrones de terreno, regiones sucias
../../examples/gtiles/demo_gtiles.c     demo de 8 fases: mapa de plataformas "jugado" headless
../../test/gtiles/test_gtiles.c    ORÁCULO: 128 checks (determinismo de cull incluido)
../../test/gtiles/test_gtiles_tiled.c ORÁCULO: +47 checks (cargador JSON Tiled real)
docs/MOTOR.md          fusión Godot/Defold/Phaser + hallazgos
ESTADO.md              log por versión
```

## En 10 líneas

```c
GTLWorld* w = GTL_New(&(GTLConfig){ .mapW=256, .mapH=64, .layerCount=2,
    .texId=1, .tileW=16, .tileH=16, .atlasW=512, .atlasH=512 });

uint16_t t = GTL_AddTile(w, 0, 0);        // celda (0,0) del atlas
GTL_SetSolid(w, t, true, false);
GTL_SetTerrain(w, t, 1, 0xFF);            // terreno 1, patrón completo
GTL_Fill(w, 0, 0, 40, 255, 44, t, 0);
GTL_Autotile(w, 0, 0, 40, 255, 40, 1);    // coronar con bordes correctos

for (;;) {                                // por frame
    GTLRect view = { camX, camY, 320, 180 };
    GTLQuad quads[512];
    int n = GTL_Cull(w, 0, &view, tiempo, quads, 512);  // dibujar n quads
    if (GTL_SolidRect(w, 0, &(GTLRect){ px, py+14, 12, 1 })) { /* suelo */ }
}
GTL_Free(w);
```

## Compilar y verificar

```sh
make test      # oráculo: 128 checks + cargador Tiled: 47 checks
make demo      # 10 fases; sale 0 solo si TODO pasó
make golden    # GTLD1 byte a byte contra el blob de referencia
make asan      # oráculos bajo ASAN+UBSAN
make glshot    # demo visual autónoma: el mapa jugado RENDERIZADO, 240
               # frames headless (xvfb+llvmpipe) + oráculo de píxeles
```

Presupuesto de rendimiento: cull completo del mapa 256x64 con cámara =
**0.011 ms** (la decisión de qué se ve cabe 90× en el frame de 60 fps).

La captura de evidencia es `../../examples/gtiles/captura_final.png` (producida por
`make glshot`, verificada por `../../test/gtiles/pixel_oracle.py` — stdlib pura:
0% negro, tierra + hierba de autotile + agua animada + jugador + overlay);
resumen de la corrida en `../../test/gtiles/ultima_corrida.log`.
