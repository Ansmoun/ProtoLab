#ifndef RLIGHT3D_H
#define RLIGHT3D_H

// rlight3d v0.4 — componente de iluminacion retro 3D sobre rlight_core.
// Tecnica Diablo 1 (2.5D): luces componentes (punto/spot en XZ, estilo Quake,
// fade) que se propagan como charcos sobre el plano del suelo y son
// BLOQUEADAS por columnas (sombras reales en el suelo), + billboards
// aditivos en la posicion de cada luz (presencia/emisores) + velo uniforme.
//
// Uso dentro del frame:
//   BeginMode3D(cam);
//       ...dibuja tu escena (suelo, columnas, emisores)...
//       RL3D_ApplyFloor();            // charcos aditivos con sombras y estela
//       RL3D_ApplyGlows(cam);         // billboards aditivos (presencia/emisor)
//   EndMode3D();
//   RL3D_ApplyVeil();                 // velo de oscuridad en pantalla
//
// Ver docs/ENGINE.md y docs/ANALYSIS-RETRO.md.

#include "rlight_core.h"

#ifndef RL3D_GLOW
#define RL3D_GLOW 0.35f // fuerza del billboard aditivo (0 = sin billboards)
#endif

#ifndef RL3D_GLOW_RADIUS
#define RL3D_GLOW_RADIUS 1.4f // radio en unidades mundo del halo de presencia
#endif

#ifndef RL3D_POOL_GAIN
#define RL3D_POOL_GAIN 3.0f // ganancia del charco de luz (atraviesa el velo)
#endif

#ifndef RL3D_VLIGHT_GAIN
#define RL3D_VLIGHT_GAIN 3.0f // ganancia del vertex light (igualar al charco):
#endif                        // albedo x luz oscurece; sin esto los muros
                              // vertex-lit se ven mas tenues que el suelo

#ifndef RL3D_WALL_EPS
#define RL3D_WALL_EPS 0.25f // despegue del quad de luz del muro (depth test):
#endif                      // subelo si la geometria de tus muros es gruesa
                            // o si tu GPU rasteriza el quad DETRAS del muro

#ifndef RL3D_PENUMBRA_MAX
#define RL3D_PENUMBRA_MAX 6.0f // penumbra maxima de la sombra variable (FASE 4),
#endif                         // en celulas: luz rasante al oclusor difumina
                               // hasta aqui, nunca mas (sombra que no muere)

#ifndef RL3D_VEIL
#define RL3D_VEIL 0.5f // fraccion de 'ambient' que oscurece la pantalla
#endif

// Rectangulo de mundo cubierto por la rejilla del suelo (y = 0).
void RL3D_Init(float minX, float minZ, float maxX, float maxZ, int cells, Color ambient);
void RL3D_Shutdown(void);

void RL3D_SetAmbient(Color c);
void RL3D_SetQuality(int levels);      // 0 = suave; n = n escalones retro
void RL3D_SetSmooth(bool on);          // lightmap bilinear (defecto) o bloques retro
void RL3D_SetVeil(float frac);         // fraccion de oscuridad del velo (defecto 0.5)
void RL3D_SetTrail(float persistence); // 0 = sin estela (defecto); 0.9 = larga

int  RL3D_AddLight(Vector3 pos, float radius, Color color, float intensity);
int  RL3D_AddTorch(Vector3 pos, float radius, Color color, float intensity, float flicker);
// FASE 3 — luz de AREA: el segmento a-b emite luz (neon de techo, tira LED,
// lava). Un solo splat de origen extendido (cuesta como UNA luz, no como N)
// y ocupa 1 slot del budget. Sin sombras de suelo por ahora (fase 4).
int  RL3D_AddAreaLight(Vector3 a, Vector3 b, float radius, Color color,
                       float intensity, float flicker);
void RL3D_RemoveLight(int id);
void RL3D_ClearLights(void);
RLLight *RL3D_Get(int id);

