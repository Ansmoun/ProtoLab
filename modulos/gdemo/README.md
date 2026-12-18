# gdemo — framework de escenas (F2 #10, catálogo §6.10)

Escenas de prueba compuestas headless: el host registra escenas (estado +
iniciar + avanzar + huella) y gdemo las corre con **auto** (todas las
escenas, frames completos) o **shot** (N frames + huella). El reporte
textual determinista es la evidencia unificada: dos corridas de la misma
sesión producen los mismos bytes (H2: estado inicial + avances = sesión
bit-exacto). Perfil opcional por zonas de gprofile (reloj inyectable del
host; sin reloj la corrida sigue OK y el perfil se desactiva de facto).
Núcleo C99 sin raylib, cero malloc, sin reloj ni azar propios.

## Uso

```c
GDM_Init();
GDM_Registrar(&(GDM_Escena){.nombre = "fisica", .frames = 300,
    .iniciar = mi_init, .avanzar = mi_frame, .huella = mi_hash, .ud = &st});

char rep[512]; size_t u;
GDM_Auto(rep, sizeof rep, &u);        /* --auto: todas las escenas */
GDM_Shot("fisica", 40, rep, sizeof rep, &u);   /* --shot: 40 frames */
```

Reporte: `DEMO auto: <n> escenas` + `<nombre> frames=<f> huella=%08x`
por escena; shot: `DEMO shot <nombre> frames=<n> huella=%08x`.

## Verificación

- `make test`: oráculo gtest 66 checks (huella bit-exacto entre corridas
  auto y shot, shot parcial == modelo manual, shot n=0 = estado inicial,
  n > frames = ESTADO, techos de registro 16/duplicado/nombre, perfil
  headless con hits = frames y sin reloj no falla, cap del buffer con
  truncado prefijo) + fuzz 20k con escenas LCG espejo (huella y reporte
  espejo == módulo) + golden de sesión SIN timings
  (tests/golden/gdemo_f0_sesion.golden, SHA e092ce35, 3 corridas
  idénticas e idéntico bajo ASan/UBSan).
- `make asan`: lo mismo bajo ASan+UBSan (0 errores).
- `make demo`: demo headless 13/13 fases EXIT 0.
- Presupuestos (GT_Budget, gcc -O2, medidos 2026-12-18): Auto 3 escenas ×
  1000 frames ≤ 1.00 ms; Shot 100 frames ≤ 0.10 ms. Holgura ASan ×10.
- Evidencia: tests/ultima_corrida.log.
