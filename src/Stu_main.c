#include "shield.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char gShieldPath[260] = "data/shield_cfg.txt";
static char gSeedPath[260] = "data/seed_cfg.txt";

static void copyPath(char *destination, size_t size, const char *source)
{
    size_t length;

    if (destination == NULL || source == NULL || size == 0) {
        return;
    }
    if (destination == source) {
        return;
    }
    length = strlen(source);
    if (length >= size) {
        length = size - 1;
    }
    memcpy(destination, source, length);
    destination[length] = '\0';
}

static void printHeader(void)
{
    printf("==============================================================\n");
    printf(" D6 Monte Carlo Gamma-Ray Shield Transmission System\n");
    printf(" C99 multi-file course project\n");
    printf("==============================================================\n");
}

static void printMenu(void)
{
    printf("\n--------------------- MAIN MENU ---------------------\n");
    printf(" 1. Read shield configuration (M1)\n");
    printf(" 2. Validate shield parameters (M2)\n");
    printf(" 3. Read LCG configuration (M3)\n");
    printf(" 4. Initialize LCG (M4)\n");
    printf(" 5. LCG uniformity check (M4)\n");
    printf(" 6. Photon path-length statistics (M5)\n");
    printf(" 7. Direct/depth single-photon demo (M6)\n");
    printf(" 8. Simulate all valid cases (M7)\n");
    printf(" 9. Set thickness scan list (M8)\n");
    printf("10. Run thickness scan (M8)\n");
    printf("11. Print simulation/theory comparison (M9)\n");
    printf("12. Run convergence analysis (M10)\n");
    printf("13. Write result files (M11)\n");
    printf("14. Show operation log\n");
    printf(" 0. Exit\n");
    printf("-----------------------------------------------------\n");
}

static int readText(const char *prompt, char *buffer, size_t size)
{
    if (buffer == NULL || size == 0) {
        return 0;
    }

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }
    trimNewline(buffer);
    return 1;
}

static int firstValidCase(void)
{
    int i;

    for (i = 0; i < g_caseCount; i++) {
        if (g_case[i].valid) {
            return i;
        }
    }
    return -1;
}

static int dataReady(void)
{
    if (g_caseCount <= 0) {
        printf("No shield data. Run menu option 1 first.\n");
        return 0;
    }
    if (!g_caseValidated) {
        printf("Shield data have not been validated. Run menu option 2 first.\n");
        return 0;
    }
    if (shieldValidCount() <= 0) {
        printf("No valid shield case is available.\n");
        return 0;
    }
    return 1;
}

static int simulationReady(void)
{
    if (!dataReady()) {
        return 0;
    }
    if (!g_seedInit) {
        printf("LCG has not been initialized. Run menu option 4 first.\n");
        return 0;
    }
    return 1;
}

static int readFiles(const char *shieldPath, const char *seedPath)
{
    if (shieldPath != NULL && shieldPath[0] != '\0') {
        copyPath(gShieldPath, sizeof(gShieldPath), shieldPath);
    }
    if (seedPath != NULL && seedPath[0] != '\0') {
        copyPath(gSeedPath, sizeof(gSeedPath), seedPath);
    }

    if (!seedReadFile(gSeedPath)) {
        return 0;
    }
    if (!shieldReadFile(gShieldPath)) {
        return 0;
    }
    if (shieldValidateAll() <= 0) {
        return 0;
    }
    return lcgInit();
}

static int parseThicknessInput(const char *text)
{
    char copy[512];
    char *token;
    double values[MAX_THICK];
    int count = 0;

    snprintf(copy, sizeof(copy), "%s", text);
    token = strtok(copy, ", ");
    while (token != NULL && count < MAX_THICK) {
        char *end;
        double value = strtod(token, &end);
        if (end == token) {
            printf("[M8] Invalid number: %s\n", token);
            return 0;
        }
        values[count++] = value;
        token = strtok(NULL, ", ");
    }

    return thickCurveSetList(values, count);
}

