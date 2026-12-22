# FEEDBACK ADMIN — modules/postfx (prueba en máquina real)

Fecha: 2026-12-16 (~21:45 VET) · Máquina: `void` (Intel HD 2000, Mesa
26.2.6, OpenGL 3.3 Core).

## Resultado: SOLO PANTALLA NEGRA

El binario corre sin errores (ver log del admin: shaders compilados,
FBOs creados/descargados, dos pasadas 960x540 y 1024x768, ventana
cerrada sola en segundos). Síntoma: render a FBO correcto pero el blit
final a pantalla se ve negro.

Pistas para diagnóstico (agente de próxima sesión):

- La demo parece una secuencia AUTOMATIZADA corta (dos resoluciones y
  cierra) — primero confirmar si era eso y no un render roto: correr
  con un modo interactivo o --shot si existe.
- GPU objetivo: SNB GT1 es un hardware muy viejo; verificar que el
  pipeline final (paso del FBO al backbuffer) no dependa de nada fuera
  de GL 3.3. El make enlazó con las libs del sandbox
  (-L/workspace/x11root) por el default X11ROOT del Makefile: en el PC
  del admin funcionó igual, pero dejar X11ROOT en vacío de default es
  deuda del Makefile (mismo patrón ya corregido en fps).
-El hardware del admin queda registrado como RESTRICCIÓN GLOBAL de ProtoLab:
  todo efecto visual debe verse en Intel HD 2000 / GL 3.3.
