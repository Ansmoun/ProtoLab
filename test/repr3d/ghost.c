/* ghost.c — Representacion 3D (7) debe compilar fuera con -DRLR3_DISABLED. */
#include "../../modules/representa3d/src/rlr3.h"

int main(void)
{
#ifdef RLR3_DISABLED
    return 0;
#else
    return 1;
#endif
}
