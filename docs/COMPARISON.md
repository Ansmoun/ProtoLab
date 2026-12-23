# ProtoLab — Comparación Exhaustiva vs Motores Gráficos Maduros

Análisis detallado de los 48 módulos de ProtoLab comparado con Unity, Unreal Engine, Godot, LÖVE, bgfx, Filament, O3DE.
Fecha: 2026-12-23.

---

## 1. MODO DE JUEGO / GAME LOOP

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE | bgfx |
|---|---|---|---|---|---|---|
| Fixed timestep loop | ✅ gmotor (60Hz) | ✅ | ✅ | ✅ | ✅ | ✅ |
| Variable timestep | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ |
| Interpolation (render) | ❌ PENDIENTE | ✅ | ✅ | ✅ | ✅ | ✅ |
| Time scale / slow-mo | ✅ gtime | ✅ | ✅ | ✅ | ✅ | ❌ |
| Pause / resume | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ |
| Frame budget / cap | ✅ SetTargetFPS | ✅ | ✅ | ✅ | ✅ | ✅ |
| Delta time injection | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |

**Gap crítico**: No hay interpolación entre ticks de física y render. El render usa el estado del último tick, causando jitter visual a 60Hz.

---

## 2. RENDERING PIPELINE

| Fonction | ProtoLab | Unity | Unreal | Godot | bgfx | Filament |
|---|---|---|---|---|---|---|
| Forward rendering | ✅ básico | ✅ | ✅ | ✅ | ✅ | ✅ |
| Deferred rendering | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |
| Forward+ / Clustered | ❌ | ✅ (URP) | ✅ | ❌ | ❌ | ✅ |
| MSAA | ❌ (deshabilitado) | ✅ | ✅ | ✅ | ✅ | ✅ |
| FXAA / TAA | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |
| HDR rendering | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |
| Tonemapping | ✅ postfx (básico) | ✅ | ✅ | ✅ | ❌ | ✅ |
| Bloom | ✅ postfx | ✅ | ✅ | ✅ | ❌ | ✅ |
| Depth of Field | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |
| Screen Space Reflections | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |
| Ambient Occlusion (SSAO) | ✅ rlight (baked) | ✅ | ✅ | ✅ | ❌ | ✅ |
| Volumetric lighting | ❌ | ✅ | ✅ | ✅ | ❌ | ✅ |

**Gap crítico**: No hay deferred rendering, HDR, ni post-processing avanzado. El pipeline es forward básico.

---

## 3. SHADERS Y MATERIALES

| Fonction | ProtoLab | Unity | Unreal | Godot | bgfx |
|---|---|---|---|---|---|
| Custom shaders (GLSL) | ❌ | ✅ | ✅ (HLSL) | ✅ | ✅ |
| Shader graph / node editor | ❌ | ✅ (Shader Graph) | ✅ (Material Editor) | ✅ | ❌ |
| PBR materials | ❌ básico | ✅ | ✅ | ✅ | ❌ |
| Material instances | ❌ | ✅ | ✅ | ✅ | ❌ |
| Material variants | ❌ | ✅ | ✅ | ✅ | ❌ |
| Shader permutations | ❌ | ✅ | ✅ | ✅ | ❌ |
| Hot reload shaders | ❌ | ✅ | ✅ | ✅ | ❌ |
| gmat (material module) | ✅ v0.2.0 básico | — | — | — | — |

**Gap crítico**: No hay sistema de shaders custom. gmat es solo datos de material, sin shaders associated.

---

