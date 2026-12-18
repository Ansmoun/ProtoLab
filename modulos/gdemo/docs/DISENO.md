# gdemo — DISEÑO (unidad F2 #10, catálogo §6.10)

## Alcance

Framework de escenas de prueba compuestas: el host registra escenas
(estado + iniciar + avanzar + huella) y gdemo las corre headless con dos
modos: **auto** (todas las escenas, sus frames completos) y **shot** (N
frames de una escena + huella). Cada frame puede envolverse en zonas de
gprofile (perfil headless, reloj inyectable del host). El reporte es
texto determinista (evidencia unificada: huella por escena comparable
entre corridas y entre IAs). Núcleo C99 SIN raylib; DEPENDE de gprofile
para el perfil (opcional, activable); pools fijos, cero malloc, sin reloj
ni azar propios.

## API (gdemo.h)

```c
#define GDM_MAX_ESCENAS 16
#define GDM_NOMBRE_MAX   24

typedef struct {
    const char* nombre;                        /* única en el registro */
    uint32_t    frames;                        /* frames de la escena */
    void     (*iniciar)(void* ud);             /* estado inicial (obligatorio) */
    void     (*avanzar)(uint32_t frame, void* ud);  /* 1 frame (obligatorio) */
    uint32_t (*huella)(void* ud);              /* hash del estado (obligatorio) */
    void*       ud;                            /* dato del host */
} GDM_Escena;

typedef enum {
    GDM_OK = 0,
    GDM_ERR_ARGS,
    GDM_ERR_LLENO,
    GDM_ERR_ESTADO          /* nombre desconocido o callback faltante */
} GDM_Result;

void GDM_Init(void);
void GDM_Shutdown(void);

void GDM_Perfil(int activar);                 /* default 0; requiere reloj
                                                 de gprofile puesto por el host */

GDM_Result GDM_Registrar(const GDM_Escena* e);
uint32_t   GDM_Count(void);

/* --auto: corre TODAS las escenas (frames completos); reporte textual */
GDM_Result GDM_Auto(char* buf, size_t cap, size_t* usados);

/* --shot: corre N frames (N <= frames) de la escena; reporte textual */
GDM_Result GDM_Shot(const char* nombre, uint32_t n,
                    char* buf, size_t cap, size_t* usados);

const char* GDM_ResultStr(GDM_Result r);
```

## Formato del reporte (determinista, golden)

```
DEMO auto: <n> escenas
<nombre> frames=<f> huella=%08x
...
```

```
DEMO shot <nombre> frames=<n> huella=%08x
```

## Semántica exacta

- **Ciclo de escena (I1)**: por escena: iniciar() una vez, avanzar(f, ud)
  para f = 0..frames-1 (auto) o 0..n-1 (shot). Shot con n = 0 = solo
  iniciar + huella del estado inicial. Shot con n > frames = ESTADO
  (honesto: no se inventan frames).
- **Huella (I2)**: huella() se llama al final (con el estado del host);
  es el comparador de evidencia: dos corridas de la misma escena con el
  mismo n DEBEN dar la misma huella (H2: estado inicial + avances =
  sesión bit-exacto). gdemo NO define el hash: la escena sí.
- **Determinismo (I3)**: gdemo no introduce reloj, azar ni iteración
  alterable: la misma sesión de registro + corrida produce el mismo
  reporte byte a byte (golden sin timings).
- **Perfil (I4)**: si GDM_Perfil(1), cada frame corre dentro de
  GPA_ZonaBegin(nombre de la escena)/End (hits = frames corridos) y la
  sesión dentro de GPA_ZonaBegin("demo")/End; la consulta del perfil es
  del host tras la corrida (GPA_FrameEnd). Si el host no puso reloj, las
  zonas devuelven RELOJ y gdemo NO falla la corrida: desactiva el perfil
  de facto (el reporte es idéntico) — honesto y verificado.
- **Registro (I5)**: nombre duplicado = LLENO; 17ª escena = LLENO;
  callbacks NULL o nombre vacío = ARGS; nombre desconocido en Shot =
  ESTADO. El registro NO se puede des-registrar (Shutdown reinicia).
- **Args honestos (I6)**: buf NULL o cap 0 = ARGS; usados puede ser NULL.
- **Cap del buffer (I7)**: si el reporte no cabe, se trunca honesto y
  usados indica lo escrito (el host puede redimensionar y re-correr).

## Invariantes verificadas (oráculo)

- Auto = suma de escenas; cada huella estable entre 2 corridas (I2).
- Shot parcial: huella(n) == huella de una corrida auto truncada a n
  (el host verifica con su estado; el oráculo lo hace con escenas de la
  casa del test).
- Perfil: con reloj falso, hits de la zona de cada escena = frames
  corridos; sin reloj, la corrida sigue OK (I4).
- Techos: duplicado, 17ª, n > frames, callbacks NULL.
- Fuzz 20k modelo espejo (escenas LCG deterministas: huella espejo ==
  huella del módulo, reportes idénticos).
- Presupuestos GT_Budget: Auto de 3 escenas × 1000 frames simples
  ≤ 1.00 ms; Shot 100 frames ≤ 0.10 ms. Holgura ASan ×10; solo reporte
  bajo sanitizadores si la varianza lo pide (precedente gsprite/gmesh).

## Fuera de alcance (descartes)

Replay a disco, parser de argv, render, azar sin sembra, timings en el
reporte (ver REFERENCIAS).
