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
2. **Viento y tejidos**: fuerza ambiental continua por vértice (bandera/
   vegetación) integrada en `RLDF_Tick` con presupuesto.
3. **Morph targets**: mezclar dos buffers declarados (peso 0..1) — el
   desplazamiento por vértice ya es un morph dinámico; falta el API.
4. **Solver PBD suave** (unidad grande): restricciones de distancia entre
   vértices vecinos cuando el material pida soft body de verdad.
5. **Hook de Físicas (8)**: cuando exista, recibir impulso+contacto de su
   API en vez de datos crudos (el consumidor hace de puente ya hoy).

## Fuera de alcance deliberado (ver MOTOR.md §4)

- Skinning/huesos (sprites con huesos es otra familia).
- Deformación en GPU (RLSW del laboratorio no soporta GLSL; hook anotado).
- Fractura/cristal roto (necesita topología dinámica; ROADMAP lejano).
