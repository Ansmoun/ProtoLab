// ghost.c — Camara debe compilar fuera con -DRLC_DISABLED: binario vacio, sin simbolos.
#include "../../modulos/camera/src/rlc.h"

int main(void)
{
#ifdef RLC_DISABLED
    return 0;
#else
    return 1;
#endif
}
