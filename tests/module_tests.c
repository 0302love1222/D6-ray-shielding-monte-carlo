#include "shield.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void reset_generator(void)
{
    g_lcg.a = LCG_A;
    g_lcg.c = LCG_C;
    g_lcg.m = LCG_M;
    g_lcg.initialSeed = DEFAULT_SEED;
    g_lcg.seed = DEFAULT_SEED;
    g_lcg.maxDepth = DEFAULT_DEPTH;
    g_lcg.callCount = 0;
    assert(lcgInit());
}

static void test_m1_m3_file_reading(void)
{
    assert(seedReadFile("data/seed_cfg.txt"));
    assert(g_lcg.a == LCG_A);
    assert(g_lcg.c == LCG_C);
    assert(g_lcg.m == LCG_M);
    assert(g_lcg.initialSeed == DEFAULT_SEED);
    assert(fabs(g_lcg.maxDepth - 60.0) < 1e-9);

    assert(shieldReadFile("data/shield_cfg.txt"));
    assert(g_caseCount == 8);
    g_caseValidated = 0;
    assert(shieldReadFile("data/file_that_does_not_exist.txt") == 0);
    assert(g_caseCount == 0);

    /* Restore the good input after the intentional missing-file check. */
    assert(shieldReadFile("data/shield_cfg.txt"));
    assert(g_caseCount == 8);

    assert(shieldReadFile("tests/fixtures/empty_shield.txt") == 0);
    assert(g_caseCount == 0);
    assert(shieldReadFile("data/shield_cfg.txt"));

    assert(seedReadFile("tests/fixtures/invalid_seed.txt"));
    assert(g_lcg.m == LCG_M);
    assert(g_lcg.initialSeed == DEFAULT_SEED);
    assert(fabs(g_lcg.maxDepth - DEFAULT_DEPTH) < 1e-9);
    assert(seedReadFile("data/seed_cfg.txt"));
}

static void test_m2_validation(void)
{
    int i;
    int adjusted = 0;

    assert(shieldValidateAll() == 6);
    assert(g_case[5].valid == 0);
    assert(g_case[6].valid == 0);
    assert(g_case[7].valid == 1);
    assert(g_case[7].photonNum == DEFAULT_N);
    for (i = 0; i < g_caseCount; i++) {
        if (g_case[i].photonAdjusted) {
            adjusted = 1;
        }
    }
    assert(adjusted == 1);
}

static void test_m4_lcg(void)
{
    unsigned long bins[10];
    double deviation;
    unsigned long long first;
    unsigned long long second;
    unsigned long long third;
    unsigned long total = 0;
    int i;

    reset_generator();
    first = lcgNext();
    second = lcgNext();
    third = lcgNext();
    assert(first == 1551813992ULL);
    assert(second == 1258509697ULL);
    assert(third == 1463739942ULL);

    assert(lcgCheck(100000L, bins, &deviation));
    for (i = 0; i < 10; i++) {
        total += bins[i];
    }
    assert(total == 100000UL);
    assert(deviation < 0.03);

    lcgSeed(g_lcg.initialSeed);
    assert(lcgNext() == first);
    assert(lcgNext() == second);
    lcgSeed(g_lcg.initialSeed);
    assert(lcgNext() == first);

    assert(lcgCheck(1L, bins, &deviation));
    total = 0;
    for (i = 0; i < 10; i++) {
        total += bins[i];
    }
    assert(total == 1UL);
}

static void test_m5_sampling(void)
{
    double mean;
    double minimum;
    double maximum;

    reset_generator();
    assert(sampleStatistics(0.780, 10000, &mean, &minimum, &maximum));
    assert(fabs(mean - 1.0 / 0.780) < 0.08);
    assert(minimum >= 0.0);
    assert(maximum <= g_lcg.maxDepth);
    assert(maximum > minimum);
    assert(sampleStatistics(0.0, 100, &mean, &minimum, &maximum) == 0);

    g_lcg.maxDepth = 0.05;
    lcgSeed(g_lcg.initialSeed);
    assert(sampleDepth(0.001) <= 0.05 + 1e-12);
}

