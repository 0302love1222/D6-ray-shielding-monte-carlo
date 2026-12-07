#include "shield.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int validCaseId(const char *caseId)
{
    size_t i;
    size_t length;

    if (caseId == NULL) {
        return 0;
    }

    length = strlen(caseId);
    if (length < 3 || length > 12) {
        return 0;
    }

    for (i = 0; i < length; i++) {
        unsigned char ch = (unsigned char)caseId[i];
        if (!isalnum(ch) && ch != '_') {
            return 0;
        }
    }
    return 1;
}

static void appendIssue(struct ShieldCase *item, const char *message)
{
    size_t used;
    size_t available;

    if (item == NULL || message == NULL) {
        return;
    }

    used = strlen(item->issue);
    available = sizeof(item->issue) - used;
    if (available <= 1) {
        return;
    }

    if (used > 0) {
        strncat(item->issue, "; ", available - 1);
        used = strlen(item->issue);
        available = sizeof(item->issue) - used;
    }
    if (available > 1) {
        strncat(item->issue, message, available - 1);
    }
}

/*
 * M2: Validate all cases. An invalid field marks the record invalid.
 * An invalid photon count is the exception: it is repaired to 50,000.
 */
int shieldValidateAll(void)
{
    int i;
    int validCount = 0;
    double maxDepth;

    maxDepth = g_lcg.maxDepth > 0.0 ? g_lcg.maxDepth : DEFAULT_DEPTH;

    for (i = 0; i < g_caseCount; i++) {
        struct ShieldCase *item = &g_case[i];

        item->valid = 1;
        item->photonAdjusted = 0;
        item->issue[0] = '\0';

        if (!validCaseId(item->caseId)) {
            item->valid = 0;
            appendIssue(item, "case_id must be 3-12 alphanumeric/_ chars");
        }
        if (!materialIsAllowed(item->material)) {
            item->valid = 0;
            appendIssue(item, "unsupported material");
        }
        if (item->mu < 0.01 || item->mu > 5.0) {
            item->valid = 0;
            appendIssue(item, "mu outside [0.01, 5.0]");
        }
        if (item->thick < 0.5 || item->thick > 50.0) {
            item->valid = 0;
            appendIssue(item, "thickness outside [0.5, 50.0]");
        } else if (item->thick > maxDepth) {
            item->valid = 0;
            appendIssue(item, "thickness exceeds maxDepth");
        }
        if (item->photonNum < 1000 || item->photonNum > MAX_N) {
            item->photonNum = DEFAULT_N;
            item->photonAdjusted = 1;
            appendIssue(item, "N repaired to 50000");
        }

        if (item->valid) {
            validCount++;
        }
    }

    g_caseValidated = 1;
    g_resultCount = 0;

    printf("\n========== M2 Shield parameter validation ==========\n");
    printf("Read %d rows; valid %d; rejected %d; maxDepth %.1f cm\n",
           g_caseCount, validCount, g_caseCount - validCount, maxDepth);
    printf("No.  case_id       material    mu(1/cm)  x(cm)    N       status\n");
    printf("-----------------------------------------------------------------\n");
    for (i = 0; i < g_caseCount; i++) {
        printf("%2d   %-13s %-10s %7.3f  %6.2f  %-7ld %s%s\n",
               i, g_case[i].caseId, g_case[i].material,
               g_case[i].mu, g_case[i].thick, g_case[i].photonNum,
               g_case[i].valid ? "VALID" : "INVALID",
               g_case[i].issue[0] != '\0' ? " | " : "");
        if (g_case[i].issue[0] != '\0') {
            printf("     line %d: %s\n",
                   g_case[i].sourceLine, g_case[i].issue);
        }
    }

    logAdd("VALIDATE_CASES", validCount > 0 ? "validation passed" : "no valid case");
    return validCount;
}

int shieldValidCount(void)
{
    int i;
    int count = 0;

    for (i = 0; i < g_caseCount; i++) {
        if (g_case[i].valid) {
            count++;
        }
    }
    return count;
}
