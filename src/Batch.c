#include "shield.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/*
 * M7: Simulate N photons and return one summarized result.
 * Progress is printed every 10 percent when showProgress is non-zero.
 */
int batchSimulate(double mu, double x, long photonNum,
                  unsigned long long seed, const char *caseId,
                  int showProgress, struct SimResult *out)
{
    long i;
    long n;
    long transmitted = 0;
    long nextProgress = 10;
    double probability;

    if (!g_seedInit || mu <= 0.0 || x <= 0.0 || out == NULL) {
        printf("[M7] Simulation requires initialized LCG and positive mu/x.\n");
        return 0;
    }

    n = photonNum;
    if (n < 1000 || n > MAX_N) {
        printf("[M7] Warning: N=%ld is outside [1000, %d]; using %ld.\n",
               n, MAX_N, (n > MAX_N ? (long)MAX_N : 1000L));
        n = n > MAX_N ? MAX_N : 1000;
    }

    lcgSeed(seed);
    probability = exp(-mu * x);
    memset(out, 0, sizeof(*out));
    snprintf(out->caseId, sizeof(out->caseId), "%s",
             caseId != NULL ? caseId : "case");
    out->mu = mu;
    out->thick = x;
    out->nIncident = n;
    out->theoryRate = probability;

    for (i = 1; i <= n; i++) {
        if (lcgUnit() <= probability) {
            transmitted++;
        }
        if (showProgress && i * 100L >= nextProgress * n) {
            printf("  progress %3ld%%\n", nextProgress);
            nextProgress += 10;
        }
    }

    out->nTransmit = transmitted;
    out->transRate = (double)transmitted / (double)n;
    if (transmitted == 0) {
        out->relError = -1.0;
    } else {
        out->relError = fabs(out->transRate - probability) / probability;
    }

    printf("[M7] %-13s x=%5.1f cm  N=%6ld  transmit=%6ld  "
           "MC=%.6e  theory=%.6e\n",
           out->caseId, x, n, transmitted, out->transRate, probability);
    logAdd("BATCH_SIM", out->caseId);
    return 1;
}

void batchRunAllCases(void)
{
    int i;
    int completed = 0;

    if (g_caseCount <= 0 || !g_caseValidated || !g_seedInit) {
        printf("[M7] Read, validate and initialize before batch simulation.\n");
        return;
    }

    printf("\n========== M7 Batch simulation of all valid cases ==========\n");
    g_resultCount = 0;
    for (i = 0; i < g_caseCount; i++) {
        if (!g_case[i].valid) {
            continue;
        }
        if (g_resultCount >= MAX_CASE) {
            break;
        }

        if (batchSimulate(g_case[i].mu, g_case[i].thick,
                          g_case[i].photonNum, g_lcg.initialSeed,
                          g_case[i].caseId, 1,
                          &g_result[g_resultCount])) {
            g_resultCount++;
            completed++;
        }
    }
    printf("Completed %d valid cases.\n", completed);
}
