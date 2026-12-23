# ProtoLab — Hoja de Ruta del Motor

Estado de módulos, gaps vs motores maduros, y prioridades.
Actualizado: 2026-12-23.

---

## Estado de Módulos (48 total)

### Maduro (v0.2+ con oráculos verdes)
| Módulo | Versión | Descripción |
|---|---|---|
| gmem | v0.3.0 | Allocadores arena/pool, tracking |
| gmath | v0.1.0 | Álgebra lineal determinista |
| gtime | v0.1.0 | Reloj maestro, timers, tweens |
| gconf | v0.1.0 | Configuración con hot-reload |
| gsave | v0.2.0 | Guardado con compresión |
| gworld | v0.1.0 | ECS sobre flecs |
| gscript | v0.2.0 | LuaJIT scripting |
| gphys | v0.1.0 | Física sobre Box2D |
| gassets | v0.1.0 | Carga de recursos |
| gjob | v0.1.0 | Jobs sobre enkiTS |
| gui | v0.1.0 | UI sobre Nuklear |
| hooks | v0.1.0 | Sistema de anchors |
| audio | v0.1.0 | Audio con buses |
| camera | v0.1.0 | Cámaras 2D/3D |
| particles | v0.1.0 | Sistema de partículas |
| rlight | v0.14.1 | Iluminación 3D |
| telemetry | v0.1.0 | Profiling |
| textures | v0.2.0 | Canvas y decals |

### En Desarrollo (v0.1.0 — núcleo básico)
- **Rendering**: gdraw, gbatch, postfx, gsprite, gtiles
- **3D**: gmesh, repr3d, garena, gscene, glight
- **IA/Navegación**: ai, gnav
- **Red**: gnet
- **Editor**: geditor
- **Utilidades**: gpack, gsave, gloc, gconsole, gevent, ginput, gmem, gnet, goctree

### Inmaduros / Sin versión
- glight, gprofile, repr3d — sin versión tanımlada

---

## Gaps vs Motores Maduros

Comparado con Unity, Unreal, Godot, LÖVE, bgfx, Filament:

### Rendering
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Pipeline | Forward básico | Deferred, Forward+, Clustered |
| Shadows | Planar/simple | CSM, VSM, PCF, contact shadows |
| Post-processing | Scanline/vignette/quantize | Bloom, HDR, tonemapping, DOF, SSR |
| Materials | Básico | PBR, shader graph, node editor |
| Batching | Manual | Auto-batching, instancing, SRP Batcher |
| Occlusion | Manual | Hierarchical Z, software occlusion |
| LOD | Manual | Auto LOD, imposters |

### Scene / World
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Scene Graph | gscene básico | Árbol con culling, LOD, occlusion culling |
| ECS | gworld (flecs) | ECS completo con systems |
| Prefabs | No | Prefabs, variants, nested |
| Serialization | gsave básico | Binary, JSON, YAML, scene files |

### Animation
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Skeletal | ganim v0.2.0 | retargeting, blend trees, root motion |
| 2D | gsprite básico | Sprite atlas, 9-slice, animation controller |
| Procedural | procedural v0.2.0 | Curve editor, noise tools |

### Physics
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Engine | Box2D (2D) | Bullet, PhysX, Jolt |
| 3D | No | Rigid bodies, joints, character controllers |
| Cloth | deform v0.2.0 | Cloth solver, soft bodies |
| Collision | Basic | Broadphase eficiente, CCD, contact manifolds |

### Audio
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Spatial | 2D/3D básico | HRTF, reverb zones, occlusion |
| Music | Loop sintetizado | Adaptive music, transition system |
| Mixing | Buses básico | Mixer con effects, sidechain |

### Networking
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Transport | gnet básico | ENet, Steam networking |
| Netcode | Lockstep | Predictive, rollback, interpolation |
| Replication | No | Entity replication, interest management |

### Editor / Tooling
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Editor | geditor runtime básico | Visual editor completo |
| Debugging | telemetry básico | Breakpoints, watch, profiler GPU |
| Asset Pipeline | gassets básico | Import settings, dependency graph |
| Scripting | LuaJIT | C#, GDScript, Blueprint |

### Platform / Porting
| Área | ProtoLab | Motores maduros |
|---|---|---|
| Platforms | Desktop (X11) | Mobile, Web, Console, VR |
| Input | Keyboard/mouse | Gamepad, touch, motion |
| Save | Binary | Cloud save, multi-slot |

---

## Prioridades

### Alta (estabilidad)
1. **CI/CD**: GitHub Actions para oráculos en cada PR
2. **Init/Shutdown transaccional**: rollback si un módulo falla
3. **Dirty rectangle rendering**: solo redibujar pixeles que cambian
4. **Tests E2E**: juego completo headless por N frames

### Media (funcionalidad)
5. **Batching de draw calls**: instancing para partículas y sprites
6. **LOD automático**: basado en FPS medido
7. **Shader system**: materials con shaders custom
8. **Audio spatial avanzado**: HRTF, reverb zones

### Baja (features avanzadas)
9. **Physics 3D**: rigid bodies, joints
10. **Animation advanced**: blend trees, retargeting
11. **Editor visual**: scene editor, property inspector
12. **Networking advanced**: predictive netcode, rollback

---

## Métricas de Estabilidad

- [ ] CI verde en todos los PRs
- [ ] 0 crashes en juego completo headless 10k frames
- [ ] 60 FPS estable en hardware integrado (Intel HD)
- [ ] 0 memory leaks en shutdown
- [ ] Determinismo verificado (mismo seed = mismo estado)
