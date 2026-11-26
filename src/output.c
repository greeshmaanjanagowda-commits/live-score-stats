#include "output.h"
#include <stdio.h>

void displayLiveScoreboard(const MedianEngine *engine) {
    if (engine == NULL) {
        printf("[ERROR] Scoreboard engine is NULL.\n");
        return;
    }

    char medStr[64];
    int64_t median2 = 0;
    StatusCode medRc = getMedian(engine, &median2);
    formatMedian(median2, medRc == STATUS_OK, medStr, sizeof(medStr));

    int lowerSize = maxHeapSize(&engine->lowerHeap);
    int upperSize = minHeapSize(&engine->upperHeap);

    printf("\n==================== LIVE SCOREBOARD ====================\n");
    if (engine->hasLatestScore) {
        printf("  Latest Score     : %lld\n", (long long)engine->latestScore);
    } else {
        printf("  Latest Score     : NONE\n");
    }
    printf("  Total Scores     : %d / %d\n", getScoreCount(engine), engine->capacity);
    printf("  Current Median   : %s\n", medStr);
    printf("  Lower Heap Size  : %d\n", lowerSize);
    printf("  Upper Heap Size  : %d\n", upperSize);

    if (lowerSize > 0) {
        int32_t lowerRoot = 0;
        if (maxHeapPeek(&engine->lowerHeap, &lowerRoot) == STATUS_OK) {
            printf("  Lower Heap Root  : %lld\n", (long long)lowerRoot);
        }
    } else {
        printf("  Lower Heap Root  : EMPTY\n");
    }

    if (upperSize > 0) {
        int32_t upperRoot = 0;
        if (minHeapPeek(&engine->upperHeap, &upperRoot) == STATUS_OK) {
            printf("  Upper Heap Root  : %lld\n", (long long)upperRoot);
        }
    } else {
        printf("  Upper Heap Root  : EMPTY\n");
    }
    printf("=========================================================\n");
}

void displayScoreTable(const MedianEngine *engine) {
    if (engine == NULL) {
        printf("[ERROR] Cannot display score table: engine is NULL.\n");
        return;
    }
    if (engine->count <= 0 || engine->historyCount <= 0) {
        printf("\n[INFO] Score history is empty (0 scores recorded).\n");
        return;
    }

    int rows = engine->count < engine->historyCount ? engine->count : engine->historyCount;
    char medStr[64];

    printf("\nStep | Score | Count | Median\n");
    printf("-----+-------+-------+--------\n");
    for (int i = 0; i < rows; i++) {
        formatMedian(engine->medianHistory[i], true, medStr, sizeof(medStr));
        printf("%-4d | %-11lld | %-5d | %s\n",
               i + 1,
               (long long)engine->scores[i],
               i + 1,
               medStr);
    }
}

void displayMedianHistory(const MedianEngine *engine) {
    if (engine == NULL) {
        printf("[ERROR] Cannot display median history: engine is NULL.\n");
        return;
    }

    printf("\n--- Complete Running Median History (%d entries) ---\n",
           engine->historyCount);
    displayScoreTable(engine);
}

StatusCode exportInputScoresCSV(const MedianEngine *engine, const char *path) {
    if (engine == NULL || path == NULL || path[0] == '\0') {
        return STATUS_ERR_NULL;
    }
    if (engine->count > 0 && engine->scores == NULL) {
        return STATUS_ERR_NULL;
    }

    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return STATUS_ERR_IO;
    }

    if (fprintf(fp, "insertion_number,score\n") < 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }

    for (int i = 0; i < engine->count; i++) {
        if (fprintf(fp, "%d,%lld\n", i + 1, (long long)engine->scores[i]) < 0) {
            fclose(fp);
            return STATUS_ERR_IO;
        }
    }

    if (ferror(fp) != 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }
    if (fclose(fp) != 0) {
        return STATUS_ERR_IO;
    }

    return STATUS_OK;
}

StatusCode exportMedianHistoryCSV(const MedianEngine *engine, const char *path) {
    if (engine == NULL || path == NULL || path[0] == '\0') {
        return STATUS_ERR_NULL;
    }
    if (engine->count > 0 &&
        (engine->scores == NULL || engine->medianHistory == NULL ||
         engine->historyCount < engine->count)) {
        return STATUS_ERR_NULL;
    }

    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return STATUS_ERR_IO;
    }

    if (fprintf(fp, "insertion_number,incoming_score,running_median,total_count\n") < 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }

    char medStr[64];
    for (int i = 0; i < engine->count; i++) {
        formatMedian(engine->medianHistory[i], true, medStr, sizeof(medStr));
        if (fprintf(fp, "%d,%lld,%s,%d\n",
                    i + 1,
                    (long long)engine->scores[i],
                    medStr,
                    i + 1) < 0) {
            fclose(fp);
            return STATUS_ERR_IO;
        }
    }

    if (ferror(fp) != 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }
    if (fclose(fp) != 0) {
        return STATUS_ERR_IO;
    }

    return STATUS_OK;
}

StatusCode exportRunningMediansCSV(const MedianEngine *engine, const char *path) {
    if (engine == NULL || path == NULL || path[0] == '\0') {
        return STATUS_ERR_NULL;
    }
    if (engine->count > 0 &&
        (engine->scores == NULL || engine->medianHistory == NULL ||
         engine->historyCount < engine->count)) {
        return STATUS_ERR_NULL;
    }

    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return STATUS_ERR_IO;
    }

    if (fprintf(fp, "Insertion,Score,Count,Median\n") < 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }

    char medStr[64];
    for (int i = 0; i < engine->count; i++) {
        formatMedian(engine->medianHistory[i], true, medStr, sizeof(medStr));
        if (fprintf(fp, "%d,%lld,%d,%s\n",
                    i + 1,
                    (long long)engine->scores[i],
                    i + 1,
                    medStr) < 0) {
            fclose(fp);
            return STATUS_ERR_IO;
        }
    }

    if (ferror(fp) != 0) {
        fclose(fp);
        return STATUS_ERR_IO;
    }
    if (fclose(fp) != 0) {
        return STATUS_ERR_IO;
    }

    return STATUS_OK;
}

StatusCode exportScoreboardCSVs(const MedianEngine *engine,
                                const char *inputCsvPath,
                                const char *medianCsvPath) {
    StatusCode rc = exportInputScoresCSV(engine, inputCsvPath);
    if (rc != STATUS_OK) {
        return rc;
    }
    return exportRunningMediansCSV(engine, medianCsvPath);
}
