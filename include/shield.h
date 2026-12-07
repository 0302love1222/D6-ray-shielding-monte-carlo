#ifndef SHIELD_H
#define SHIELD_H

#include <stdio.h>

/* ===== Fixed capacities from the course assignment ===== */
#define MAX_CASE      20
#define MAX_THICK     20
#define MAX_N         100000
#define CONV_MAX      32
#define LOG_MAX       128

#define LCG_A         1103515245ULL
#define LCG_C         12345ULL
#define LCG_M         2147483648ULL

#define DEFAULT_N     50000L
#define DEFAULT_SEED  20261003ULL
#define DEFAULT_DEPTH 60.0

/* ===== Shield case ===== */
struct ShieldCase {
    char   caseId[16];
    char   material[16];
    double mu;
    double thick;
    long   photonNum;
    int    valid;
    int    sourceLine;
    int    photonAdjusted;
    char   issue[96];
};

/* ===== Linear congruential generator state ===== */
struct LcgState {
    unsigned long long a;
    unsigned long long c;
    unsigned long long m;
    unsigned long long seed;
    unsigned long long initialSeed;
    double maxDepth;
    long callCount;
};

/* ===== One simulation result ===== */
struct SimResult {
    char   caseId[16];
    double mu;
    double thick;
    long   nIncident;
    long   nTransmit;
    double transRate;
    double theoryRate;
    double relError;
};

/* ===== Operation log ===== */
struct LogItem {
    char op[24];
    char detail[72];
};

/* ===== Global data area ===== */
extern struct ShieldCase g_case[MAX_CASE];
extern int               g_caseCount;
extern int               g_caseValidated;

extern struct LcgState   g_lcg;
extern int               g_seedInit;

extern struct SimResult  g_result[MAX_CASE];
extern int               g_resultCount;

extern double            g_thickList[MAX_THICK];
extern int               g_thickCount;

extern double            g_convRate[CONV_MAX];
extern long              g_convN[CONV_MAX];
extern int               g_convCount;

extern double            g_curveMu;
extern long              g_curveN;
extern int               g_curveReady;

extern struct LogItem    g_log[LOG_MAX];
extern int               g_logCount;

/* ===== M1: ShieldIO.c ===== */
int shieldReadFile(const char *path);
void shieldShowCases(void);

/* ===== M2: ShieldCheck.c ===== */
int shieldValidateAll(void);
int shieldValidCount(void);

/* ===== M3: SeedIO.c ===== */
int seedReadFile(const char *path);
void seedShowConfig(void);

/* ===== M4: Lcg.c ===== */
int lcgInit(void);
void lcgSeed(unsigned long long seed);
unsigned long long lcgNext(void);
double lcgUnit(void);
int lcgCheck(long count, unsigned long bins[10], double *maxDeviation);

/* ===== M5: Sample.c ===== */
double sampleDepth(double mu);
int sampleStatistics(double mu, int count, double *mean,
                     double *minValue, double *maxValue);

/* ===== M6: Transmit.c ===== */
int photonTransmit(double mu, double x);
int photonTransmitByDepth(double mu, double x);
void transmitDemo(double mu, double x);

/* ===== M7: Batch.c ===== */
int batchSimulate(double mu, double x, long photonNum,
                  unsigned long long seed, const char *caseId,
                  int showProgress, struct SimResult *out);
void batchRunAllCases(void);

/* ===== M8: ThickCurve.c ===== */
int thickCurveSetList(const double *values, int count);
void thickCurveUseDefaultList(void);
void thickCurveRun(int caseIndex);

/* ===== M9: Theory.c ===== */
void theoryPrintReport(void);
double theoryHalfValueLayer(double mu);
double theoryTenthValueLayer(double mu);

/* ===== M10: Converge.c ===== */
int convergenceRun(double mu, double x);
void convergencePrintReport(void);

/* ===== M11: Stu_main.c ===== */
int writeResultFiles(void);
void logAdd(const char *op, const char *detail);
void logPrint(void);

/* Shared helpers */
int materialIsAllowed(const char *material);
void trimNewline(char *text);
long parseLongDefault(const char *text, long defaultValue);
double parseDoubleDefault(const char *text, double defaultValue);

#endif
