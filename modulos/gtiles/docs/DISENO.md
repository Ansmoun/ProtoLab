# DISENO — gtiles pase F0 v0.5.0 (2026-12-18, BRAVO)

Puerta 2 del testamento: API y datos ANTES de codificar. Todo ADITIVO
sobre v0.4.0: campos nuevos AL FINAL de las estructuras, funciones nuevas,
cero cambios de comportamiento en las rutas existentes (captura por
defecto de la demo visual = md5 de captura_final.png, golden GTLD1 y los
175 checks previos intactos).

## API nueva (v0.5.0)

```c
/* visibilidad por capa (D3): máscara de 8 bits en el mundo            */
void GTL_SetLayerVisible(GTLWorld* w, uint8_t layer, bool visible);
/* cull padding (PH1): el rango de tiles crece padX/padY por lado       */
void GTL_SetCullPad(GTLWorld* w, uint8_t padX, uint8_t padY);
/* wang por tile (PH1): 8 colores de peering, 0 = comodín; el orden de
 * bits es el del patrón de 8 vecinos (N,NE,E,SE,S,SW,W,NW)             */
void GTL_SetWang(GTLWorld* w, uint16_t tile, const uint8_t wang[8]);
/* autotile por wang: por celda, el color exigido en el bit i es el que
 * el vecino YA COLOCADO exige en el bit opuesto (i+4)%8; vecino vacío o
 * fuera del mapa = color 0 exacto (un candidato que exija color ahí no
 * vale); vecino colocado sin wang = no restringe. Candidatos = tiles con
 * algún wang no nulo; gana el de más restricciones satisfechas, empate
 * = índice menor. Sin candidato en una celda: esa celda no se toca.
 * Devuelve celdas pintadas.                                            */
int  GTL_AutotileWang(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
                      uint16_t x1, uint16_t y1);
/* relleno ponderado determinista (PH1): xorshift32 con estado del HOST */
typedef struct GTLWeight { uint16_t tile; uint32_t weight; } GTLWeight;
int  GTL_WeightedRandomize(GTLWorld* w, uint8_t layer,
                           uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                           const GTLWeight* e, int count, uint32_t* rngInOut);
```

## Invariantes

- I1: `padX/padY = 0` por defecto ⇒ GTL_Cull produce EXACTAMENTE los
  quads de v0.4.0 (mismo orden fila a fila, mismo truncado por `max`).
- I2: capa invisible ⇒ GTL_Cull devuelve 0 SIN recorrer celdas; por
  defecto TODAS las capas son visibles (máscara 0xFF en GTL_New).
- I3: la elección wang es determinista: recorrida fila a fila, candidatos
  en índice ascendente, empate por índice menor; sin malloc.
- I4: `GTL_WeightedRandomize` sin estado de RNG oculto: `*rngInOut` entra
  y sale con el estado xorshift32 (x ^= x<<13; x ^= x>>17; x ^= x<<5);
  la misma semilla sobre el mismo mundo produce el mismo mapa (memcmp).
- I5: pesos 0 se descartan; suma 0, count<=0 o args malos = no-op (0).
- I6: wang NO se serializa en GTLD1 v1 (formato cerrado por el golden):
  `GTL_Load` deja los wang a cero; quien los use los redefine tras
  cargar. Documentado en README y oráculo.
- I7: límites de recta: igual que GTL_Fill (x1/y1 se recortan al mapa).

## Presupuestos (límite duro en el oráculo, medido en sandbox)

| Operación | Límite duro | Condición |
|---|---|---|
| GTL_Cull vista real del frame 960x540, 2 capas | ≤ 0.05 ms | límite duro del oráculo (medido ~0.007) |
| GTL_Cull mapa completo 256x64, 2 capas | ≤ 0.10 ms | límite duro del oráculo (medido ~0.057) |
| GTL_AutotileWang 64x64 con 3 candidatos | ≤ 2.0 ms | límite duro del oráculo (medido ~0.12) |
| GTL_WeightedRandomize 64x64, 3 entradas | ≤ 1.0 ms | límite duro del oráculo (medido ~0.04) |
| GTL_Cull con pad 2 sobre vista 640x360 | ≤ 0.10 ms | límite duro del oráculo (medido ~0.004) |

## Oráculo (tests/test_f0.c)

- Visibilidad: capa invisible = 0 quads, re-visible = los mismos quads
  que antes (comparados con la corrida visible); máscara persiste tras
  GTL_Save/GTL_Load.
- Padding: pad 0 = quads idénticos a la ventana sin pad; pad N agranda el
  rango exactamente N tiles por lado; nunca emite quads fuera del mapa;
  truncado por `max` se mantiene.
- Wang: blob central con agua de 3 wang tiles (centro/borde N/comodín);
  expectativas exactas por celda del perímetro; empate por índice menor;
  vecino sin wang = comodín; sin candidatos = 0 pintadas; args malos = 0.
- WeightedRandomize: mismas semillas = mapas idénticos (memcmp); semilla
  distinta = mapa distinto; peso 0 nunca aparece; peso único = todo ese
  tile; determinismo bit a bit entre mundos gemelos.
- Golden de traza byte a byte (SIN timings): decisiones wang por celda,
  conteos de quads con pad, resultados del randomize → FNV-1a registrado
  en tests/golden/gtiles_f0_trace.golden; 3 corridas idénticas.
- Presupuestos: los 4 de la tabla arriba con clock_gettime (límite duro,
  holgura ≥ x5 sobre lo medido).

## Demo (puerta 7)

`demo/demo_gtiles_visual.c` gana el flag `--wang`: ANTES del paseo de
cámara pinta un lago de wang en el foso (autotile wang) y un cascajar de
piedras con WeightedRandomize; la captura por defecto (sin flag) queda
PIXEL A PIXEL igual a captura_final.png (md5 verificado). pixel_oracle.py
gana el flag `--wang` que EXIGE las clases nuevas del lago/cascajo.
