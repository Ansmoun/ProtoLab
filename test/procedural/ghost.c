/* ghost.c — Generacion Procedural (9) debe compilar fuera con -DRLPG_DISABLED. */
#include "../../modulos/procedural/src/rlpg.h"

int main(void)
{
#ifdef RLPG_DISABLED
    return 0;
#else
    return 1;
#endif
}