// componentes de la luz
void RL3D_Move(int id, Vector3 pos);
void RL3D_Fade(int id, float target, float dur);
void RL3D_PlayStyle(int id, const char *style, float fps);
void RL3D_SetSpot(int id, Vector3 dir, float apertureRad); // dir en XZ
void RL3D_SetPoint(int id);
void RL3D_SetOwner(int id, int owner);
void RL3D_SetBlocked(int id, bool blocked);

// ---- FASE 2: presupuesto de luces y culling (el frame escalable) -----------
//
// Coste por llamada: TODAS O(1) u O(RL_MAX_LIGHTS) UNA vez por frame, sin
// mallocs (arreglos fijos, insertion sort de <=64 elementos).

// Presupuesto de luces (LOD, estilo Quake 3): las nFull luces mas CERCANAS al
// receptor se propagan COMPLETAS; las siguientes nMid con el radio recortado
// a la potencia de 2 inmediatamente inferior (en celdas de rejilla: el splat
// es barato); las restantes NO propagan (quedan en su glow de presencia, que
// ApplyGlows dibuja igual). Defecto: nFull = RL_MAX_LIGHTS, nMid = 0 (todo
// completo, comportamiento v0.7). El orden se recalcula 1 vez por frame.
void RL3D_SetLightBudget(int nFull, int nMid);

// Punto de referencia del LOD (defecto: la camara de RL3D_ApplyShadows; sin
// ella, el centro de la rejilla). Un juego top-down puede pasar al jugador.
void RL3D_SetReceiver(Vector3 pos);

// Culling de propagacion por sala: fija la sala activa; cada luz dinamica
// muere en el borde de su sala y no gasta ni un splat fuera (recorte O(1)
// por luz, comparacion de coordenadas). Coordenadas de MUNDO. Lo horneado
// (estaticas) es global: el recorte gobierna la PROPAGACION dinamica.
// RL3D_ClearRoom() la quita. Salas NO apilan: cada llamada sustituye.
void RL3D_Room(float minX, float minZ, float maxX, float maxZ);
void RL3D_ClearRoom(void);

// Telemetria del ULTIMO frame (para el panel F1 y para las pruebas de
// aceptacion). splatCells = celdas del bbox del splat ya recortado por sala.
typedef struct {
    int full, mid, glow;    // luces dinamicas por nivel de LOD
    int skippedRoom;        // luces cuyo bbox cae entero fuera de la sala
    int splatCells;         // celdas recorridas por splat (bbox acotado)
    float baseMs;           // RLC_Frame + fusion de horneadas (fijo en celdas)
    float splatMs;          // splat del suelo
    float shadowMs;         // raster de sombras proyectadas (suelo)
    float packMs;           // cuantizar + empaquetar + bloom
    float uploadMs;         // subidas GPU del lightmap del suelo
    float wallMs;           // TODO el CPU de las paredes (splat+sombra+pack+subida)
    float glowMs;           // billboards de presencia
    float vertexMs;         // vertex light (acumulado de TODAS las llamadas)
} RL3DFrameStats;

void RL3D_GetFrameStats(RL3DFrameStats *out);

// Hook SOLO de verificacion (capturas de oro): fija el reloj del motor (t < 0
// vuelve al reloj real). NUNCA usar en el juego: congela estilos, fades y
// flicker al instante dado.
void RL3D_SetFixedTime(float t);

// anclaje: la luz SIGUE a cualquier cuerpo (solo le pasas la direccion de
// su posicion; cada frame el motor la recoloca en *tracked + offset).
// RL3D_Detach la deja libre en su ultima posicion.
void RL3D_Attach(int id, const Vector3 *tracked, Vector3 offset);
void RL3D_Detach(int id);

