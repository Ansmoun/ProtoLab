# texturas/ — Módulo 5: Texturas / decals (pegatinas)

Pegar una textura en cualquier superficie, moverla, escalarla, rotarla en
vivo y RECUPERARLA tras cerrar: decals como entidades, rasterizadas con la
técnica de la época (scanline afín PSX/N64).

## Qué hay

```
texturas/
  Makefile            test | ghost | demo | shot | clean
  src/rltx.h          API pública (compile-out -DRLTX_DISABLED)
  src/rltx_core.c     núcleo: entidades + picking + persistencia + compositor
  src/rltx_raylib.h   capa fina: lienzo→textura GPU + marco de selección
  ../../examples/texturas/demo.c         "la pared de pegatinas" (drag, rueda, rotar, K/L)
  ../../test/texturas/test_core.c   oráculo gtest (68 checks con números)
  ../../test/texturas/fuzz_rltx.c   fuzz 12k ops con modelo de estado + goldens
  ../../test/texturas/ghost.c       compile-out
  docs/MOTOR.md       método de los dos mundos (ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (proyección 3D, atlas dinámico, etc.)
  ESTADO.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RLTX_Init(1);
int tex = RLTX_AddTexture(bytesRGBA, w, h);      // la textura entra como datos
RLTX_Decal d = { .texId = tex, .u = .5f, .v = .5f, .w = .2f, .h = .2f,
                 .rotDeg = 15, .layer = 1, .blend = RLTX_BLEND_ALPHA,
                 .visible = true };
int id = RLTX_AddDecal(&d);
RLTX_Pick(u, v);                                 // agarrar con el ratón
RLTX_SetDecal(id, &nuevaConfig);                 // editar EN VIVO
RLTX_Save("bandeja.bin");  RLTX_Load("bandeja.bin");
uint8_t lienzo[128*128*4];
RLTX_Compose(lienzo, 128, 128);                  // compositor software
RLTX_Shutdown();
```

## Verificar

```bash
make test    # suite íntegra: 68 (oráculo gtest) + 9/9 (puentes) + 1064 (streaming) + fuzz 12k ops
             # + 9/9 (puente terreno) + 1064/1064 (streaming R8)
make ghost   # compila fuera con -DRLTX_DISABLED
make asan-stream  # oráculo R8 bajo ASAN+UBSAN (1064/1064, limpio)

# Demo visual — máquina del admin (raylib 6 real):
make demo RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # pared de pegatinas
make r8   RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # streaming atlas 4096
# Sandbox (rlsw + Xvfb del cuartel, ver Central-/tools/setup):
make glshot RAYLIB_HOME=/workspace/raylib-src-6/src
#   -> ../../examples/texturas/captura_final.png + ../../examples/texturas/captura_r8.png
#   -> python3 ../../test/texturas/pixel_oracle.py ... PIXEL_ORACLE_OK
#   -> corrida completa en ../../test/texturas/ultima_corrida.log
```

- Ambas demos muestran **fps en el HUD** (GetFPS) y al salir imprimen el
  coste medio real por frame. Medido: módulo 0.063 ms/frame (stub
  headless, 600 frames) y 22.0 ms/frame con rasterizador SOFTWARE rlsw
  (GL por CPU del sandbox — cuello de botella del rasterizador, no del
  módulo: el lado GPU es 1 quad + overlay de texto, trivial para
  HD 2000 / GL 3.3). Capturas verificadas por
  `../../test/texturas/pixel_oracle.py` (pared + 3 pegatinas por color, anti-pantalla-
  negra, robusto al quirk BGR de RLSW; captura negra sintética = FALLO).

## Parámetros (nada de todo-o-nada)

- Decal: textura, UV, tamaño ancho/alto independientes, rotación, capa,
  blending (ALFA/ADITIVO/MULTIPLICATIVO), visibilidad — todo editable en vivo.
- Almacén tipo atlas: 8 texturas de hasta 128×128, 64 decals.
- Calidad 0-3 del compositor: paso de píxeles 4/2/1/1 (submuestreo de la época).
- Presupuesto: 16 decals sobre lienzo 128×128 = ~0.045 ms (límite 0.05;
  medido como mínimo de 5 tandas para blindarlo del ruido del scheduler).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rltx_compose`, gauge `decals_vivos`).
- **Procedural (16)**: puente campo fBm → textura/decal (`make bridge`).
- **Representación 3D (7)**: puente terreno → decal proyectado (UVs por
  malla pública; el render del quad es del consumidor).
