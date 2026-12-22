// ghost.c — Particulas debe compilar fuera con -DRLPT_DISABLED.
#include "../../modules/particles/src/rlpt.h"

int main(void)
{
#ifdef RLPT_DISABLED
    return 0;
#else
    return 1;
#endif
}
