/* ghost.c — Deformacion (19) debe compilar fuera con -DRLDF_DISABLED. */
#include "../../modules/deform/src/rldf.h"

int main(void)
{
#ifdef RLDF_DISABLED
    return 0;
#else
    return 1;
#endif
}
