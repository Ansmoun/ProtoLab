# NOTES_BRIDGES.md — Estado de bridges entre módulos ProtoLab

Fecha: 2026-12-23.

## gmesh → grender3d

**Estado: FUNCIONAL** (con adaptación de layout en el caller).

- Demo: `examples/demo_gmesh_render/` (headless, EGL surfaceless + FBO)
- GLB de prueba: `prototypes/fps/assets/props_barriles_cajas.glb` (83 KB)
- Exit codes: build 0, run 0
- Pixel central leído: RGBA(125,125,210,255) ≠ clear color → geometría visible ✓

### Adaptación de layout necesaria

| | gmesh | grender3d |
|---|-------|-----------|
| Vertex format | Declarativo (bits GME_VF_*): pos(12B)+normal(12B)+uv(8B) = **32B** | Fijo: pos(12B)+color(12B) = **24B** |
| Índices | `uint16_t*` | `int*` |

La adaptación se hace en el caller (demo_gmesh_render/main.c): extrae pos
del offset 0, deriva color de la normal (n*0.5+0.5 para visualizar
orientación), y convierte índices u16→int. ~30 líneas, sin módulo bridge
separado.

**Decisión de diseño**: no se creó `gmesh_bridge` como módulo separado —
la adaptación es suficientemente pequeña para vivir en el caller. Si el
FPS integrador necesita este bridge regularmente, se puede extraer a un
módulo `gmesh_bridge` (S).

**Known defect**: UV descartada — el FPS probe la expone al primer prop
texturizado (ver DEF-001 en DEFECTS.md). Los UVs del GLB (GME_VF_UV) se
pierden en la adaptación 32B→24B; grender3d no tiene slot para UVs en su
vertex format fijo.

## grender3d → ginput_x11

**Estado: FUNCIONAL** (Display* compartido vía getters — DEF-005 resuelto).

- Adapter: `modules/ginput/src/ginput_x11.c` + `.h`
- API: `ginput_x11_create/poll/key_down/mouse_button_down/mouse_delta/should_quit/destroy`
- **Pointer grab+warp (2026-12-23, DEF-004 resuelto)**:
  `ginput_x11_grab_pointer/ungrab_pointer/poll_warp` — mouse-look
  infinito. `poll_warp` = poll + XWarpPointer al centro cada frame
  (el delta del warp se ignora). Verificado con XTEST en Xvfb :99:
  deltas consistentemente no-cero al inyectar motion contra el borde
  (390px/iter), vs (0,0) sin warp. Readback de pixel confirma rotación
  visual de la cámara.
- **Integración (2026-12-23)**: `grender3d_get_display()` y
  `grender3d_get_window()` exponen el Display* y Window internos para que
  ginput_x11 se adjunte a la MISMA ventana de render. En backend headless
  ambos retornan NULL/0. Verificado end-to-end: MotionNotify sintético en
  la ventana de render → mouse_delta detecta deltas Correctamente.
- Test: `make -C modules/ginput test_x11` — includes inyección end-to-end
  de eventos KeyPress/KeyRelease sintéticos vía XSendEvent (detectados OK)
- ASan: sin leaks
- Demo: `examples/demo_ginput_x11/` (ventana + poll + print de teclas)

### Integración con el núcleo ginput (GI_*)

El adapter X11 es de BAJO NIVEL (estado crudo de teclas/ratón). Para
alimentar el sistema de acciones de ginput (GI_AddAction/GI_Bind/GI_Down),
el caller debe traducir: por frame, después de `ginput_x11_poll()`, llamar
`GI_SetButton(source, control, ginput_x11_key_down(ctx, keysym))` para las
teclas relevante. Esto es similar al patrón del adapter raylib
(`ginput_raylib.h`).

## gphys3d → (sin bridge pendiente)

gphys3d está completo y verificado (wrapper sobre joltc). No requiere bridge
con otros módulos en esta fase.
