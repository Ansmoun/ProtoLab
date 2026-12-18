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
demo/demo_gtiles.c     demo de 8 fases: mapa de plataformas "jugado" headless
tests/test_gtiles.c    ORÁCULO: 128 checks (determinismo de cull incluido)
tests/test_gtiles_tiled.c ORÁCULO: +47 checks (cargador JSON Tiled real)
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
make test      # oráculo: 128 checks + cargador Tiled: 47 checks + F0: 49
make demo      # 10 fases; sale 0 solo si TODO pasó
make golden    # GTLD1 byte a byte contra el blob de referencia
make asan      # oráculos bajo ASAN+UBSAN
make glshot    # demo visual autónoma: el mapa jugado RENDERIZADO, 240
               # frames headless (xvfb+llvmpipe) + oráculo de píxeles
make glshot-wang  # modo F0: lago por autotile wang + rocas weighted
```

Presupuesto de rendimiento (medido 2026-12-18, -O2, límite duro en
tests/test_f0.c; bajo ASan los límites van x10): cull de la vista real
del frame 960x540 x 2 capas **0.007 ms** (límite 0.05); cull del mapa
completo 256x64 x 2 capas **0.062 ms** (límite 0.10); cull con padding 2
**0.004 ms**; autotile wang 64x64 **0.128 ms**; weighted randomize 64x64
**0.070 ms**.

La captura de evidencia es `demo/captura_final.png` (producida por
`make glshot`, verificada por `tests/pixel_oracle.py` — stdlib pura:
0% negro, tierra + hierba de autotile + agua animada + jugador + overlay);
el modo F0 añade `demo/captura_wang.png` (`make glshot-wang`: lago por
autotile wang-ids + rocas por weighted randomize, oráculo con --wang);
resumen de la corrida en `tests/ultima_corrida.log`.

## v0.5.0 — pase F0 (2026-12-18)

Adopción de los "extras" de las fichas D3/G3/PH1 (ver docs/REFERENCIAS.md
y docs/DISENO.md; todo aditivo, captura por defecto pixel a pixel igual):

- `GTL_SetLayerVisible(w, layer, bool)`: visibilidad por capa (Defold D3);
  `GTL_Cull` de una capa invisible devuelve 0 sin recorrer celdas.
- `GTL_SetCullPad(w, padX, padY)`: colchón del culling en tiles por lado
  (Phaser cullPadding); nunca emite quads fuera del mapa.
- `GTL_SetWang(tile, wang[8])` + `GTL_AutotileWang(...)`: autotiling por
  colores de peering estilo Tiled (Phaser wangsets): el color exigido en
  el bit i es el que el vecino colocado exige en el bit opuesto; vacío o
  fuera del mapa = color 0 exacto; vecino sin wang no restringe; gana el
  candidato con más restricciones satisfechas, empate = índice menor.
  El wang NO viaja en GTLD1 v1 (formato cerrado por el golden).
- `GTL_WeightedRandomize(...)`: relleno ponderado determinista (Phaser):
  xorshift32 con estado DEL HOST (la aleatoriedad entra por parámetro).