// luces estaticas: se hornean UNA vez en el charco base (coste por frame
// CERO: no entran en el bucle dinamico). Marca las luces con
// RL3D_SetStatic antes de hornear; usa RL_STYLE_NORMAL en ellas (el
// parpadeo dinamico no aplica a lo horneado). Re-hornear tras cambiarlas.
void RL3D_SetStatic(int id, bool on);
void RL3D_BakeStatics(void);

// FASE 5.3: re-bake incremental. El aporte de cada estatica vive en SU
// plano (reservado UNA vez en SetStatic) y la fusion es la SUMA de planos =
// identica al bake completo (pixel-identico). Mover o cambiar una estatica
// re-hornea SOLO su trozo: RL3D_Move(id) + RL3D_RebakeStatic(id) — el coste
// de edicion se paga por luz tocada, no por mapa (load-time). Re-aplica
// GI/AO si ya estaban horneadas.
void RL3D_RebakeStatic(int id);

// FASE 4: AO horneada (coste CERO por frame). Sombras de contacto de las
// esquinas interiores: se calcula UNA vez en load-time contra la geometria
// estatica (muros de AddWall + columnas de CarveColumn) y se multiplica en
// la base horneada (stLevel/stR/stG/stB) — el frame no sabe que existe.
// Llamar DESPUES de BakeStatics. strength 0..1 (0.7 razonable). Limite
// honesto: solo oscurece la LUZ HORNEADA; las dinamicas no la ven (la AO
// de Doom tambien vivia en el lightmap estatico).
void RL3D_BakeAO(float strength);

// FASE 5: GI horneada de 1 rebote (coste CERO por frame). Cada celda de la
// base horneada re-emite una fraccion de SU luz a las vecinas (radiosity de
// manual, Quake) REUSANDO el splat con LOS: el rebote tambien respeta
// oclusores y transporta COLOR (color bleeding: la zona teñida de rojo
// rebota rojo). Llamar DESPUES de BakeStatics (y antes de BakeAO). strength
// 0..1 (0.35 razonable). Limite honesto: solo suelo horneado; las dinamicas
// no rebotan.
void RL3D_BakeGI(float strength);

// SOLO verificacion (tests): nivel estatico horneado de una celda (0..255).
unsigned char RL3D_DebugStaticCell(int gx, int gz);

// FASE 6: lectura O(1) del campo ya cuantizado (0..255) del ULTIMO frame —
// la API expone el resultado baratisimo que la rejilla ya calcula: gameplay
// (sigilo, mecanicas de luz, IA que ve la luz) sin tocar el render.
unsigned char RL3D_Sample(float x, float z);           // nivel del suelo
void RL3D_SampleColor(float x, float z, Color *out);   // tinte del campo

// oclusores: huella XZ de un obstaculo (columna, muro) que proyecta sombra
void RL3D_CarveColumn(float x, float z, float w, float d);
void RL3D_ClearOccluders(void);

// Sombras proyectadas planares (Blinn 1988, tecnica 6a generacion): cada
// shape se proyecta desde CADA luz activa al suelo y se dibuja como decal
// oscuro con la GPU -> sombra con la forma real del objeto (la esfera
// proyecta una elipse), nitida a resolucion de pantalla.
#define RL3D_MAX_SHADOWS 32
#define RL3D_MAX_SHADOW_PTS 16
void RL3D_ClearShadows(void);
void RL3D_AddShadowBox(Vector3 center, Vector3 half);
void RL3D_AddShadowSphere(Vector3 center, float radius);
// cuerpo generico: le pasas los puntos que definen su volumen (esquinas de
// cajas, cascaron de un modelo...) y se proyectan como poligono por luz.
// Copia los puntos; puedes reutilizar/liberar el arreglo tras llamar.
void RL3D_AddShadowPoints(const Vector3 *pts, int n);
// modelo de raylib: AABB del mesh (vertices x model.transform) + posicion
// -> caja proyectora en 1 call (torres, pilares, props importados)
void RL3D_AddShadowModel(Model model, Vector3 pos);

