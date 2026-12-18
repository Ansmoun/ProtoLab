# gbatch — REFERENCIAS (puertas 1-2, unidad F1 #5 del catálogo §6.10)

Unidad: **batching por material, frustum culling, orden estable**.
Notas del catálogo (occlusion culling, instancing) quedan FUERA — descarte
al final.

## Qué adoptamos (fichas cuartel, con citas)

**bgfx B2 `alfa-B2-views-orden-frame.md` — orden del frame por clave.**
"el frame se compone de hasta 4096 views ordenadas por ID; el juego encola
draw calls con un encoder y bgfx ordena todo el frame con una clave de 64
bits" y los 3 modos de orden dentro de la view: SortProgram (program/blend
primero — minimiza cambios de estado), SortDepth y SortSequence (orden de
envío — determinista); el sort es RADIX sobre arrays planos (B2: secc. 2).
ADOTAMOS: la clave de orden de gbatch pone el MATERIAL en los bits altos
(minimiza cambios de estado — la idea de SortProgram a escala de lote) y el
orden de envío como desempate (SortSequence — determinismo); el sort es
radix/counting sobre arrays planos, jamás comparación con Q(n log n) con
swap inestable. NO copiamos: encoders por hilo, views con framebuffer ni
el binding C99 de bgfx (eso es del backend, otra unidad).

**id Tech 2/4 T3 `alfa-T3-bsp-pvs.md` — culling por frame con caché.**
"R_MarkLeaves compara la hoja de vista actual con la anterior (cache: si es
la misma y vis no está forzada, no re-marca)" (WinQuake/gl_rsurf.c:1349-1375,
r_oldviewleaf en 1356) y "buffers estáticos con máximos fijos... memoria
preasignada, cero malloc en caliente" (bspfile.h:37). ADOTAMOS: el resultado
del culling de un frame se computa sobre arrays planos preasignados con
máximos fijos (filosofía de la casa, ahora con cita); la CACHÉ de culling
por elemento (no re-testear lo ya descartado en el mismo frame) se adopta
como decisión de diseño: el culling corre una vez por Push, no por consulta.
NO copiamos: PVS precalculado por hojas (requiere BSP precompilado; gbatch
es dinámico — la nota occlusion culling del catálogo queda para después).

**gsprite (módulo de la casa, auditoría CHARLIE 2026-12-18) — counting
sort estable como modelo verificado.** El oráculo de gsprite verifica
"UN frame por iteración BIT A BIT contra modelo counting-sort estable:
lotes, orden, monotonia" (registro). ADOTAMOS el mismo contrato verificado:
lotes por material en orden creciente, dentro del lote el orden de envío
intacto, monotonia de claves.

**Frustum analítico: precedente camera (F0 cerrado, commit camera).**
RLC_Frustum produce 6 planos [a,b,c,d] con |n|=1 de la transformada final.
gbatch los CONSUME como dato (no los recalcula): un elemento con esfera
(cx,cy,cz,r) está fuera si dist(n,p)+d < -r para algún plano. Test de
esfera contra plano, sin dependencia de gmath en el núcleo.

## Qué descartamos y por qué

- **Occlusion culling** (nota del catálogo): requiere z-buffer/HZB del
  backend; unidad posterior.
- **Instancing** (nota): decisión del backend al dibujar; gbatch solo agrupa
  datos.
- **PVS/BSP precompilado** (T3): mundo dinámico de la casa; el culling de
  gbatch es por frustum + esferas de elemento.
- **Clave de 64 bits con view id dominante** (B2): gbatch no tiene views
  (eso es del orden del frame del backend); nuestra clave es material en
  bits altos + secuencia en los bajos, dentro de una lista ya perteneciente
  a una vista.
- **SortDepth front-to-back**: correcto para early-z del backend; el orden
  estable por material + secuencia es el contrato del contenedor (el
  backend puede re-ordenar depth si quiere).

## Contrato que sale de esto (resumen; detalle en DISENO.md)

Frame = Begin → Push × N (con esfera y material) → End: culling por
frustum una vez por Push, counting-sort estable por material, lotes
{material, first, count} monótonos, consulta O(1). Arrays planos con
máximos fijos, cero malloc, determinista bit a bit.
