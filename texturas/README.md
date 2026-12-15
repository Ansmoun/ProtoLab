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
  demo/demo.c         "la pared de pegatinas" (drag, rueda, rotar, K/L)
  tests/test_core.c   oráculo determinista (30 checks con números)
  tests/ghost.c       compile-out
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
make test    # 30/30: picking con rotación, blending exacto, Save/Load
             #        idempotente (memcmp=0), corrupción=-2, presupuesto
make ghost   # compila fuera con -DRLTX_DISABLED
make demo    # "la pared de pegatinas" (--png ruta importa un PNG real)
```

## Parámetros (nada de todo-o-nada)

- Decal: textura, UV, tamaño ancho/alto independientes, rotación, capa,
  blending (ALFA/ADITIVO/MULTIPLICATIVO), visibilidad — todo editable en vivo.
- Almacén tipo atlas: 8 texturas de hasta 128×128, 64 decals.
- Calidad 0-3 del compositor: paso de píxeles 4/2/1/1 (submuestreo de la época).
- Presupuesto: 16 decals sobre lienzo 128×128 = 0.04558 ms (límite 0.05).

## Dependencias de otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rltx_compose`, gauge `decals_vivos`).
- **Representación 3D (7) — NO EXISTE AÚN**: los decals viven en UV de
  lienzo; la proyección sobre geometría 3D queda anotada en ROADMAP.
