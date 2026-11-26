#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "benchmark.h"
#include "common.h"
#include "input_manager.h"
#include "median_engine.h"
#include "output.h"
#include "validate.h"

/*
 * Reads one line safely from stdin, strips leading/trailing whitespace,
 * and drains any excess characters if the input exceeded bufferSize - 1.
 */
static bool readCleanMenuLine(char *buffer, size_t bufferSize) {
    if (fgets(buffer, (int)bufferSize, stdin) == NULL) {
        return false;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] != '\n' && !feof(stdin)) {
        int ch;
        while ((ch = fgetc(stdin)) != EOF && ch != '\n') {
            /* Discard overlong input tail so next prompt stays clean. */
        }
    }

    while (len > 0 && isspace((unsigned char)buffer[len - 1])) {
        buffer[--len] = '\0';
    }

    size_t start = 0;
    while (buffer[start] != '\0' && isspace((unsigned char)buffer[start])) {
        start++;
    }
    if (start > 0) {
        memmove(buffer, buffer + start, len - start + 1);
    }
    return true;
}

static void runPythonGraphsOption(void) {
    static const char *const candidates[] = {"python", "py -3", "python3"};
    const char *selected = NULL;

    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        char checkCmd[128];
#ifdef _WIN32
        snprintf(checkCmd, sizeof(checkCmd), "%s -c \"import matplotlib\" >nul 2>&1", candidates[i]);
#else
        snprintf(checkCmd, sizeof(checkCmd), "%s -c \"import matplotlib\" >/dev/null 2>&1", candidates[i]);
#endif
        if (system(checkCmd) == 0) {
            selected = candidates[i];
            break;
        }
    }

    if (selected == NULL) {
        printf("[UNAVAILABLE] Python with Matplotlib was not found on PATH.\n");
        printf("  To generate graphs manually once CSVs are exported, run:\n");
        printf("  python visualization/graphs.py\n");
        return;
    }

    char runCmd[128];
    snprintf(runCmd, sizeof(runCmd), "%s visualization/graphs.py", selected);
    int rc = system(runCmd);
    if (rc != 0) {
        printf("[ERROR] Graph generation script exited with code %d.\n", rc);
    }
}

static int runCliBenchmarkMode(int argc, char **argv) {
    BenchmarkConfig cfg = getDefaultBenchmarkConfig();
    const char *csvPath = DEFAULT_BENCHMARK_CSV;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--bench") == 0) {
            continue;
        } else if (strcmp(argv[i], "--trials") == 0 && i + 1 < argc) {
            long val = strtol(argv[++i], NULL, 10);
            if (val <= 0 || val > 100) {
                fprintf(stderr, "[ERROR] Invalid --trials value.\n");
                return 1;
            }
            cfg.trials = (int)val;
        } else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            double val = strtod(argv[++i], NULL);
            if (val < 0.0) {
                fprintf(stderr, "[ERROR] Invalid --timeout value.\n");
                return 1;
            }
            cfg.baselineTimeoutSec = val;
        } else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) {
            csvPath = argv[++i];
        } else {
            fprintf(stderr, "[ERROR] Unknown argument: %s\n", argv[i]);
            return 1;
        }
    }

    StatusCode rc = runBenchmarkSuite(&cfg, csvPath);
    return (rc == STATUS_OK) ? 0 : 1;
}

