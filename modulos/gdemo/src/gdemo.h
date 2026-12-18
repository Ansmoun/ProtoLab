/* gdemo — framework de escenas (F2 #10, catálogo §6.10).
 * Escenas compuestas headless: registrar (estado + iniciar + avanzar +
 * huella) y correr con auto (todo) o shot (N frames). Perfil opcional
 * por zonas de gprofile (reloj inyectable del host). Reporte textual
 * determinista como evidencia unificada. Sin raylib, sin malloc.
 */
#ifndef GDEMO_H
#define GDEMO_H

#include <stddef.h>
#include <stdint.h>

#define GDM_MAX_ESCENAS 16
#define GDM_NOMBRE_MAX   24

typedef struct {
    const char* nombre;
    uint32_t    frames;
    void     (*iniciar)(void* ud);
    void     (*avanzar)(uint32_t frame, void* ud);
    uint32_t (*huella)(void* ud);
    void*       ud;
} GDM_Escena;

typedef enum {
    GDM_OK = 0,
    GDM_ERR_ARGS,
    GDM_ERR_LLENO,
    GDM_ERR_ESTADO
} GDM_Result;

void GDM_Init(void);
void GDM_Shutdown(void);

void GDM_Perfil(int activar);   /* default 0; usa el reloj de gprofile */

GDM_Result GDM_Registrar(const GDM_Escena* e);
uint32_t   GDM_Count(void);

GDM_Result GDM_Auto(char* buf, size_t cap, size_t* usados);
GDM_Result GDM_Shot(const char* nombre, uint32_t n,
                    char* buf, size_t cap, size_t* usados);

const char* GDM_ResultStr(GDM_Result r);

#endif /* GDEMO_H */
