/* ghost.c — compile-out: el módulo entero desaparece con -DGM_DISABLED. */
#include "../../modules/gmath/src/gmath.h"

int main(void) {
#ifdef GM_DISABLED
    return 0;
#else
    return 1;
#endif
}
