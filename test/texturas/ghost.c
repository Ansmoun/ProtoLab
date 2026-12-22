/* ghost.c — Texturas (5) debe compilar fuera con -DRLTX_DISABLED. */
#include "../../modules/texturas/src/rltx.h"

int main(void)
{
#ifdef RLTX_DISABLED
    return 0;
#else
    return 1;
#endif
}
