/* ghost.c — Texturas (5) debe compilar fuera con -DRL_TEX_DISABLED. */
#include "../../modules/textures/src/rl_tex.h"

int main(void)
{
#ifdef RL_TEX_DISABLED
    return 0;
#else
    return 1;
#endif
}
