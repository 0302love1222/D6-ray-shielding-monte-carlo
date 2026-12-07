#include "shield.h"

#include <stdio.h>

/* M8: Replace the thickness scan list with a validated user list. */
int thickCurveSetList(const double *values, int count)
{
    int i;

    if (values == NULL || count <= 0 || count > MAX_THICK) {
        printf("[M8] Thickness list must contain 1-%d values.\n", MAX_THICK);
        return 0;
    }

    for (i = 0; i < count; i++) {
        if (values[i] < 0.5 || values[i] > g_lcg.maxDepth) {
            printf("[M8] Invalid thickness %.2f cm; allowed range is "
                   "0.5-%.1f cm.\n", values[i], g_lcg.maxDepth);
            return 0;
        }
    }

    for (i = 0; i < count; i++) {
        g_thickList[i] = values[i];
    }
    g_thickCount = count;
    g_curveReady = 0;
    printf("[M8] Thickness list updated: %d points.\n", count);
    return 1;
}

void thickCurveUseDefaultList(void)
{
    static const double defaults[] = {1.0, 5.0, 10.0, 20.0, 30.0, 40.0, 50.0};
    int i;
    int count = (int)(sizeof(defaults) / sizeof(defaults[0]));

    for (i = 0; i < count; i++) {
        g_thickList[i] = defaults[i];
    }
    g_thickCount = count;
    g_curveReady = 0;
}

/*
 * M8: Use one valid case as the base. The same initial seed is reset before
 * every thickness, making the random stream identical for each experiment.
 */
void thickCurveRun(int caseIndex)
{
    int i;

    if (!g_seedInit || g_caseCount <= 0 || !g_caseValidated) {
        printf("[M8] Read, validate and initialize before the thickness scan.\n");
        return;
    }
    if (caseIndex < 0 || caseIndex >= g_caseCount || !g_case[caseIndex].valid) {
        printf("[M8] Base case index is invalid.\n");
        return;
    }

    g_curveMu = g_case[caseIndex].mu;
    g_curveN = g_case[caseIndex].photonNum;
    g_resultCount = 0;
    g_curveReady = 0;

    printf("\n========== M8 Thickness scan ==========\n");
    printf("Base case: %s, material=%s, mu=%.3f 1/cm, N=%ld, seed reset each point\n",
           g_case[caseIndex].caseId, g_case[caseIndex].material,
           g_curveMu, g_curveN);
    printf("Points: %d\n", g_thickCount);

    for (i = 0; i < g_thickCount && i < MAX_THICK; i++) {
        double thickness = g_thickList[i];
        char resultId[16];

        if (thickness > g_lcg.maxDepth) {
            printf("[M8] Skip x=%.2f cm: exceeds maxDepth %.1f cm.\n",
                   thickness, g_lcg.maxDepth);
            continue;
        }

        snprintf(resultId, sizeof(resultId), "%s_%d", g_case[caseIndex].material, i);
        if (!batchSimulate(g_curveMu, thickness, g_curveN,
                           g_lcg.initialSeed, resultId, 0,
                           &g_result[g_resultCount])) {
            printf("[M8] Thickness point %.2f cm failed.\n", thickness);
            continue;
        }
        g_resultCount++;
    }

    g_curveReady = g_resultCount > 0;
    logAdd("THICK_SCAN", g_case[caseIndex].caseId);
}
