#include "shield.h"

#include <math.h>
#include <stdio.h>

/*
 * M4: Initialize the hand-written linear congruential generator.
 * The fixed assignment parameters keep a * seed + c below 2^64.
 */
int lcgInit(void)
{
    if (g_lcg.m == 0) {
        printf("[M4] Initialization failed: m must be positive.\n");
        g_seedInit = 0;
        return 0;
    }
    if (g_lcg.initialSeed == 0 || g_lcg.initialSeed >= g_lcg.m) {
        printf("[M4] Initialization failed: seed must be in [1, m-1].\n");
        g_seedInit = 0;
        return 0;
    }

    g_lcg.seed = g_lcg.initialSeed;
    g_lcg.callCount = 0;
    g_seedInit = 1;
    printf("[M4] LCG initialized: seed=%llu, a=%llu, c=%llu, m=%llu\n",
           g_lcg.seed, g_lcg.a, g_lcg.c, g_lcg.m);
    logAdd("LCG_INIT", "LCG initialized");
    return 1;
}

void lcgSeed(unsigned long long seed)
{
    if (g_lcg.m == 0) {
        return;
    }
    if (seed == 0 || seed >= g_lcg.m) {
        seed = g_lcg.initialSeed;
    }
    g_lcg.seed = seed;
    g_lcg.callCount = 0;
}

unsigned long long lcgNext(void)
{
    unsigned long long product;

    if (g_lcg.m == 0) {
        return 0;
    }

    product = g_lcg.a * g_lcg.seed;
    g_lcg.seed = (product + g_lcg.c) % g_lcg.m;
    g_lcg.callCount++;
    return g_lcg.seed;
}

double lcgUnit(void)
{
    return (double)lcgNext() / (double)g_lcg.m;
}

/*
 * M4 audit: count n outputs in ten equal-width bins.
 * The generator is reset to its initial seed before the check.
 */
int lcgCheck(long count, unsigned long bins[10], double *maxDeviation)
{
    long i;
    long limit;
    int binIndex;
    double expected;
    double deviation;
    double maximum = 0.0;

    if (!g_seedInit) {
        printf("[M4] Run lcgInit() before the uniformity check.\n");
        return 0;
    }

    limit = count;
    if (limit <= 0) {
        limit = 100000L;
    }
    if (limit > 1000000L) {
        limit = 1000000L;
    }

    for (i = 0; i < 10; i++) {
        bins[i] = 0;
    }
    lcgSeed(g_lcg.initialSeed);

    for (i = 0; i < limit; i++) {
        double u = lcgUnit();
        binIndex = (int)(u * 10.0);
        if (binIndex < 0) {
            binIndex = 0;
        }
        if (binIndex > 9) {
            binIndex = 9;
        }
        bins[binIndex]++;
    }

    expected = (double)limit / 10.0;
    printf("\n========== M4 LCG uniformity check ==========\n");
    printf("seed=%llu, samples=%ld, expected/bin=%.0f\n",
           g_lcg.initialSeed, limit, expected);
    for (i = 0; i < 10; i++) {
        deviation = fabs((double)bins[i] - expected) / expected;
        if (deviation > maximum) {
            maximum = deviation;
        }
        printf("  [%.1f, %.1f): %lu\n",
               i / 10.0, (i + 1) / 10.0, bins[i]);
    }
    printf("  max deviation = %.3f%%\n", maximum * 100.0);

    if (maxDeviation != NULL) {
        *maxDeviation = maximum;
    }
    logAdd("LCG_CHECK", "uniformity check completed");
    return 1;
}