/*
 * Phase 11 Integrated Application:
 * Unifies Manual Entry, Replay File, Live Scoreboard, Running Median History,
 * Complete Score Table, Dual-Algorithm Correctness Tests, Benchmarks,
 * CSV Exports, Python/Matplotlib Visualization, and Reset.
 */
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--bench") == 0) {
            return runCliBenchmarkMode(argc, argv);
        }
    }

    MedianEngine engine;
    if (initMedianEngine(&engine, MAX_SCORE_CAPACITY, true) != STATUS_OK) {
        fprintf(stderr, "Failed to initialize median engine.\n");
        return 1;
    }

    char line[256];
    char medStr[64];

    printf("============================================================\n");
    printf("  The Scoreboard That Couldn't Keep Up\n");
    printf("  Live Score Statistics System - Incremental Median Tracker\n");
    printf("============================================================\n");

    while (1) {
        int64_t med2 = 0;
        StatusCode medRc = getMedian(&engine, &med2);
        formatMedian(med2, medRc == STATUS_OK, medStr, sizeof(medStr));

        printf("\n[Scoreboard] Count: %d / %d | Current Median: %s\n",
               getScoreCount(&engine), engine.capacity, medStr);
        printf(" 1. Manual entry\n");
        printf(" 2. Replay file\n");
        printf(" 3. Current scoreboard\n");
        printf(" 4. Running median history\n");
        printf(" 5. Complete score table\n");
        printf(" 6. Correctness tests\n");
        printf(" 7. Performance benchmarks\n");
        printf(" 8. Export CSV files\n");
        printf(" 9. Generate Python graphs\n");
        printf("10. Reset scoreboard\n");
        printf(" 0. Exit\n");
        printf("Choice > ");
        fflush(stdout);

        if (!readCleanMenuLine(line, sizeof(line))) {
            printf("\nEnd of input. Exiting.\n");
            break;
        }
        if (line[0] == '\0') {
            printf("[INFO] Empty selection. Please enter a choice from 0 to 10.\n");
            continue;
        }

        if (strcmp(line, "1") == 0) {
            readManualInput(&engine);
        } else if (strcmp(line, "2") == 0) {
            char path[256];
            printf("Enter replay file path (e.g. data/valid_replay.txt): ");
            fflush(stdout);
            if (!readCleanMenuLine(path, sizeof(path))) {
                printf("\nEnd of input.\n");
                break;
            }
            if (path[0] != '\0') {
                ReplaySummary summary;
                readReplayFile(&engine, path, &summary, true);
            } else {
                printf("[ERROR] File path cannot be empty.\n");
            }
        } else if (strcmp(line, "3") == 0) {
            displayLiveScoreboard(&engine);
        } else if (strcmp(line, "4") == 0) {
            displayMedianHistory(&engine);
        } else if (strcmp(line, "5") == 0) {
            displayScoreTable(&engine);
        } else if (strcmp(line, "6") == 0) {
            runIntegratedCorrectnessTests();
        } else if (strcmp(line, "7") == 0) {
            BenchmarkConfig cfg = getDefaultBenchmarkConfig();
            StatusCode rc = runBenchmarkSuite(&cfg, DEFAULT_BENCHMARK_CSV);
            if (rc != STATUS_OK) {
                printf("[WARN] Benchmark suite finished with status=%d.\n", (int)rc);
            }
        } else if (strcmp(line, "8") == 0) {
            StatusCode rc = exportScoreboardCSVs(&engine,
                                                 DEFAULT_INPUT_SCORES_CSV,
                                                 DEFAULT_RUNNING_MEDIANS_CSV);
            if (rc == STATUS_OK) {
                rc = exportMedianHistoryCSV(&engine, DEFAULT_MEDIAN_HISTORY_CSV);
            }
            if (rc == STATUS_OK) {
                printf("[EXPORTED] %s, %s, and %s written (%d records).\n",
                       DEFAULT_INPUT_SCORES_CSV,
                       DEFAULT_MEDIAN_HISTORY_CSV,
                       DEFAULT_RUNNING_MEDIANS_CSV,
                       getScoreCount(&engine));
            } else {
                printf("[ERROR] CSV export failed (status=%d).\n", (int)rc);
            }
        } else if (strcmp(line, "9") == 0) {
            runPythonGraphsOption();
        } else if (strcmp(line, "10") == 0) {
            resetEngine(&engine);
            printf("[INFO] Scoreboard reset (0 scores).\n");
        } else if (strcmp(line, "0") == 0) {
            printf("Goodbye!\n");
            break;
        } else {
            printf("[INVALID] Unknown selection '%s'. Please enter a number from 0 to 10.\n", line);
        }
    }

    freeMedianEngine(&engine);
    return 0;
}
