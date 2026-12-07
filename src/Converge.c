#include "shield.h"

#include <math.h>
#include <stdio.h>

/*
 * M10: Use one continuous random stream and record the cumulative
 * transmission rate at selected sample sizes.
 */
int convergenceRun(double mu, double x)
{
    static const long checkpoints[] = {
        1000L, 2000L, 5000L, 10000L, 20000L,
        30000L, 40000L, 50000L, 75000L, 100000L
    };
    const int checkpointCount =
        (int)(sizeof(checkpoints) / sizeof(checkpoints[0]));
    int checkpointIndex = 0;
    long i;
    long transmitted = 0;
    double probability;
    int firstBand = -1;

    if (!g_seedInit || mu <= 0.0 || x <= 0.0) {
        printf("[M10] Initialized LCG and positive mu/x are required.\n");
        return 0;
    }

    probability = exp(-mu * x);
    g_convCount = 0;
    lcgSeed(g_lcg.initialSeed);

    for (i = 1; i <= MAX_N && checkpointIndex < checkpointCount; i++) {
        if (lcgUnit() <= probability) {
            transmitted++;
        }

        if (i == checkpoints[checkpointIndex]) {
            g_convN[g_convCount] = i;
            g_convRate[g_convCount] = (double)transmitted / (double)i;
            g_convCount++;
            checkpointIndex++;
        }
    }

    printf("\n========== M10 Convergence analysis ==========\n");
    printf("mu=%.3f 1/cm, x=%.2f cm, theory=%.8e\n",
           mu, x, probability);
    printf("batch  N        transmission rate   adjacent change   note\n");
    printf("----------------------------------------------------------------\n");
    for (i = 0; i < g_convCount; i++) {
        double delta = i == 0 ? 0.0 :
            fabs(g_convRate[i] - g_convRate[i - 1]);
        int insideBand = fabs(g_convRate[i] - probability) <= 0.005;

        if (insideBand && firstBand < 0) {
            firstBand = (int)i;
        }

        printf("%4ld   %-7ld  %.8e", i + 1, g_convN[i], g_convRate[i]);
        if (i == 0) {
            printf("          --");
        } else {
            printf("          %.8e", delta);
        }
        if ((int)i == firstBand) {
            printf("   first inside +/-0.005");
        }
        printf("\n");
    }

    logAdd("CONVERGENCE", "sample-size convergence completed");
    return g_convCount > 0;
}

void convergencePrintReport(void)
{
    int i;

    if (g_convCount <= 0) {
        printf("[M10] No convergence data. Run M10 first.\n");
        return;
    }

    printf("\nStored convergence data:\n");
    for (i = 0; i < g_convCount; i++) {
        printf("  N=%7ld  T=%.8e\n", g_convN[i], g_convRate[i]);
    }
}
