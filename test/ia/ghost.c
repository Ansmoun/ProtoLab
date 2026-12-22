/* ghost.c — IA (11) debe compilar fuera con -DRLIA_DISABLED. */
#include "../../modulos/ia/src/rlia.h"

int main(void)
{
#ifdef RLIA_DISABLED
    return 0;
#else
    return 1;
#endif
}