static void interactiveMode(void)
{
    char line[512];
    char choiceText[32];
    int choice = -1;

    printHeader();
    printf("Default shield file: %s\n", gShieldPath);
    printf("Default seed file  : %s\n", gSeedPath);

    do {
        printMenu();
        if (!readText("Select an option: ", choiceText, sizeof(choiceText))) {
            break;
        }
        choice = (int)parseLongDefault(choiceText, -1);

        switch (choice) {
        case 1:
            if (readText("Shield file path [data/shield_cfg.txt]: ",
                         line, sizeof(line)) && line[0] != '\0') {
                copyPath(gShieldPath, sizeof(gShieldPath), line);
            }
            shieldReadFile(gShieldPath);
            break;

        case 2:
            if (g_caseCount <= 0) {
                printf("Run M1 first.\n");
            } else {
                shieldValidateAll();
            }
            break;

        case 3:
            if (readText("Seed file path [data/seed_cfg.txt]: ",
                         line, sizeof(line)) && line[0] != '\0') {
                copyPath(gSeedPath, sizeof(gSeedPath), line);
            }
            seedReadFile(gSeedPath);
            g_caseValidated = 0;
            break;

        case 4:
            lcgInit();
            break;

        case 5:
            if (g_seedInit) {
                unsigned long bins[10];
                double maximum;
                lcgCheck(100000L, bins, &maximum);
            } else {
                printf("Run M4 initialization first.\n");
            }
            break;

        case 6:
            if (simulationReady()) {
                int index = firstValidCase();
                double mean, minimum, maximum;
                sampleStatistics(g_case[index].mu, 10000,
                                 &mean, &minimum, &maximum);
            }
            break;

        case 7:
            if (simulationReady()) {
                int index = firstValidCase();
                transmitDemo(g_case[index].mu, g_case[index].thick);
            }
            break;

        case 8:
            if (simulationReady()) {
                batchRunAllCases();
            }
            break;

        case 9:
            if (!g_seedInit) {
                printf("Run M4 initialization first.\n");
            } else if (readText("Thickness list, comma separated "
                                "[1,5,10,20,30,40,50]: ",
                                line, sizeof(line)) && line[0] != '\0') {
                parseThicknessInput(line);
            } else {
                thickCurveUseDefaultList();
                printf("Using default thickness list.\n");
            }
            break;

        case 10:
            if (simulationReady()) {
                int index = firstValidCase();
                char indexText[32];
                long selected;

                printf("Default base case index: %d (%s)\n",
                       index, g_case[index].caseId);
                if (!readText("Base case index (Enter for default): ",
                              indexText, sizeof(indexText)) ||
                    indexText[0] == '\0') {
                    selected = index;
                } else {
                    selected = parseLongDefault(indexText, index);
                }
                thickCurveRun((int)selected);
            }
            break;

        case 11:
            theoryPrintReport();
            break;

        case 12:
            if (simulationReady()) {
                int index = firstValidCase();
                convergenceRun(g_case[index].mu, g_case[index].thick);
            }
            break;

        case 13:
            writeResultFiles();
            break;

        case 14:
            logPrint();
            break;

        case 0:
            printf("Goodbye.\n");
            break;

        default:
            printf("Unknown option. Enter a number from the menu.\n");
            break;
        }
    } while (choice != 0);
}

static int autoMode(void)
{
    int first;
    unsigned long bins[10];
    double maximum;
    double mean, minimum, depthMaximum;

    printHeader();
    printf("Automatic course demonstration\n");

    if (!readFiles(gShieldPath, gSeedPath)) {
        printf("Automatic demonstration failed while loading input data.\n");
        return 1;
    }

    first = firstValidCase();
    if (first < 0) {
        printf("Automatic demonstration found no valid case.\n");
        return 1;
    }

    lcgCheck(100000L, bins, &maximum);
    sampleStatistics(g_case[first].mu, 10000, &mean, &minimum, &depthMaximum);
    transmitDemo(g_case[first].mu, g_case[first].thick);
    batchRunAllCases();

    thickCurveUseDefaultList();
    thickCurveRun(first);
    theoryPrintReport();
    convergenceRun(g_case[first].mu, g_case[first].thick);
    writeResultFiles();
    logPrint();
    return 0;
}

