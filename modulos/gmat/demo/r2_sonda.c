/* r2_sonda.c — criterio R2 del MANIFIESTO-PARIDAD: 3 materiales
 * (opaco / alfa / aditivo) en 1 frame SIN sorting manual. Solo la API
 * pública headless de gmat: el host somete en orden DESORDENADO y la
 * cola ordena (opacos front-to-back por clase+profundidad, alpha
 * back-to-front); el orden de emisión se verifica índice a índice.
 * Determinista: sin rand, sin reloj. */
#include "../src/gmat.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static GMatSystem s;
    static GMatDef mats[8];
    static char names[8 * 32];
    static uint64_t keys[64], tmpk[64];
    static uint16_t idxs[64], tmpi[64];

    if (GMAT_Init(&s, mats, 8, names, sizeof(names)) != GMAT_OK)
        return 2;
    if (GMAT_QueueInit(&s, keys, idxs, tmpk, tmpi, 64) != GMAT_OK)
        return 2;

    GMatDef opaco = { "muro_opaco", GMAT_CL_OPAQUE, 0,
                      { false, true, true, 0.0f }, 1 };
    GMatDef alfa = { "cristal_alfa", GMAT_CL_ALPHA, 0,
                     { true, false, false, 0.0f }, 2 };
    GMatDef aditivo = { "fuego_aditivo", GMAT_CL_FX, 0,
                        { true, false, false, 0.0f }, 3 };
    int id_opaco = -1, id_alfa = -1, id_adit = -1;
    if (GMAT_Register(&s, &opaco, &id_opaco) != GMAT_OK ||
        GMAT_Register(&s, &alfa, &id_alfa) != GMAT_OK ||
        GMAT_Register(&s, &aditivo, &id_adit) != GMAT_OK) {
        printf("FALLO registro\n");
        return 2;
    }
    printf("registrados: opaco=%d alfa=%d aditivo=%d\n", id_opaco, id_alfa,
           id_adit);

    /* 1 frame: el host somete DESORDENADO (alfa lejos/cerca intercaladas
     * con opacos y el aditivo al final); NINGÚN sort manual del host. */
    GMAT_Submit(&s, id_alfa, 0.9f, GMAT_SORT_DEPTH, 0);   /* alpha lejos  */
    GMAT_Submit(&s, id_opaco, 0.3f, GMAT_SORT_SEQ, 1);
    GMAT_Submit(&s, id_adit, 0.5f, GMAT_SORT_DEPTH, 2);
    GMAT_Submit(&s, id_opaco, 0.1f, GMAT_SORT_SEQ, 3);
    GMAT_Submit(&s, id_alfa, 0.2f, GMAT_SORT_DEPTH, 4);   /* alpha cerca  */
    GMAT_Submit(&s, id_opaco, 0.7f, GMAT_SORT_SEQ, 5);

    GMAT_Sort(&s);
    int n = GMAT_QueueCount(&s);
    printf("cola ordenada (%d draws):\n", n);
    int prev_class = -1;
    int fails = 0;
    int alfa_vistos = 0, adit_vistos = 0, opaco_vistos = 0;
    float alfa_prev = 2.0f;
    for (int i = 0; i < n; i++) {
        int id = GMAT_QueueMat(&s, i);
        uint64_t k = GMAT_QueueKey(&s, i);
        const GMatDef* d = GMAT_Get(&s, id);
        int clase = (int)(k >> 56);
        printf("  [%d] clase=%d %s key=%016llx\n", i, clase, d->name,
               (unsigned long long)k);
        if (clase < prev_class) {
            printf("FALLO: clase %d tras %d (orden de clases roto)\n", clase,
                   prev_class);
            fails++;
        }
        prev_class = clase;
        if (id == id_opaco)
            opaco_vistos++;
        if (id == id_alfa) {
            alfa_vistos++;
            /* en ALPHA la key guarda la profundidad INVERTIDA (lejos
             * primero): key ascendente = back-to-front */
            float guardada = (float)((k >> 32) & 0xFFFFFF) / 16777215.0f;
            if (alfa_prev <= 1.5f && guardada < alfa_prev - 0.01f) {
                printf("FALLO: alpha no back-to-front (%.3f tras %.3f)\n",
                       guardada, alfa_prev);
                fails++;
            }
            alfa_prev = guardada;
        }
        if (id == id_adit)
            adit_vistos++;
    }
    if (opaco_vistos != 3 || alfa_vistos != 2 || adit_vistos != 1) {
        printf("FALLO: conteo opaco=%d alfa=%d aditivo=%d\n", opaco_vistos,
               alfa_vistos, adit_vistos);
        fails++;
    }

    /* frame ×2: MISMO input en un segundo sistema independiente →
     * cola idéntica índice a índice (mismo orden de empates estable) */
    static GMatSystem s2;
    static GMatDef mats2[8];
    static char names2[8 * 32];
    static uint64_t keys2[64], tmpk2[64];
    static uint16_t idxs2[64], tmpi2[64];
    int id2_opaco = -1, id2_alfa = -1, id2_adit = -1;
    if (GMAT_Init(&s2, mats2, 8, names2, sizeof(names2)) != GMAT_OK ||
        GMAT_QueueInit(&s2, keys2, idxs2, tmpk2, tmpi2, 64) != GMAT_OK ||
        GMAT_Register(&s2, &opaco, &id2_opaco) != GMAT_OK ||
        GMAT_Register(&s2, &alfa, &id2_alfa) != GMAT_OK ||
        GMAT_Register(&s2, &aditivo, &id2_adit) != GMAT_OK)
        return 2;
    GMAT_Submit(&s2, id2_alfa, 0.9f, GMAT_SORT_DEPTH, 0);
    GMAT_Submit(&s2, id2_opaco, 0.3f, GMAT_SORT_SEQ, 1);
    GMAT_Submit(&s2, id2_adit, 0.5f, GMAT_SORT_DEPTH, 2);
    GMAT_Submit(&s2, id2_opaco, 0.1f, GMAT_SORT_SEQ, 3);
    GMAT_Submit(&s2, id2_alfa, 0.2f, GMAT_SORT_DEPTH, 4);
    GMAT_Submit(&s2, id2_opaco, 0.7f, GMAT_SORT_SEQ, 5);
    GMAT_Sort(&s2);
    if (GMAT_QueueCount(&s2) != n) {
        printf("FALLO: sistema 2 tiene %d\n", GMAT_QueueCount(&s2));
        fails++;
    }
    for (int i = 0; i < n; i++) {
        if (GMAT_QueueMat(&s2, i) != GMAT_QueueMat(&s, i) ||
            GMAT_QueueKey(&s2, i) != GMAT_QueueKey(&s, i)) {
            printf("FALLO: frame ×2 difiere en [%d]\n", i);
            fails++;
        }
    }
    printf("frame ×2 idéntico: %s\n", fails ? "NO" : "sí");

    printf("r2: %s (%d fallos)\n", fails ? "FALLOS" : "3 materiales en 1 frame sin sorting manual OK",
           fails);
    return fails ? 1 : 0;
}
