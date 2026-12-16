# RETROSPECTIVA — ¿a dónde se fue el tiempo del motor? (COORD, 2026-12-16)

Petición del admin tras probar los demos: "me cuesta comprender por qué
todo va tan lento, no vi física, ni partículas 2D a detalle, ni
postprocesado que diga que le invirtieron 16 horas sin parar".

## La medición (main de hoy, con datos, no de memoria)

- 34 módulos: ~1,0 MILLÓN de líneas de src + ~1,46 MILLONES de líneas
  de tests/oráculos. El trabajo EXISTE y es enorme.
- Pero solo ~17 demos abren ventana, y el admin solo pudo VERIFICAR
  tres cosas en su máquina: fps (decente), rlight (bien), pong (verde
  con bugs). Postfx: pantalla negra. Partículas: demo headless.

## Las tres causas reales del ritmo percibido

1. **ANCHO ANTES QUE PROFUNDO**: el plan levantó los 34 módulos en
   paralelo con tests+goldens cada uno. Resultado: todo existe a media
   profundidad y nada brilla. Los módulos que el admin quiere VER
   (gphys 33k líneas, particles 16k, postfx 23k) están a mitad de la
   tabla, mientras rlight (127k) o gconf (85k) acapararon esfuerzo sin
   demo visible aún.
2. **CULTURA HEADLESS**: el desarrollo fue oracle-first en sandbox SIN
   GPU. Cada hora produjo checks verdes, no píxeles. El oráculo mide
   lógica, no experiencia. La lección A-111 (núcleo vs demo) es la
   misma enfermedad a escala de motor.
3. **COSTO DE PROCESO DEL DÍA**: fusiones a main, renombres de IAs,
   reescritura de prompts, retirada del sistema de comunicación
   inestable, aligerado del glb, documentación de feedback. Necesario,
   pero fueron horas que no produjeron módulo ni píxel.

## Corrección de rumbo (A-113)

- CONGELAR el ancho: cero módulos nuevos.
- Definición de MADUREZ por módulo: demo visual que el admin puede
  compilar y correr + performance verificada en Intel HD 2000 + golden
  + docs. Un módulo sin demo visible NO está maduro.
- Profundidad en este orden (los que sirven a los dos juegos):
  gphys -> particles(2D) -> postfx -> texturas/gmat -> ganim+gassets
  (soldado en pantalla) -> audio -> gui -> ginput.
- PONG se convierte en la MUESTRA VERTICAL: portales, obstáculos,
  estadio oscilante, modos/dificultad = cada feature estresa un módulo
  y produce progreso visible.
- CADENCIA: cada sesión debe terminar con algo que el admin pueda
  compilar y correr. Si una sesión no produce un artefacto ejecutable
  nuevo, la sesión falló aunque sus checks estén verdes.
