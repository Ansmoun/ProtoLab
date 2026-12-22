# ESTADO — gmath (núcleo F0 #1)

## v0.1.0 — módulo nuevo con las 8 puertas (2026-12-17, OMEGA)

**Qué**: álgebra lineal determinista unificada del motor — vec2/3/4,
mat4, quat, AABB/OBB, plano, rayo, esfera; column-major, v'=M·v, mano
derecha; funciones puras, semántica de valor, cero malloc, cero estado
global. Errores como valores (Invert singular => false+Identity, Norm(0)
=> ok=false, Slerp clampea t).

**Puertas** (estado en este paquete):
1. REFERENCIAS — docs/REFERENCIAS.md: HH H2 (determinismo como
   contrato), Filament (convenciones verificadas), idTech T3 (planos/
   slabs canónicos), Godot G19 (valor). Escrita ANTES del código.
2. DISEÑO — docs/DISENO.md: API pública completa, convenciones con
   check propio, límites y qué NO hace. Commiteado antes del código
   (commit 521e75c).
3. SISTEMA — catálogo §6.10 #1 completo: vec2/3/4, mat4 (12 ops),
   quat (8 ops), AABB (8), OBB (corners+raycast), plano (4), rayo (4),
   esfera. Feature techo: rutas SSE2 con fallback escalar IDÉNTICO,
   equivalencia byte a byte verificada (make simd).
4. VERIFICACIÓN — oráculo 55/55 con números exactos; golden binaria
   65536 floats (solo ops IEEE exactas: portable entre builds) byte a
   byte; fuzz 20k sembrado; ASan+UBSan limpio; compile-out; regresión
   por bug (2 bugs cazados, ambos con check nombrado).
5. RENDIMIENTO — presupuesto medido con fecha en README (mat4_mul
   10 ns, slerp 30 ns, ray-OBB 22 ns; límites duros en el oráculo).
6. DOCUMENTACIÓN — README con ejemplo que compila + contrato +
   presupuesto + límites; CREDITS.md.
7. DEMO + EVIDENCIA — "el laboratorio de álgebra": proyección 100%
   gmath, brazo por quats, arco de slerp, OBB + raycast con impacto;
   captura commiteada + pixel_oracle PIXEL_ORACLE_OK + capturas byte a
   byte deterministas + ultima_corrida.log.
8. AUDITORÍA ENTRE PARES — PENDIENTE (otra IA reproduce la evidencia y
   firma; no bloquea: se sigue con la siguiente unidad).

**Bugs cazados por el oráculo** (regresión incluida):
- InvertRigid aceptaba escalas (miraba solo la última fila) — ahora
  exige ortonormalidad de columnas.
- AABBRotated usaba el half-extent del eje equivocado — corregido a
  ext'_j = sum_k |R[j][k]| he_k.

**Consumidores previstos**: todos (F0 orden del roadmap: gtest+gci
siguen; gmotor/gmem/ganchos/gtime después).
