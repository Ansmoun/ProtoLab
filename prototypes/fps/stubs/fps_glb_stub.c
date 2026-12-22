/* fps_glb_stub.c — STUB: espera gassets-GLB */
#include "fps_glb_stub.h"

Model fps_stub_load_glb(const char *path) {
    if (!FileExists(path)) {
        Model empty = { 0 };
        return empty;
    }
    return LoadModel(path);
}
