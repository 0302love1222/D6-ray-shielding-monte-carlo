#include "shield.h"

#include <math.h>
#include <stdio.h>

/*
 * M6 direct method:
 * T = exp(-mu*x), and a photon passes if u <= T.
 */
int photonTransmit(double mu, double x)
{
    double probability;

    if (!g_seedInit || mu <= 0.0 || x < 0.0) {
        return 0;
    }

    probability = exp(-mu * x);
    return lcgUnit() <= probability ? 1 : 0;
}

/*
 * M6 equivalent depth method:
 * sample s = -ln(u)/mu and pass if s >= x.
 * The assignment's depth sampler uses a truncation cap for display. For the
 * simulation decision, the uncapped free path is used so this method remains
 * mathematically equivalent to the exponential transmission probability.
 */
int photonTransmitByDepth(double mu, double x)
{
    double depth;

    if (!g_seedInit || mu <= 0.0 || x < 0.0) {
        return 0;
    }

    depth = sampleDepth(mu);
    return depth >= x ? 1 : 0;
}

static int countByDirect(double mu, double x, long count,
                         unsigned long long seed)
{
    long i;
    int transmitted = 0;

    lcgSeed(seed);
    for (i = 0; i < count; i++) {
        if (photonTransmit(mu, x)) {
            transmitted++;
        }
    }
    return transmitted;
}

static int countByDepth(double mu, double x, long count,
                        unsigned long long seed)
{
    long i;
    int transmitted = 0;

    lcgSeed(seed);
    for (i = 0; i < count; i++) {
        if (photonTransmitByDepth(mu, x)) {
            transmitted++;
        }
    }
    return transmitted;
}

void transmitDemo(double mu, double x)
{
    double probability;
    unsigned long long seed;
    int directCount;
    int depthCount;

    if (!g_seedInit) {
        printf("[M6] Run M4 before the transmission demo.\n");
        return;
    }

    probability = exp(-mu * x);
    seed = g_lcg.initialSeed;
    directCount = countByDirect(mu, x, 50000L, seed);
    depthCount = countByDepth(mu, x, 50000L, seed);

    printf("\n========== M6 Single-photon decision demo ==========\n");
    printf("mu=%.3f 1/cm, x=%.2f cm\n", mu, x);
    printf("p = exp(-mu*x) = %.8e\n", probability);
    printf("Direct comparison, N=50000 : %d transmitted (%.6e)\n",
           directCount, directCount / 50000.0);
    printf("Depth comparison,  N=50000 : %d transmitted (%.6e)\n",
           depthCount, depthCount / 50000.0);
    printf("The two methods use the same random stream and should agree.\n");
    logAdd("TRANSMIT_DEMO", "direct/depth methods compared");
}
