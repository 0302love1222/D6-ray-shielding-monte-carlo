#include "shield.h"

#include <stdio.h>

/*
 * M3: Read LCG parameters and maxDepth from seed_cfg.txt.
 * Invalid values are replaced with safe defaults and reported.
 */
int seedReadFile(const char *path)
{
    FILE *input;
    char line[512];
    unsigned long long a;
    unsigned long long c;
    unsigned long long m;
    unsigned long long seed;
    double maxDepth;
    int found = 0;

    if (path == NULL) {
        path = "data/seed_cfg.txt";
    }

    input = fopen(path, "r");
    if (input == NULL) {
        printf("[M3] Cannot open seed configuration: %s\n", path);
        return 0;
    }

    while (fgets(line, sizeof(line), input) != NULL) {
        char *cursor = line;

        while (*cursor != '\0' && (unsigned char)*cursor <= ' ') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '#') {
            continue;
        }

        if (sscanf(cursor, "%llu %llu %llu %llu %lf",
                   &a, &c, &m, &seed, &maxDepth) == 5) {
            found = 1;
            break;
        }
    }
    fclose(input);

    if (!found) {
        printf("[M3] No valid seed row found; using course defaults.\n");
        a = LCG_A;
        c = LCG_C;
        m = LCG_M;
        seed = DEFAULT_SEED;
        maxDepth = DEFAULT_DEPTH;
    }

    if (m == 0) {
        printf("[M3] Warning: modulus m must be positive; reset to 2^31.\n");
        m = LCG_M;
    }
    if (seed == 0 || seed >= m) {
        printf("[M3] Warning: seed must be in [1, m-1]; reset to %llu.\n",
               DEFAULT_SEED);
        seed = DEFAULT_SEED % m;
        if (seed == 0) {
            seed = 1;
        }
    }
    if (maxDepth <= 0.0) {
        printf("[M3] Warning: maxDepth must be positive; reset to %.1f.\n",
               DEFAULT_DEPTH);
        maxDepth = DEFAULT_DEPTH;
    } else if (maxDepth < 30.0 || maxDepth > 100.0) {
        printf("[M3] Warning: maxDepth %.1f cm is outside the recommended "
               "30-100 cm range.\n", maxDepth);
    }

    g_lcg.a = a;
    g_lcg.c = c;
    g_lcg.m = m;
    g_lcg.seed = seed;
    g_lcg.initialSeed = seed;
    g_lcg.maxDepth = maxDepth;
    g_lcg.callCount = 0;
    g_seedInit = 0;

    seedShowConfig();
    logAdd("READ_SEED", path);
    return 1;
}

void seedShowConfig(void)
{
    printf("\n========== M3 LCG configuration ==========\n");
    printf("a         = %llu\n", g_lcg.a);
    printf("c         = %llu\n", g_lcg.c);
    printf("m         = %llu\n", g_lcg.m);
    printf("seed r0   = %llu\n", g_lcg.initialSeed);
    printf("maxDepth  = %.2f cm\n", g_lcg.maxDepth);
    printf("State     : waiting for M4 initialization\n");
}
