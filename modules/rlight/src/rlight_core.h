#ifndef RLIGHT_CORE_H
#define RLIGHT_CORE_H

// rlight_core v0.4 — nucleo reciclable del motor de iluminacion retro.
// La luz es un COMPONENTE con estado (tipo, estilo de animacion, fade, dueno)
// que se propaga como un CAMPO de niveles sobre una rejilla del mundo y es
// BLOQUEADO por la geometria (oclusores -> sombras por LOS).
// Compartido por los componentes 2D (rlight2d) y 3D (rlight3d).
// Ver docs/ANALYSIS-RETRO.md y docs/ENGINE.md.

#include "raylib.h"

// FASE 2 (decision sellada): ARREGLO FIJO, sin heap por frame. 64 luces
// (aceptacion del budget: 64 en escena, 8 completas). Subirlo solo cuesta
// memoria estatica: 64 x ~120 B ~ 8 KB. Nunca reservar luces dinamicas.
#ifndef RL_MAX_LIGHTS
#define RL_MAX_LIGHTS 64
#endif
#define RL_GRAD_SIZE 256

// version del motor (imprimida en el titulo de los demos para verificar builds)
#define RLIGHT_VERSION "v0.14.0"

// Tipos de luz
typedef enum { RL_LIGHT_POINT = 0, RL_LIGHT_SPOT = 1, RL_LIGHT_AREA = 2 } RLLightType;

// Light styles de Quake (Carmack 1996): string de niveles 'a'=apagada..
// 'z'=maximo, avanzando a styleFps pasos/segundo. Presets historicos.
#define RL_STYLE_NORMAL        "m"
#define RL_STYLE_FLICKER       "mmnmmommommnonmmonqnmmo"
#define RL_STYLE_SLOW_PULSE    "abcdefgabcdefg"
#define RL_STYLE_GENTLE_PULSE  "jklmnopqrstuvwxyzyxwvutsrqponmlkjihg"
#define RL_STYLE_CANDLE        "mmmmmaaaaammmmmaaaaaabcdefgabcdefg"
#define RL_STYLE_FAST_STROBE   "mamamamamama"
#define RL_STYLE_SLOW_STROBE   "aaaaaaaazzzzzzzz"
#define RL_STYLE_FLICKER2      "nmonqnmomnmomomno"
#define RL_STYLE_FLUORESCENT   "mmamammmmammamamaaamammma"

// Luz compartida:
//   - 2D: x,y en pixeles de pantalla (z sin uso), radius en pixeles.
//   - 3D: x,z en unidades de mundo sobre el plano del suelo, y = altura,
//     radius en unidades de mundo.
typedef struct {
    bool active;
    float x, y, z;
    // FASE 3 — luz de AREA: extremo B del segmento emisor (x,y,z es el A).
    // El splat propaga desde el segmento entero (distancia celda->segmento),
    // NO como N luces. En tipo POINT/SPOT se ignora.
    float ex, ey, ez;
    float radius;
    Color color;
    float intensity;      // 0..1 (base; RLC_Effective aplica estilo/fade)
    // parpadeo analogico (se ignora si hay style)
    float flicker;
    float flickerSpeed;
    float seed;
    // light style de Quake (gana al flicker analogico)
    const char *style;
    float styleFps;
    // animacion de intensidad (subir/bajar, fade-in/out)
    bool fading;
    float fadeFrom, fadeTo, fadeT, fadeDur;
    // forma
    RLLightType type;
    float dirx, diry;     // direccion del spot (normalizada; en 3D, en XZ)
    float aperture;       // medio-angulo del cono en radianes
    // emisor al que pertenece (metadata del juego; el demo mueve emisor+luz)
    int owner;
    // esta luz es bloqueada por los oclusores (sombras)? defecto: si
    bool blocked;
    // radio del EMISOR en unidades de mundo: los rayos propios no mueren
    // dentro de el (un brasero no se hace sombra a si mismo). 0 = off
    float selfR;
    // anclaje: si anchor != NULL, la luz se recoloca cada frame en
    // *anchor + anchorOfs (la luz SIGUE a cualquier cuerpo del juego,
    // solo se pasa la direccion de su posicion). El motor la aplica
    // 1 vez por frame antes de propagarla; nunca escribe en *anchor.
    const Vector3 *anchor;
    Vector3 anchorOfs;
    // luz estatica: se hornea una vez (RL3D_BakeStatics en 3D) y su coste
    // por frame es CERO (no entra en el bucle de propagacion dinamica)
    bool isStatic;
} RLLight;

// Factor de parpadeo analogico (1 = sin cambio)
float RLC_Flicker(const RLLight *l, float time);
// Nivel de un light style de Quake en el instante time (0..1)
float RLC_StyleLevel(const char *style, float time, float fps);
// Intensidad efectiva: base (o fade en curso) x estilo/flicker, 0..1
float RLC_Effective(const RLLight *l, float time);
// Avanza el reloj de fade de la luz (llamar 1 vez por frame)
void  RLC_LightTick(RLLight *l, float dt);
// Lanza un fade de la intensidad actual hacia target en dur segundos
void  RLC_Fade(RLLight *l, float target, float dur, float time);