static FILE *openOutput(const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        printf("[M11] Cannot open output file: %s\n", path);
    }
    return file;
}

/*
 * M11: Write the required CSV/TXT files.
 * Return value is the number of successfully written files.
 */
int writeResultFiles(void)
{
    int written = 0;
    int i;
    FILE *file;
    unsigned long bins[10];
    double maximum;
    double expected;

    file = openOutput("transmit_result.csv");
    if (file != NULL) {
        fprintf(file, "thickness_cm,simulated_transmission,"
                      "theoretical_transmission,relative_error,"
                      "transmitted_photons,incident_photons\n");
        for (i = 0; i < g_resultCount && g_curveReady; i++) {
            if (g_result[i].nTransmit == 0) {
                fprintf(file, "%.1f,%.8e,%.8e,,",
                        g_result[i].thick, g_result[i].transRate,
                        g_result[i].theoryRate);
            } else {
                fprintf(file, "%.1f,%.8e,%.8e,%.8e,",
                        g_result[i].thick, g_result[i].transRate,
                        g_result[i].theoryRate, g_result[i].relError);
            }
            fprintf(file, "%ld,%ld\n",
                    g_result[i].nTransmit, g_result[i].nIncident);
        }
        fclose(file);
        written++;
        printf("[M11] Wrote transmit_result.csv (%s)\n",
               g_curveReady ? "thickness scan data" : "header only");
    }

    file = openOutput("converge.csv");
    if (file != NULL) {
        fprintf(file, "batch,photon_num,transmission_rate,adjacent_change\n");
        for (i = 0; i < g_convCount; i++) {
            if (i == 0) {
                fprintf(file, "%d,%ld,%.8e,\n",
                        i + 1, g_convN[i], g_convRate[i]);
            } else {
                fprintf(file, "%d,%ld,%.8e,%.8e\n",
                        i + 1, g_convN[i], g_convRate[i],
                        fabs(g_convRate[i] - g_convRate[i - 1]));
            }
        }
        fclose(file);
        written++;
        printf("[M11] Wrote converge.csv (%d rows)\n", g_convCount);
    }

    file = openOutput("lcg_report.txt");
    if (file != NULL) {
        lcgCheck(100000L, bins, &maximum);
        expected = 10000.0;
        fprintf(file, "D6 LCG REPORT\n");
        fprintf(file, "a=%llu\nc=%llu\nm=%llu\nseed=%llu\nmaxDepth=%.3f\n\n",
                g_lcg.a, g_lcg.c, g_lcg.m,
                g_lcg.initialSeed, g_lcg.maxDepth);
        fprintf(file, "Uniformity check samples=100000 expected=%.0f\n",
                expected);
        for (i = 0; i < 10; i++) {
            fprintf(file, "[%.1f,%.1f): %lu\n",
                    i / 10.0, (i + 1) / 10.0, bins[i]);
        }
        fprintf(file, "maxDeviation=%.6f%%\n", maximum * 100.0);
        fclose(file);
        written++;
        printf("[M11] Wrote lcg_report.txt\n");
    }

    logAdd("WRITE_RESULTS", "CSV/TXT result files written");
    printf("[M11] %d of 3 result files written successfully.\n", written);
    return written;
}

int main(int argc, char **argv)
{
    int autoFlag = 0;
    const char *shieldPath = NULL;
    const char *seedPath = NULL;

    if (argc > 1 && strcmp(argv[1], "--auto") == 0) {
        autoFlag = 1;
        if (argc > 2) {
            shieldPath = argv[2];
        }
        if (argc > 3) {
            seedPath = argv[3];
        }
    } else {
        if (argc > 1) {
            shieldPath = argv[1];
        }
        if (argc > 2) {
            seedPath = argv[2];
        }
    }

    if (shieldPath != NULL) {
        copyPath(gShieldPath, sizeof(gShieldPath), shieldPath);
    }
    if (seedPath != NULL) {
        copyPath(gSeedPath, sizeof(gSeedPath), seedPath);
    }

    if (autoFlag) {
        return autoMode();
    }

    interactiveMode();
    return 0;
}