## 4. ESCENA / MUNDO / ECS

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Scene graph / hierarchy | ✅ gscene v0.2.0 | ✅ | ✅ | ✅ | ❌ |
| Transform hierarchy | ✅ | ✅ | ✅ | ✅ | ❌ |
| ECS (Entity Component System) | ✅ gworld (flecs) | ✅ (DOTS) | ✅ | ✅ | ❌ |
| Prefabs | ❌ | ✅ | ✅ (Blueprints) | ✅ (PackedScene) | ❌ |
| Prefab variants | ❌ | ✅ | ✅ | ✅ | ❌ |
| Nested prefabs | ❌ | ✅ | ✅ | ✅ | ❌ |
| Scene instancing | ❌ | ✅ | ✅ | ✅ | ❌ |
| Occlusion culling | ❌ | ✅ | ✅ | ✅ | ❌ |
| Frustum culling | ❌ manual | ✅ auto | ✅ auto | ✅ auto | ❌ |
| LOD system | ❌ manual | ✅ auto | ✅ auto | ✅ auto | ❌ |
| Serialization (scene save) | ✅ gsave básico | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: No hay prefabs, culling automático, ni LOD automático. gscene es solo un grafo de transforms básico.

---

## 5. ANIMACIÓN

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Skeletal animation | ✅ ganim v0.2.0 | ✅ | ✅ | ✅ | ❌ |
| Animation clips | ✅ | ✅ | ✅ | ✅ | ✅ |
| Animation blending | ❌ | ✅ (Blend Trees) | ✅ (Anim Blueprint) | ✅ (AnimationTree) | ❌ |
| Blend trees | ❌ | ✅ | ✅ | ✅ | ❌ |
| Root motion | ❌ | ✅ | ✅ | ✅ | ❌ |
| Retargeting | ❌ | ✅ | ✅ | ✅ | ❌ |
| IK (Inverse Kinematics) | ❌ | ✅ | ✅ | ✅ | ❌ |
| 2D sprite animation | ✅ gsprite | ✅ | ✅ | ✅ | ✅ |
| Sprite atlas | ❌ | ✅ | ✅ | ✅ | ❌ |
| 9-slice sprites | ❌ | ✅ | ✅ | ✅ | ❌ |
| Procedural animation | ✅ procedural v0.2.0 | ✅ | ✅ | ✅ | ✅ |

**Gap crítico**: No hay blend trees, root motion, retargeting, ni IK. ganim es solo playback de clips.

---

## 6. FÍSICA

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| 2D physics | ✅ gphys (Box2D) | ✅ | ✅ | ✅ | ✅ (Box2D) |
| 3D physics | ❌ | ✅ (PhysX) | ✅ (PhysX) | ✅ (Godot Physics) | ❌ |
| Rigid bodies | ✅ 2D | ✅ 2D/3D | ✅ 2D/3D | ✅ 2D/3D | ✅ 2D |
| Joints / constraints | ✅ básico | ✅ | ✅ | ✅ | ✅ |
| Character controllers | ❌ | ✅ | ✅ | ✅ | ❌ |
| Cloth simulation | ✅ deform v0.2.0 | ✅ | ✅ | ✅ | ❌ |
| Soft bodies | ❌ | ✅ | ✅ | ✅ | ❌ |
| Continuous Collision Detection | ❌ | ✅ | ✅ | ✅ | ❌ |
| Broadphase optimization | ✅ grid | ✅ BVH | ✅ BVH | ✅ BVH | ✅ |
| Collision layers/masks | ✅ | ✅ | ✅ | ✅ | ✅ |
| Raycasting | ✅ GP_Raycast | ✅ | ✅ | ✅ | ✅ |
| Physics materials | ✅ friction/restitution | ✅ | ✅ | ✅ | ✅ |

**Gap crítico**: No hay física 3D, character controllers, CCD, ni soft bodies. Solo 2D con Box2D.

---

