// rlp_core.c — nucleo de Post-proceso: la cadena como dato. Sin raylib,
// sin malloc, decision <= 0.01 ms. Fusion en docs/MOTOR.md
// (URP/Unreal volumes x paleta+dither Bayer+overlay de la epoca).

#include "rlp.h"
#include <string.h>

#ifndef RLP_DISABLED

#define RLP_TYPES 6   // PALETTE..BLOOM (el orden del enum ES el canonico)

static RLP_Eff C[RLP_TYPES];
static int C_present[RLP_TYPES];
static int C_n;
static float C_budget;
static int C_activeN;
static float C_used;

static const float RLP_DEFAULT_W[RLP_TYPES] =
    { 0.02f, 0.02f, 0.03f, 0.01f, 0.01f, 0.15f };

void RLP_Init(void)
{
    memset(C, 0, sizeof C);
    memset(C_present, 0, sizeof C_present);
    C_n = 0;
    C_budget = 0.0f;
    C_activeN = 0;
    C_used = 0.0f;
}

void RLP_Shutdown(void) { RLP_Init(); }

int RLP_Add(int type, float intensity, int priority)
{
    if (type < 0 || type >= RLP_TYPES) return -1;
    // un efecto por TIPO: la cadena canonica no admite duplicados
    if (C_present[type]) {
        C[type].intensity = intensity;
        C[type].priority = priority;
        return type;
    }
    C[type].type = type;
    C[type].intensity = intensity;
    C[type].priority = priority;
    C[type].active = 0;
    C[type].on = 1;                 // declarado = corriendo (toggle aparte)
    C[type].weight = RLP_DEFAULT_W[type];
    C_present[type] = 1;
    C_n++;
    return type;
}

void RLP_SetIntensity(int eff, float v)
{
    if (eff < 0 || eff >= RLP_TYPES || !C_present[eff]) return;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    C[eff].intensity = v;
}

// toggle EN VIVO (M3-4): apagar a mano NO toca intensidad ni presupuesto;
// el efecto sigue declarado y puede volver sin re-declararlo
void RLP_SetActive(int eff, int on)
{
    if (eff < 0 || eff >= RLP_TYPES || !C_present[eff]) return;
    C[eff].on = (on != 0);
}

void RLP_SetWeight(int eff, float weight)
{
    if (eff < 0 || eff >= RLP_TYPES || !C_present[eff]) return;
    if (weight < 0.0f) weight = 0.0f;
    C[eff].weight = weight;
}

void RLP_SetBudget(float weightSum) { C_budget = weightSum > 0.0f ? weightSum : 0.0f; }

void RLP_SetQuality(int q)
{
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    // presets: 0 = post apagado | 1 = cuantizar+dither | 2 = +scanline+vineta
    //          3 = todo (+paleta)
    if (q == 0) {
        for (int t = 0; t < RLP_TYPES; t++) if (C_present[t]) C[t].priority = RLP_PRI_LOW, C[t].intensity = 0.0f;
        return;
    }
    if (q >= 1 && !C_present[RLP_QUANTIZE]) RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
    if (q >= 1 && !C_present[RLP_DITHER])   RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
    if (q >= 2 && !C_present[RLP_SCANLINE]) RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
    if (q >= 2 && !C_present[RLP_VIGNETTE]) RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_MID);
    if (q >= 3 && !C_present[RLP_PALETTE])  RLP_Add(RLP_PALETTE, 1.0f, RLP_PRI_MID);
}

void RLP_Tick(void)
{
    for (int t = 0; t < RLP_TYPES; t++)
        if (C_present[t]) C[t].active = (C[t].on && C[t].intensity > 0.0f);
    C_used = 0.0f;
    for (int t = 0; t < RLP_TYPES; t++)
        if (C[t].active) C_used += C[t].weight;

    if (C_budget > 0.0f) {
        while (C_used > C_budget) {
            // sacrificio: prioridad LOW primero; a igual prioridad, el de
            // MAYOR peso (apagar uno caro ahorra mas)
            int victim = -1;
            for (int t = 0; t < RLP_TYPES; t++) {
                if (!C[t].active) continue;
                if (victim < 0) { victim = t; continue; }
                if (C[t].priority < C[victim].priority ||
                    (C[t].priority == C[victim].priority && C[t].weight > C[victim].weight))
                    victim = t;
            }
            if (victim < 0) break;
            C[victim].active = 0;
            C_used -= C[victim].weight;
        }
    }
    C_activeN = 0;
    for (int t = 0; t < RLP_TYPES; t++) if (C[t].active) C_activeN++;
}

int RLP_N(void) { return C_n; }

int RLP_Get(int i, RLP_Eff *out)
{
    if (i < 0 || i >= RLP_TYPES || !out || !C_present[i]) return 0;
    *out = C[i];
    return 1;
}

int RLP_ActiveN(void) { return C_activeN; }
float RLP_BudgetUsed(void) { return C_used; }
float RLP_BudgetSum(void) { return C_budget; }

#endif // RLP_DISABLED
