/* fps_glb_stub.c — STUB: espera gassets-GLB */
#include "fps_glb_stub.h"

Model fps_stub_cargar_glb(const char *ruta) {
    if (!FileExists(ruta)) {
        Model vacio = { 0 };
        return vacio;
    }
    return LoadModel(ruta);
}