// FASE 4 — LOS horneado por luz (principio 2: lo estatico se paga UNA vez).
// La visibilidad de una luz depende SOLO de su origen, su tipo/spot y los
// oclusores: luz de posicion fija (o radio que solo encoge por flicker,
// porque el rayo radial a una celda no depende del largo) = visibilidad
// CONSTANTE. Un plano visB por luz, clave = origen+tipo+estampa de
// oclusores; el splat copia su bbox (memcpy) en vez de raycastear.
typedef struct {
    int valid, stamp;
    float cx, cy, ex, ey, rmax; // rmax: radio al que se horneo (>= cualquier rc)
    int type, area;
    float dirx, diry, cosAp;
    unsigned char *plane; // w*h (reservado UNA vez al primer uso)
} RLCVisCache;

// Rejilla de luz acumulada con estela y mapa de oclusion.
typedef struct {
    int w, h;
    unsigned char *level; // nivel de luz 0..255 por celda
    unsigned char *cr, *cg, *cb; // color acumulado (capa aditiva 3D)
    unsigned char *occ;   // 0 = pasa la luz; >0 = bloquea (sombras)
    unsigned char *vis;   // buffer de visibilidad del splat (interno)
    unsigned char *visB;  // visibilidad con penumbra 3x3 (interno)
    unsigned char *occBlk; // FASE 4: cuenta de oclusores por bloque 16x16
    int blkW, blkH;       // dimension del mapa de bloques (culling de LOS)
    int hasOcc;           // hay oclusores?
    int occStamp;         // FASE 4: cambia al tocar oclusores (invalida cache)
    int decay;            // 0..256 por frame; 0 = sin estela
    RLCVisCache *vcache;  // FASE 4: LOS horneado por luz (RL_MAX_LIGHTS)
} RLGrid;

void RLC_InitGrid(RLGrid *g, int w, int h);
void RLC_FreeGrid(RLGrid *g);

// Llamar una vez por frame ANTES de splattear: aplica la estela (decae lo del
// frame anterior) o limpia si decay = 0.
void RLC_Frame(RLGrid *g);

// Oclusion (sombras). Marcar celdas bloqueadas antes de splattear.
void RLC_SetOcc(RLGrid *g, int cx, int cy, int value);
void RLC_ClearOcc(RLGrid *g);

// Parametros de splat (coordenadas de CELDA)
typedef struct {
    float cx, cy;         // centro en celdas
    float r;              // radio en celdas
    float dy;             // altura extra en celdas (3D); 0 en 2D
    RLLightType type;
    float dirx, diry;     // direccion normalizada del spot
    float cosAp;          // cos(medio-angulo) del spot
    Color color;
    float intensity;      // INTENSIDAD EFECTIVA (RLC_Effective)
    int ignoreOcc;        // 1 = la luz atraviesa oclusores (SetBlocked(false))
    float selfR;          // radio del emisor en CELDAS (rayos propios pasan)
    const unsigned char *shadowF; // OPCIONAL: factor de sombra POR CELDA de
                          // ESTA luz (255 = sin sombra). Por-luz: una sombra
                          // solo apaga a SU luz y las demas siguen pintando
                          // -> sombras de colores emergen solas
    // FASE 2 — recorte de sala (culling de propagacion): si clip = 1, el
    // splat solo toca [rx0,rx1) x [ry0,ry1) en CELDAS (la luz muere en el
    // borde de su sala; fuera no gasta ni un splat). 0 = sin recorte.
    int clip;
    int rx0, ry0, rx1, ry1;
    // FASE 3 — luz de AREA: si area = 1, el origen de propagacion es el
    // SEGMENTO (cx,cy)-(ex,ey) en celdas (ex/ey = extremo B). La caida usa
    // la distancia celda->segmento: la forma del emisor emerge (banda, no
    // circulo) con coste de UN splat. dy sigue siendo la altura comun.
    int area;
    float ex, ey;
    // FASE 4 — cache de visibilidad: indice de la luz (0..RL_MAX_LIGHTS-1)
    // para hornear su LOS (principio 2: luz de posicion fija bajo oclusores
    // fijos = visibilidad estatica, coste 0 por frame). -1 = sin cache.
    int lid;
    // radio de HORNEADO en celdas (0 = hornear solo al radio pedido): el
    // raycast va hasta aqui y el cache sirve para cualquier rc <= rBake
    float rBake;
} RLC_SplatInfo;

// Estampa una luz en la rejilla respetando oclusores (sombras por raycast
// con dilatacion de 1 celda) y, si es spot, el cono.
void RLC_Splat(RLGrid *g, const RLC_SplatInfo *si);

// Cuantiza los niveles en 'levels' escalones (0 = suave). Look retro.
void RLC_Quantize(RLGrid *g, int levels);
void RLC_QuantizeRect(RLGrid *g, int levels, int x0, int y0, int x1, int y1);

// Empaquetados a buffer RGBA (w*h*4, lo reserva el componente):
//   Veil: velo de oscuridad para blending alpha (rgb = ambiente,
//         a = oscuridad restante).
//   Glow: charco de luz para blending aditivo (rgb = color acumulado*gain,
//         a = nivel). gain > 1 para que el charco atraviese el velo.
void RLC_PackVeil(RLGrid *g, Color ambient, unsigned char *rgba);
void RLC_PackGlow(RLGrid *g, unsigned char *rgba, float gain);
void RLC_PackGlowRect(RLGrid *g, unsigned char *rgba, float gain,
                      int x0, int y0, int x1, int y1);

// Degradado radial 256x256 para el brillo aditivo (generar UNA vez).
Texture2D RLC_GenGradient(int quality);

#endif // RLIGHT_CORE_H
