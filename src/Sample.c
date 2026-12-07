#include "shield.h"

#include <math.h>
#include <stdio.h>

/*
 * M5: Sample one photon path length by inverse transform.
 * For an exponential free path with mean 1/mu:
 *     s = -ln(u) / mu,  u in (0,1)
 * The result is capped at maxDepth for the numerical experiment.
 */
double sampleDepth(double mu)
{
    double u;
    double depth;

    if (mu <= 0.0 || !g_seedInit) {
        return 0.0;
    }

    u = lcgUnit();
    if (u <= 0.0) {
        u = 1.0e-15;
    }
    depth = -log(u) / mu;

    if (g_lcg.maxDepth > 0.0 && depth > g_lcg.maxDepth) {
        depth = g_lcg.maxDepth;
    }
    return depth;
}

int sampleStatistics(double mu, int count, double *mean,
                     double *minValue, double *maxValue)
{
    int i;
    int limit;
    double sum = 0.0;
    double minimum = 1.0e300;
    double maximum = 0.0;

    if (!g_seedInit || mu <= 0.0) {
        printf("[M5] Sampling requires an initialized LCG and mu > 0.\n");
        return 0;
    }

    limit = count;
    if (limit <= 0) {
        limit = 10000;
    }
    if (limit > MAX_N) {
        limit = MAX_N;
    }

    lcgSeed(g_lcg.initialSeed);
    for (i = 0; i < limit; i++) {
        double value = sampleDepth(mu);
        sum += value;
        if (value < minimum) {
            minimum = value;
        }
        if (value > maximum) {
            maximum = value;
        }
    }

    if (mean != NULL) {
        *mean = sum / limit;
    }
    if (minValue != NULL) {
        *minValue = minimum;
    }
    if (maxValue != NULL) {
        *maxValue = maximum;
    }

    printf("\n========== M5 Photon path sampling ==========\n");
    printf("mu=%.3f 1/cm, samples=%d, maxDepth=%.1f cm\n",
           mu, limit, g_lcg.maxDepth);
    printf("sample mean = %.4f cm (theoretical mean before cap = %.4f cm)\n",
           sum / limit, 1.0 / mu);
    printf("sample range = [%.5f, %.5f] cm\n", minimum, maximum);
    logAdd("SAMPLE_DEPTH", "path-length statistics completed");
    return 1;
}
