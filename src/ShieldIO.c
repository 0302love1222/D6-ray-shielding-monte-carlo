#include "shield.h"

#include <string.h>

/*
 * M1: Read shield_cfg.txt.
 * Header lines beginning with '#' and blank lines are skipped.
 * A malformed row is reported with its source line number and skipped.
 */
int shieldReadFile(const char *path)
{
    FILE *input;
    char line[512];
    int lineNumber = 0;
    int skipped = 0;

    if (path == NULL) {
        path = "data/shield_cfg.txt";
    }

    g_caseCount = 0;
    g_caseValidated = 0;
    g_resultCount = 0;

    input = fopen(path, "r");
    if (input == NULL) {
        printf("[M1] Cannot open shield configuration: %s\n", path);
        return 0;
    }

    while (fgets(line, sizeof(line), input) != NULL) {
        char caseId[16];
        char material[16];
        double mu;
        double thick;
        long photonNum;
        int fieldCount;
        char *cursor = line;

        lineNumber++;
        while (*cursor != '\0' && (unsigned char)*cursor <= ' ') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '#') {
            continue;
        }

        if (g_caseCount >= MAX_CASE) {
            printf("[M1] Line %d skipped: MAX_CASE=%d reached.\n",
                   lineNumber, MAX_CASE);
            skipped++;
            continue;
        }

        fieldCount = sscanf(cursor, "%15s %15s %lf %lf %ld",
                            caseId, material, &mu, &thick, &photonNum);
        if (fieldCount != 5) {
            printf("[M1] Line %d skipped: expected 5 fields, found %d.\n",
                   lineNumber, fieldCount);
            skipped++;
            continue;
        }

        strcpy(g_case[g_caseCount].caseId, caseId);
        strcpy(g_case[g_caseCount].material, material);
        g_case[g_caseCount].mu = mu;
        g_case[g_caseCount].thick = thick;
        g_case[g_caseCount].photonNum = photonNum;
        g_case[g_caseCount].valid = 1;
        g_case[g_caseCount].sourceLine = lineNumber;
        g_case[g_caseCount].photonAdjusted = 0;
        g_case[g_caseCount].issue[0] = '\0';
        g_caseCount++;
    }

    fclose(input);

    printf("[M1] Read %d records from %s; skipped %d malformed rows.\n",
           g_caseCount, path, skipped);
    logAdd("READ_SHIELD", path);
    shieldShowCases();
    return g_caseCount > 0;
}

void shieldShowCases(void)
{
    int i;

    printf("\nNo.  case_id       material    mu(1/cm)  x(cm)   N\n");
    printf("--------------------------------------------------------\n");
    for (i = 0; i < g_caseCount; i++) {
        printf("%2d   %-13s %-10s %7.3f  %6.2f  %ld\n",
               i, g_case[i].caseId, g_case[i].material,
               g_case[i].mu, g_case[i].thick, g_case[i].photonNum);
    }
}
