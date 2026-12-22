# textures/ — Módulo 5: Texturas / decals (pegatinas)

Pegar una textura en cualquier superficie, moverla, escalarla, rotarla en
vivo y RECUPERARLA tras cerrar: decals como entidades, rasterizadas con la
técnica de la época (scanline afín PSX/N64).

## Qué hay

```
textures/
  Makefile            test | ghost | demo | shot | clean
  src/rl_tex.h          API pública (compile-out -DRL_TEX_DISABLED)
  src/rl_tex_core.c     núcleo: entidades + picking + persistencia + compositor
  src/rl_tex_raylib.h   capa fina: lienzo→textura GPU + marco de selección
  ../../examples/textures/demo.c         "la pared de pegatinas" (drag, rueda, rotar, K/L)
  ../../test/textures/test_core.c   oráculo gtest (68 checks con números)
  ../../test/textures/fuzz_rl_tex.c   fuzz 12k ops con modelo de estado + goldens
  ../../test/textures/ghost.c       compile-out
  docs/ENGINE.md       método de los dos mundos (ANTES de programar)
  docs/API.md         referencia de la API
  docs/ROADMAP.md     qué falta (proyección 3D, atlas dinámico, etc.)
  STATUS.md           unidades cerradas con evidencia
```

## Uso mínimo

```c
RL_TEX_Init(1);
int tex = RL_TEX_AddTexture(bytesRGBA, w, h);      // la textura entra como datos
RL_TEX_Decal d = { .texId = tex, .u = .5f, .v = .5f, .w = .2f, .h = .2f,
                 .rotDeg = 15, .layer = 1, .blend = RL_TEX_BLEND_ALPHA,
                 .visible = true };
int id = RL_TEX_AddDecal(&d);
RL_TEX_Pick(u, v);                                 // agarrar con el ratón
RL_TEX_SetDecal(id, &nuevaConfig);                 // editar EN VIVO
RL_TEX_Save("bandeja.bin");  RL_TEX_Load("bandeja.bin");
uint8_t lienzo[128*128*4];
RL_TEX_Compose(lienzo, 128, 128);                  // compositor software
RL_TEX_Shutdown();
```

## Verificar

```bash
make test    # suite íntegra: 68 (oráculo gtest) + 9/9 (puentes) + 1064 (streaming) + fuzz 12k ops
             # + 9/9 (puente terreno) + 1064/1064 (streaming R8)
make ghost   # compila fuera con -DRL_TEX_DISABLED
make asan-stream  # oráculo R8 bajo ASAN+UBSAN (1064/1064, limpio)

# Demo visual — máquina del admin (raylib 6 real):
make demo RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # pared de pegatinas
make r8   RAYLIB_HOME=/home/ansmoun/Descargas/raylib/src   # streaming atlas 4096
# Sandbox (rlsw + Xvfb del cuartel, ver Central-/tools/setup):
make glshot RAYLIB_HOME=/workspace/raylib-src-6/src
#   -> ../../examples/textures/capture_final.png + ../../examples/textures/capture_r8.png
#   -> python3 ../../test/textures/pixel_oracle.py ... PIXEL_ORACLE_OK
#   -> corrida completa en ../../test/textures/last_run.log
```

- Ambas demos muestran **fps en el HUD** (GetFPS) y al salir imprimen el
  coste medio real por frame. Medido: módulo 0.063 ms/frame (stub
  headless, 600 frames) y 22.0 ms/frame con rasterizador SOFTWARE rlsw
  (GL por CPU del sandbox — cuello de botella del rasterizador, no del
  módulo: el lado GPU es 1 quad + overlay de texto, trivial para
  HD 2000 / GL 3.3). Capturas verificadas por
  `../../test/textures/pixel_oracle.py` (pared + 3 pegatinas por color, anti-pantalla-
  negra, robusto al quirk BGR de RLSW; captura negra sintética = FALLO).

## Parámetros (nada de todo-o-nada)

- Decal: textura, UV, tamaño ancho/alto independientes, rotación, capa,
  blending (ALFA/ADITIVO/MULTIPLICATIVO), visibilidad — todo editable en vivo.
- Almacén tipo atlas: 8 textures de hasta 128×128, 64 decals.
- Calidad 0-3 del compositor: paso de píxeles 4/2/1/1 (submuestreo de la época).
- Presupuesto: 16 decals sobre lienzo 128×128 = ~0.045 ms (límite 0.05;
  medido como mínimo de 5 tandas para blindarlo del ruido del scheduler).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rl_tex_compose`, gauge `decals_vivos`).
- **Procedural (16)**: puente campo fBm → textura/decal (`make bridge`).
- **Representación 3D (7)**: puente terreno → decal proyectado (UVs por
  malla pública; el render del quad es del consumidor).
