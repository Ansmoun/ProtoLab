# API — Post-proceso (18)

Post-proceso como DATOS: los efectos se declaran, el módulo decide cuáles
corren según el presupuesto. Sin GLSL aquí — la capa raylib aplica la
cadena activa que este núcleo decide.

## Ciclo de vida

```c
RLP_Init();          // limpia cadena y presupuesto
RLP_Shutdown();
```

## Declarar la cadena (el ORDEN CANÓNICO es del módulo)

```c
int  RLP_Add(int type, float intensity, int priority);  // id >= 0
void RLP_SetIntensity(int eff, float v);   // 0..1 en vivo
void RLP_SetWeight(int eff, float weight); // coste DECLARADO del pase
```

- Tipos (orden canónico de APLICACIÓN, Add inserta en su sitio):
  `RLP_PALETTE`, `RLP_QUANTIZE`, `RLP_DITHER`, `RLP_SCANLINE`, `RLP_VIGNETTE`.
- Prioridad = orden de SACRIFICIO al degradar: `RLP_PRI_LOW` muere primero,
  `RLP_PRI_HIGH` al final.
- Pesos por defecto (tabla `RLP_DEFAULT_W`): paleta 0.02, cuantizar 0.02,
  dither 0.03, scanline 0.01, viñeta 0.01 (suma 0.09).

## Presupuesto y escalones

```c
void  RLP_SetBudget(float weightSum);  // 0 = sin presupuesto (todo corre)
void  RLP_SetQuality(int q);           // 0..3: presets de subconjunto
```

- Con presupuesto: mientras `BudgetUsed > Budget` se saca el efecto de
  MENOR prioridad (empate: el más caro). `RLP_Tick()` ejecuta esa decisión
  CADA frame — con presupuesto holgado la cadena completa corre; con
  ajustado, degrada solo lo prescindible.
- Nada de todo o nada: intensity y weight son continuos.

## Por frame y lectura

```c
void  RLP_Tick(void);                    // decide la cadena activa
int   RLP_N(void);                       // efectos declarados
int   RLP_Get(int i, RLP_Eff *out);      // en ORDEN CANÓNICO
int   RLP_ActiveN(void);                 // activos este frame
float RLP_BudgetUsed(void);              // suma de pesos activos
float RLP_BudgetSum(void);               // presupuesto declarado
```

- La capa raylib lee `RLP_Get` y aplica SOLO los `active==1` con su
  intensity; el juego nunca decide el orden ni el sacrificio.
- Verificado en el puente del laboratorio (telemetry/test_bridge_lab.c):
  presupuesto 0.06 → 3 de 5 activos; presupuesto 0 → los 5; orden
  canónico intacto en lectura.

## Errores comunes

1. **Asumir pesos de 0.04 por efecto**: los defaults son la tabla de
   arriba (suma 0.09); calcula tu presupuesto con ella o fija los pesos
   con `RLP_SetWeight`.
2. **Reordenar efectos tú mismo**: el orden es del módulo; si el tuyo
   difiere, el look no coincide con la decisión de presupuesto.
3. **`SetBudget(0)` para "apagar todo"**: 0 = SIN presupuesto (corre
   TODO). Para vaciar la cadena, no la declares o usa quality 0.