static void test_m6_equivalence(void)
{
    long i;
    int direct = 0;
    int byDepth = 0;

    reset_generator();
    lcgSeed(g_lcg.initialSeed);
    for (i = 0; i < 50000L; i++) {
        direct += photonTransmit(0.780, 5.0);
    }
    lcgSeed(g_lcg.initialSeed);
    for (i = 0; i < 50000L; i++) {
        byDepth += photonTransmitByDepth(0.780, 5.0);
    }
    assert(direct == byDepth);
    assert(photonTransmit(0.0, 5.0) == 0);
    assert(photonTransmitByDepth(-1.0, 5.0) == 0);
}

static void test_m7_reproducibility(void)
{
    struct SimResult first;
    struct SimResult second;

    reset_generator();
    assert(batchSimulate(0.240, 10.0, 20000L, g_lcg.initialSeed,
                         "test_iron", 0, &first));
    assert(batchSimulate(0.240, 10.0, 20000L, g_lcg.initialSeed,
                         "test_iron", 0, &second));
    assert(first.nTransmit == second.nTransmit);
    assert(first.transRate == second.transRate);
    assert(fabs(first.theoryRate - exp(-2.4)) < 1e-12);

    assert(batchSimulate(0.240, 10.0, 0L, g_lcg.initialSeed,
                         "small_n", 0, &first));
    assert(first.nIncident == 1000L);
}

static void test_m8_m9_fixed_seed_curve(void)
{
    struct SimResult thin;
    struct SimResult thick;

    reset_generator();
    assert(batchSimulate(0.780, 1.0, 10000L, g_lcg.initialSeed,
                         "thin", 0, &thin));
    assert(batchSimulate(0.780, 10.0, 10000L, g_lcg.initialSeed,
                         "thick", 0, &thick));
    assert(thin.transRate > thick.transRate);
    assert(thin.theoryRate > thick.theoryRate);
    assert(theoryHalfValueLayer(0.780) > 0.0);
    assert(theoryTenthValueLayer(0.780) > theoryHalfValueLayer(0.780));

    {
        double one[] = {1.0};
        double invalid[] = {1000.0};
        assert(thickCurveSetList(one, 1));
        assert(g_thickCount == 1);
        assert(!thickCurveSetList(invalid, 1));
    }
}

static void test_m10_convergence(void)
{
    int i;
    double firstFinal;

    reset_generator();
    assert(convergenceRun(0.780, 5.0));
    assert(g_convCount == 10);
    for (i = 0; i < g_convCount; i++) {
        assert(g_convN[i] >= 1000L);
        assert(g_convRate[i] >= 0.0 && g_convRate[i] <= 1.0);
        if (i > 0) {
            assert(g_convN[i] > g_convN[i - 1]);
        }
    }
    assert(g_convN[9] == 100000L);
    firstFinal = g_convRate[9];
    assert(convergenceRun(0.780, 5.0));
    assert(g_convCount == 10);
    assert(fabs(firstFinal - g_convRate[9]) < 1e-15);
}

int main(void)
{
    printf("Running C core module tests...\n");
    test_m1_m3_file_reading();
    printf("PASS M1/M3 file reading\n");
    test_m2_validation();
    printf("PASS M2 validation\n");
    test_m4_lcg();
    printf("PASS M4 LCG and uniformity\n");
    test_m5_sampling();
    printf("PASS M5 path sampling\n");
    test_m6_equivalence();
    printf("PASS M6 direct/depth equivalence\n");
    test_m7_reproducibility();
    printf("PASS M7 batch reproducibility\n");
    test_m8_m9_fixed_seed_curve();
    printf("PASS M8/M9 fixed-seed curve\n");
    test_m10_convergence();
    printf("PASS M10 convergence\n");
    printf("All module tests passed (8/8).\n");
    return 0;
}