## 7. AUDIO

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| 2D audio | ✅ audio module | ✅ | ✅ | ✅ | ✅ |
| 3D spatial audio | ✅ básico | ✅ | ✅ | ✅ | ✅ |
| HRTF (binaural) | ❌ | ✅ | ✅ | ✅ | ❌ |
| Audio buses / mixing | ✅ | ✅ | ✅ | ✅ | ✅ |
| Audio effects (reverb, etc) | ❌ | ✅ | ✅ | ✅ | ❌ |
| Reverb zones | ❌ | ✅ | ✅ | ✅ | ❌ |
| Occlusion / obstruction | ❌ | ✅ | ✅ | ✅ | ❌ |
| Adaptive music | ❌ | ✅ | ✅ | ✅ | ❌ |
| Music transitions | ❌ | ✅ | ✅ | ✅ | ❌ |
| Voice chat | ❌ | ✅ | ✅ | ✅ | ❌ |
| Audio compression | ❌ | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: No hay HRTF, reverb zones, occlusion, ni adaptive music. Audio es básico 2D/3D con buses.

---

## 8. RED / NETWORKING

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Transport layer | ✅ gnet básico | ✅ | ✅ | ✅ | ❌ |
| UDP/TCP | ✅ | ✅ | ✅ | ✅ | ❌ |
| Lockstep netcode | ✅ | ❌ | ❌ | ❌ | ❌ |
| Predictive netcode | ❌ | ✅ | ✅ | ✅ | ❌ |
| Rollback netcode | ❌ | ✅ | ✅ | ✅ | ❌ |
| Client-side prediction | ❌ | ✅ | ✅ | ✅ | ❌ |
| Server reconciliation | ❌ | ✅ | ✅ | ✅ | ❌ |
| Interpolation | ❌ | ✅ | ✅ | ✅ | ❌ |
| Entity replication | ❌ | ✅ | ✅ | ✅ | ❌ |
| Interest management | ❌ | ✅ | ✅ | ✅ | ❌ |
| NAT traversal | ❌ | ✅ | ✅ | ✅ | ❌ |
| Matchmaking | ❌ | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: No hay predictive netcode, rollback, ni replication. gnet es solo transporte básico con lockstep.

---

## 9. EDITOR / TOOLING

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Visual editor | ❌ | ✅ | ✅ | ✅ | ❌ |
| Scene editor | ❌ | ✅ | ✅ | ✅ | ❌ |
| Property inspector | ✅ geditor runtime | ✅ | ✅ | ✅ | ❌ |
| Animation editor | ❌ | ✅ | ✅ | ✅ | ❌ |
| Shader editor | ❌ | ✅ | ✅ | ✅ | ❌ |
| Particle editor | ❌ | ✅ | ✅ | ✅ | ❌ |
| Profiler (CPU) | ✅ telemetry | ✅ | ✅ | ✅ | ❌ |
| Profiler (GPU) | ❌ | ✅ | ✅ | ✅ | ❌ |
| Memory profiler | ❌ | ✅ | ✅ | ✅ | ❌ |
| Debug console | ✅ gconsole | ✅ | ✅ | ✅ | ❌ |
| Breakpoints | ❌ | ✅ | ✅ | ✅ | ❌ |
| Hot reload | ❌ | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: No hay editor visual, profiler GPU, ni hot reload. geditor es solo un inspector runtime básico.

---

## 10. PLATAFORMAS / PORTABILIDAD

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Windows | ✅ | ✅ | ✅ | ✅ | ✅ |
| Linux | ✅ | ✅ | ✅ | ✅ | ✅ |
| macOS | ❌ | ✅ | ✅ | ✅ | ✅ |
| Android | ❌ | ✅ | ✅ | ✅ | ❌ |
| iOS | ❌ | ✅ | ✅ | ✅ | ❌ |
| Web (WASM) | ❌ | ✅ | ✅ | ✅ | ✅ |
| Consoles | ❌ | ✅ | ✅ | ✅ | ❌ |
| VR / AR | ❌ | ✅ | ✅ | ✅ | ❌ |
| Gamepad support | ❌ | ✅ | ✅ | ✅ | ✅ |
| Touch input | ❌ | ✅ | ✅ | ✅ | ❌ |
| Motion sensors | ❌ | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: Solo Linux/X11. Sin soporte para otras plataformas, gamepad, touch, ni VR.

