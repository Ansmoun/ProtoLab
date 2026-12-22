/* ghost.c — gsprite (R1) debe compilar fuera con -DGSB_DISABLED. */
#include "../../modules/gsprite/src/gsb.h"

int main(void)
{
#ifdef GSB_DISABLED
    return 0;
#else
    return 1;
#endif
}
