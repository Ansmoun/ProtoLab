/* ghost.c — IA (11) debe compilar fuera con -DRL_AI_DISABLED. */
#include "../../modules/ai/src/rl_ai.h"

int main(void)
{
#ifdef RL_AI_DISABLED
    return 0;
#else
    return 1;
#endif
}