#ifndef RL3D_BLOOM_THRESHOLD
#define RL3D_BLOOM_THRESHOLD 120 // nivel del charco a partir del cual hay bloom
#endif
#ifndef RL3D_BLOOM_RADIUS
#define RL3D_BLOOM_RADIUS 2 // radio del box blur separable (en celdas)
#endif

void RL3D_ApplyFloor(void);        // dentro de BeginMode3D, tras la escena
void RL3D_ApplyShadows(Camera cam); // tick de luces del frame; llamar ANTES de
                                    // ApplyFloor (las sombras se hornean por
                                    // luz dentro de ApplyFloor/ApplyWalls)
void RL3D_ApplyGlows(Camera cam);  // dentro de BeginMode3D, tras ApplyFloor
void RL3D_ApplyVeil(void);         // fuera de BeginMode3D (pantalla)

// paredes: segmentos verticales que RECIBEN luz (charco sobre la pared,
// igual tecnologia que el suelo) y proyectan/RECIBEN sombras de los
// shapes. La normal queda a la IZQUIERDA del segmento A->B visto desde
// arriba (n = (-dz, 0, dx)); solo ese lado se ilumina: pasa A y B en el
// orden que deje la normal mirando al interior de tu sala.
//   a,b = extremos de la base (y=0), h = altura.
#define RL3D_MAX_WALLS 8
void RL3D_AddWall(Vector3 a, Vector3 b, float h);
void RL3D_ClearWalls(void);
// dentro de BeginMode3D, en el orden: ApplyShadows -> ApplyFloor ->
// RL3D_ApplyWalls (cada pared: sombras proyectadas + charco + quad).
// Requiere que ApplyShadows o ApplyFloor se hayan llamado antes este frame.
void RL3D_ApplyWalls(void);
// plan B de profundidad del quad de pared (defecto: activado). Si tu GPU
// rasteriza el quad DETRAS de la geometria del muro (depth estricto o
// geometria mas gruesa que RL3D_WALL_EPS), apagalo: el quad se dibuja sin
// depth test (artefacto: la luz del muro puede pintar sobre oclusores
// cercanos al muro).
void RL3D_SetWallDepthTest(bool on);

// iluminacion por VERTICE (PS2/GCN): CUALQUIER mesh recibe las luces activas
// sin declarar planos receptores (receptor agnostico a la geometria). Por
// cada vertice suma las luces en rango (falloff lineal x eff, anclaje
// aplicado, colores emergen) y lo escribe en mesh->colors (los reserva y
// re-sube el mesh la primera vez; UpdateMeshBuffer del VBO de color por
// frame). Llamar por frame antes de dibujar el mesh, con SU transform
// (meshes compartidos: light+dibujar por instancia). La respuesta es la de
// la GEOMETRIA: sin sombras ni oclusores (el vertex lighting retro no los
// tenia; el sombreado fino vive en ApplyFloor/ApplyWalls). Coste:
// nVertices x nLuces, trivial en meshes low-poly.
void RL3D_VertexLight(Mesh *mesh, Matrix transform);

// FASE 4: oclusion en el vertex light — muestrea el segmento luz->vertice
// contra los oclusores XZ ya existentes (RL3D_CarveColumn; los mismos del
// LOS del campo): 3 muestras con early-out al primer bloqueo. OFF por
// defecto (comportamiento retro intacto); con ON, meshes sin oclusores
// cercanos pagan ~cero (3 lecturas de celdas). Limite honesto: los
// oclusores son huellas XZ sin altura (retro): un vertice por ENCIMA del
// oclusor tambien se bloquea.
void RL3D_SetVertexOcclusion(bool on);

// SOLO verificacion (tests de sombras): shadowF crudo de una celda del
// suelo (255 = sin sombra). No usar en juego.
unsigned char RL3D_DebugShadowCell(int gx, int gz);

#endif // RLIGHT3D_H
