# BUGS CONOCIDOS — joltc

## CastRay requiere direction escalada por distancia

`JPH_NarrowPhaseQuery_CastRay` sigue la semántica de Jolt Physics C++:

- `inDirection` NO es un vector normalizado. Codifica **direction ×
  max_distance** (la longitud del vector es el alcance del rayo).
- `rayResult.fraction` en la entrada debe estar en **[0, 1]** — es la
  fracción del vector `inDirection` a recorrer, NO una distancia.
  Valores > 1 se clampan a 1.0.
- `rayResult.fraction` en la salida es la fracción donde ocurrió el hit
  (0 = origen, 1 = origen + inDirection).

### Uso incorrecto (el demo_jolt.c original)

```c
JPH_Vec3 rayDir = { 0.0f, -1.0f, 0.0f };  // longitud 1 = alcance 1 unidad
rayResult.fraction = 2.0f;                 // clampeado a 1.0
// Rayo de solo 1 unidad de alcance → casi siempre "sin hit"
```

### Uso correcto

```c
float max_dist = 20.0f;
JPH_Vec3 rayDir = { 0.0f, -1.0f * max_dist, 0.0f };  // alcance = max_dist
rayResult.fraction = 1.0f;                            // recorrer todo el vector
bool hit = JPH_NarrowPhaseQuery_CastRay(nq, &origin, &rayDir,
                                        &rayResult, NULL, NULL, NULL);
if (hit) {
    float distance = rayResult.fraction * max_dist;
}
```

Referencia de implementación correcta:
`modules/gphys3d/gphys3d.c` → `gphys3d_raycast()`.
