#include "shield.h"

#include <math.h>
#include <stdio.h>

double theoryHalfValueLayer(double mu)
{
    return mu > 0.0 ? log(2.0) / mu : 0.0;
}

double theoryTenthValueLayer(double mu)
{
    return mu > 0.0 ? log(10.0) / mu : 0.0;
}

/* M9: Compare simulated and theoretical transmission point by point. */
void theoryPrintReport(void)
{
    int i;

    if (!g_curveReady || g_resultCount <= 0) {
        printf("[M9] Run the M8 thickness scan first.\n");
        return;
    }

    printf("\n========== M9 Simulation vs theory ==========\n");
    printf("mu = %.4f 1/cm\n", g_curveMu);
    printf("Half-value layer  ln(2)/mu  = %.4f cm\n",
           theoryHalfValueLayer(g_curveMu));
    printf("Tenth-value layer ln(10)/mu = %.4f cm\n",
           theoryTenthValueLayer(g_curveMu));
    printf("\nx(cm)    N       simulated       theoretical     relative error\n");
    printf("----------------------------------------------------------------\n");
    for (i = 0; i < g_resultCount; i++) {
        printf("%5.1f  %6ld  %.8e  %.8e  ",
               g_result[i].thick, g_result[i].nIncident,
               g_result[i].transRate, g_result[i].theoryRate);
        if (g_result[i].nTransmit == 0) {
            printf("-- (zero count)\n");
        } else {
            printf("%.3f%%\n", g_result[i].relError * 100.0);
        }
    }
    logAdd("THEORY_REPORT", "simulation/theory comparison");
}
