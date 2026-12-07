#include "shield.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

struct ShieldCase g_case[MAX_CASE];
int               g_caseCount = 0;
int               g_caseValidated = 0;

struct LcgState   g_lcg;
int               g_seedInit = 0;

struct SimResult  g_result[MAX_CASE];
int               g_resultCount = 0;

double            g_thickList[MAX_THICK] = {1.0, 5.0, 10.0, 20.0, 30.0, 40.0, 50.0};
int               g_thickCount = 7;

double            g_convRate[CONV_MAX];
long              g_convN[CONV_MAX];
int               g_convCount = 0;

double            g_curveMu = 0.780;
long              g_curveN = DEFAULT_N;
int               g_curveReady = 0;

struct LogItem    g_log[LOG_MAX];
int               g_logCount = 0;

void logAdd(const char *op, const char *detail)
{
    if (g_logCount < 0 || g_logCount >= LOG_MAX) {
        return;
    }

    snprintf(g_log[g_logCount].op, sizeof(g_log[g_logCount].op),
             "%s", op != NULL ? op : "");
    snprintf(g_log[g_logCount].detail, sizeof(g_log[g_logCount].detail),
             "%s", detail != NULL ? detail : "");
    g_logCount++;
}

void logPrint(void)
{
    int i;

    printf("\n========== Operation log (%d records) ==========\n", g_logCount);
    if (g_logCount == 0) {
        printf("No operation has been logged.\n");
        return;
    }

    for (i = 0; i < g_logCount; i++) {
        printf("%3d  %-24s  %s\n", i + 1, g_log[i].op, g_log[i].detail);
    }
}

int materialIsAllowed(const char *material)
{
    if (material == NULL) {
        return 0;
    }

    return strcmp(material, "lead") == 0 ||
           strcmp(material, "iron") == 0 ||
           strcmp(material, "concrete") == 0 ||
           strcmp(material, "water") == 0;
}

void trimNewline(char *text)
{
    size_t length;

    if (text == NULL) {
        return;
    }

    length = strlen(text);
    while (length > 0 &&
           (text[length - 1] == '\n' || text[length - 1] == '\r' ||
            isspace((unsigned char)text[length - 1]))) {
        text[--length] = '\0';
    }
}

long parseLongDefault(const char *text, long defaultValue)
{
    char *end;
    long value;

    if (text == NULL || text[0] == '\0') {
        return defaultValue;
    }

    value = strtol(text, &end, 10);
    if (end == text || *end != '\0') {
        return defaultValue;
    }
    return value;
}

double parseDoubleDefault(const char *text, double defaultValue)
{
    char *end;
    double value;

    if (text == NULL || text[0] == '\0') {
        return defaultValue;
    }

    value = strtod(text, &end);
    if (end == text || *end != '\0') {
        return defaultValue;
    }
    return value;
}