---

## 11. INPUT

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Keyboard | ✅ ginput | ✅ | ✅ | ✅ | ✅ |
| Mouse | ✅ | ✅ | ✅ | ✅ | ✅ |
| Gamepad | ❌ | ✅ | ✅ | ✅ | ✅ |
| Touch | ❌ | ✅ | ✅ | ✅ | ❌ |
| Motion sensors | ❌ | ✅ | ✅ | ✅ | ❌ |
| Input actions/axes | ✅ | ✅ | ✅ | ✅ | ✅ |
| Input rebinding | ✅ | ✅ | ✅ | ✅ | ❌ |
| Input contexts | ❌ | ✅ | ✅ | ✅ | ❌ |

**Gap crítico**: Solo keyboard/mouse. Sin gamepad, touch, ni input contexts.

---

## 12. UTILIDADES Y INFRAESTRUCTURA

| Fonction | ProtoLab | Unity | Unreal | Godot | LÖVE |
|---|---|---|---|---|---|
| Memory management | ✅ gmem (arena/pool) | ✅ | ✅ | ✅ | ❌ |
| Math library | ✅ gmath | ✅ | ✅ | ✅ | ✅ |
| Event system | ✅ gevent | ✅ | ✅ | ✅ | ✅ |
| Configuration | ✅ gconf | ✅ | ✅ | ✅ | ✅ |
| Save/load | ✅ gsave | ✅ | ✅ | ✅ | ✅ |
| Localization | ✅ gloc | ✅ | ✅ | ✅ | ❌ |
| Logging | ❌ disperso | ✅ | ✅ | ✅ | ✅ |
| Profiling | ✅ telemetry | ✅ | ✅ | ✅ | ❌ |
| Testing framework | ✅ gtest | ✅ | ✅ | ✅ | ❌ |
| Asset pipeline | ✅ gassets | ✅ | ✅ | ✅ | ✅ |
| Packaging | ✅ gpack | ✅ | ✅ | ✅ | ❌ |
| Scripting | ✅ gscript (LuaJIT) | ✅ (C#) | ✅ (Blueprints) | ✅ (GDScript) | ✅ (Lua) |

---

## RESUMEN EJECUTIVO

### Lo que TENEMOS (fortalezas)
- ✅ Loop de juego determinista con fixed timestep
- ✅ ECS sobre flecs (gworld)
- ✅ Física 2D sobre Box2D (gphys)
- ✅ Scripting sobre LuaJIT (gscript)
- ✅ Sistema de partículas (particles)
- ✅ Iluminación 3D básica (rlight)
- ✅ Cámaras 2D/3D (camera)
- ✅ Audio con buses (audio)
- ✅ UI sobre Nuklear (gui)
- ✅ 48 módulos modulares en C99

### Lo que NOS FALTA (gaps críticos)
- ❌ Deferred rendering / HDR / post-processing avanzado
- ❌ Custom shaders / shader graph
- ❌ Physics 3D / character controllers / CCD
- ❌ Prefabs / scene instancing
- ❌ Occlusion culling / LOD automático
- ❌ Animation blend trees / root motion / retargeting
- ❌ HRTF audio / reverb zones / adaptive music
- ❌ Predictive netcode / rollback
- ❌ Editor visual / profiler GPU / hot reload
- ❌ Multiplataforma (solo Linux/X11)
- ❌ Gamepad / touch input
- ❌ Interpolación render entre ticks de física

### Prioridades de desarrollo
1. **Interpolación render** (crítico para feel visual)
2. **Dirty rectangle rendering** (performance)
3. **Batching de draw calls** (performance)
4. **Physics 3D** (funcionalidad core)
5. **Custom shaders** (visual quality)
6. **Editor visual** (productividad)
7. **Multiplataforma** (alcance)
