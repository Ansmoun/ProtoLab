# ROADMAP — Deformación (19)

## Cerrado

- [x] Material declarado con parámetros (stiffness/recovery/plasticity/
      damping) + 3 surface types de fábrica.
- [x] Impacto como dato con kernel de falloff 1-t², elástico/plástico
      separados, recuperación independiente del framerate.
- [x] Squash & stretch estilizado con conservación de volumen.
- [x] Calidad 0-3 (submuestreo del kernel con herencia suave).
- [x] Oráculo 18/18; ghost compile-out; presupuesto verificado.
- [x] Demo "la chapa" (clic = abolladura, materiales en caliente, trauma
      de Cámara por API) verificada por píxeles bajo RLSW/Xvfb (diff
      impactada vs plana: 7.505 px = 1.45%).

## Pendiente (siguientes unidades, en orden)

1. ~~**Doblar/torcer/colmear**~~ — **HECHO (2026-12-15)**:
   `RLDF_SetOperator` + `RLDF_OpCfg` (bend circular estándar de DCC con
   radio 1/amp, twist rotación pura, wave viajera; amp=0 = identidad;
   4096 verts = 0.025 ms; los impactos componen sobre la forma doblada).
2. ~~**Viento y tejidos**~~ — **HECHO (2026-12-15)**: `RLDF_SetWind`
   (brisa global + rafaga senoidal determinista; entra por el buffer
   elastico → sag de equilibrio con goma y vuelta al cortar; Tick 4096
   verts = 0.008 ms).
3. ~~**Morph targets**~~ — **HECHO (2026-12-15)**: `RLDF_SetMorph` +
   `RLDF_MorphWeight` (lerp base↔target con peso recortado a [0,1];
   re-cooking determinista; impactos componen encima; 4096 verts <
   0.01 ms).
4. ~~**Solver PBD suave**~~ — **HECHO (2026-12-15)**:
   `RLDF_SetPBD(meshId, stiffness, iterations)` + `RLDF_PBDConstraints`:
   proyección de restricciones de distancia sobre los 4 vecinos-K del
   reposo (topología construida una vez, sin malloc), Gauss-Seidel de
   orden fijo = determinista. Cohesión medida: desviación de aristas
   tras impacto 0.02 → 0.00; Tick 4096 verts + 16384 restr + 4 iters =
   0.27 ms.
5. **Hook de Físicas (8)**: cuando exista, recibir impulso+contacto de su
   API en vez de datos crudos (el consumidor hace de puente ya hoy).

## Fuera de alcance deliberado (ver ENGINE.md §4)

- Skinning/huesos (sprites con huesos es otra familia).
- Deformación en GPU (RLSW del laboratorio no soporta GLSL; hook anotado).
- Fractura/cristal roto (necesita topología dinámica; ROADMAP lejano).
