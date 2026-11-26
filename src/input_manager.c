#include "input_manager.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LINE_BUFFER_SIZE 256

static bool isHorizontalOrLineSpace(unsigned char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f';
}

static bool equalsIgnoreCaseQuit(const char *start, size_t len) {
    if (len == 1 && (start[0] == 'q' || start[0] == 'Q')) {
        return true;
    }
    if (len == 4) {
        char lower[5];
        for (size_t i = 0; i < 4; i++) {
            lower[i] = (char)tolower((unsigned char)start[i]);
        }
        lower[4] = '\0';
        return strcmp(lower, "quit") == 0;
    }
    return false;
}

static void drainLongLine(FILE *stream) {
    int ch;
    while ((ch = fgetc(stream)) != EOF && ch != '\n') {
        /* Discard remaining characters on an overlong line. */
    }
}

/*
 * Reads one line into buffer. Sets *lineTooLong = true if the line exceeded
 * bufferSize - 1 characters without encountering '\n' or EOF.
 */
static bool readSingleLine(FILE *stream, char *buffer, size_t bufferSize, bool *lineTooLong) {
    if (fgets(buffer, (int)bufferSize, stream) == NULL) {
        *lineTooLong = false;
        return false;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] != '\n' && !feof(stream)) {
        *lineTooLong = true;
        drainLongLine(stream);
    } else {
        *lineTooLong = false;
    }
    return true;
}

ParseResult parseScoreLine(const char *line,
                           bool allowQuit,
                           int32_t *outScore,
                           char *reasonBuf,
                           size_t reasonBufSize) {
    if (line == NULL) {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            snprintf(reasonBuf, reasonBufSize, "NULL input line");
        }
        return PARSE_INVALID_FORMAT;
    }

    const char *p = line;
    while (*p != '\0' && isHorizontalOrLineSpace((unsigned char)*p)) {
        p++;
    }

    if (*p == '\0') {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            snprintf(reasonBuf, reasonBufSize, "Empty or blank line");
        }
        return PARSE_EMPTY;
    }

    const char *endTrim = p + strlen(p);
    while (endTrim > p && isHorizontalOrLineSpace((unsigned char)endTrim[-1])) {
        endTrim--;
    }

    if (allowQuit && equalsIgnoreCaseQuit(p, (size_t)(endTrim - p))) {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            snprintf(reasonBuf, reasonBufSize, "User requested quit");
        }
        return PARSE_QUIT;
    }

    errno = 0;
    char *endptr = NULL;
    long long parsed = strtoll(p, &endptr, 10);

    if (endptr == p) {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            snprintf(reasonBuf, reasonBufSize, "Non-numeric input");
        }
        return PARSE_INVALID_FORMAT;
    }

    /* Check trailing characters after the parsed integer (rejects decimals like 12.5 or "12abc"). */
    const char *trail = endptr;
    while (*trail != '\0' && isHorizontalOrLineSpace((unsigned char)*trail)) {
        trail++;
    }
    if (*trail != '\0') {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            if (*endptr == '.') {
                snprintf(reasonBuf, reasonBufSize, "Decimal value is not allowed (integers only)");
            } else {
                snprintf(reasonBuf, reasonBufSize, "Malformed trailing characters");
            }
        }
        return PARSE_INVALID_FORMAT;
    }

    if (errno == ERANGE || parsed < (long long)INT32_MIN || parsed > (long long)INT32_MAX) {
        if (reasonBuf != NULL && reasonBufSize > 0) {
            snprintf(reasonBuf, reasonBufSize,
                     "Out of signed 32-bit integer range [-2147483648, 2147483647]");
        }
        return PARSE_OUT_OF_RANGE;
    }

    if (outScore != NULL) {
        *outScore = (int32_t)parsed;
    }
    if (reasonBuf != NULL && reasonBufSize > 0) {
        reasonBuf[0] = '\0';
    }
    return PARSE_OK;
}

bool validateScore(const char *line, int32_t *outScore, char *reasonBuf, size_t reasonBufSize) {
    return parseScoreLine(line, false, outScore, reasonBuf, reasonBufSize) == PARSE_OK;
}

StatusCode readManualInputFromStream(MedianEngine *engine, FILE *input, bool interactivePrompt) {
    if (engine == NULL || input == NULL) {
        return STATUS_ERR_NULL;
    }

    char line[INPUT_LINE_BUFFER_SIZE];
    char reason[128];
    char medStr[64];
    bool lineTooLong = false;

    if (interactivePrompt) {
        printf("\n--- Mode 1: Manual Score Entry ---\n");
        printf("Enter one signed 32-bit integer per line (or 'q' to return to main menu).\n");
        printf("Current count: %d / %d\n", getScoreCount(engine), engine->capacity);
    }

    while (1) {
        if (interactivePrompt) {
            printf("Score > ");
            fflush(stdout);
        }

        if (!readSingleLine(input, line, sizeof(line), &lineTooLong)) {
            if (interactivePrompt) {
                printf("\nEnd of input reached. Returning to main menu.\n");
            }
            break;
        }

        if (lineTooLong) {
            printf("[SKIPPED] Input line exceeds %d characters.\n", INPUT_LINE_BUFFER_SIZE - 1);
            continue;
        }

        int32_t score = 0;
        ParseResult pr = parseScoreLine(line, true, &score, reason, sizeof(reason));
        if (pr == PARSE_QUIT) {
            if (interactivePrompt) {
                printf("Returning to main menu.\n");
            }
            break;
        }
        if (pr == PARSE_EMPTY) {
            printf("[SKIPPED] %s.\n", reason);
            continue;
        }
        if (pr != PARSE_OK) {
            printf("[INVALID] %s.\n", reason);
            continue;
        }

        StatusCode rc = insertScore(engine, score);
        if (rc == STATUS_ERR_FULL) {
            printf("[REJECTED] Capacity limit (%d) reached; score %d not inserted.\n",
                   engine->capacity, score);
            continue;
        }
        if (rc != STATUS_OK) {
            printf("[ERROR] Failed to insert score %d (status=%d).\n", score, (int)rc);
            return rc;
        }

        int64_t median2 = 0;
        StatusCode medRc = getMedian(engine, &median2);
        formatMedian(median2, medRc == STATUS_OK, medStr, sizeof(medStr));

        printf("[INSERTED] Score: %d | Count: %d | Running Median: %s | Heaps: lower=%d, upper=%d\n",
               score,
               getScoreCount(engine),
               medStr,
               maxHeapSize(&engine->lowerHeap),
               minHeapSize(&engine->upperHeap));
    }

    return STATUS_OK;
}

StatusCode readManualInput(MedianEngine *engine) {
    return readManualInputFromStream(engine, stdin, true);
}

StatusCode readReplayFile(MedianEngine *engine,
                          const char *path,
                          ReplaySummary *outSummary,
                          bool printPerInsertion) {
    if (engine == NULL || path == NULL) {
        return STATUS_ERR_NULL;
    }

    ReplaySummary summary;
    summary.totalLines = 0;
    summary.insertedCount = 0;
    summary.skippedEmpty = 0;
    summary.skippedInvalid = 0;
    summary.skippedCapacity = 0;
    summary.totalSkipped = 0;

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("[ERROR] Could not open replay file: %s\n", path);
        if (outSummary != NULL) {
            *outSummary = summary;
        }
        return STATUS_ERR_IO;
    }

    char line[INPUT_LINE_BUFFER_SIZE];
    char reason[128];
    char medStr[64];
    bool lineTooLong = false;

    printf("\n--- Mode 2: Replay File (%s) ---\n", path);
    if (printPerInsertion) {
        printf("%-6s %-13s %-7s %-14s\n", "Step", "New Score", "Count", "Running Median");
    }

    while (readSingleLine(fp, line, sizeof(line), &lineTooLong)) {
        summary.totalLines++;

        if (lineTooLong) {
            summary.skippedInvalid++;
            summary.totalSkipped++;
            printf("[SKIPPED] Line %d: Line exceeds maximum length (%d chars).\n",
                   summary.totalLines, INPUT_LINE_BUFFER_SIZE - 1);
            continue;
        }

        int32_t score = 0;
        ParseResult pr = parseScoreLine(line, false, &score, reason, sizeof(reason));
        if (pr == PARSE_EMPTY) {
            summary.skippedEmpty++;
            summary.totalSkipped++;
            printf("[SKIPPED] Line %d: %s.\n", summary.totalLines, reason);
            continue;
        }
        if (pr != PARSE_OK) {
            summary.skippedInvalid++;
            summary.totalSkipped++;
            printf("[SKIPPED] Line %d: %s.\n", summary.totalLines, reason);
            continue;
        }

        StatusCode rc = insertScore(engine, score);
        if (rc == STATUS_ERR_FULL) {
            summary.skippedCapacity++;
            summary.totalSkipped++;
            printf("[REJECTED] Line %d: Maximum score capacity (%d) reached; score %d skipped.\n",
                   summary.totalLines, engine->capacity, score);
            continue;
        }
        if (rc != STATUS_OK) {
            fclose(fp);
            if (outSummary != NULL) {
                *outSummary = summary;
            }
            return rc;
        }

        summary.insertedCount++;

        if (printPerInsertion) {
            int64_t median2 = 0;
            StatusCode medRc = getMedian(engine, &median2);
            formatMedian(median2, medRc == STATUS_OK, medStr, sizeof(medStr));
            printf("%-6d %-13d %-7d %-14s\n",
                   summary.insertedCount, score, getScoreCount(engine), medStr);
        }
    }

    fclose(fp);

    if (summary.totalLines == 0) {
        printf("[INFO] Replay file '%s' is empty (0 lines read).\n", path);
    }

    printf("\nReplay Summary (%s):\n", path);
    printf("  Total lines read:            %d\n", summary.totalLines);
    printf("  Successfully inserted:       %d\n", summary.insertedCount);
    printf("  Skipped entries (total):     %d (empty=%d, invalid=%d, over-capacity=%d)\n",
           summary.totalSkipped, summary.skippedEmpty, summary.skippedInvalid, summary.skippedCapacity);
    printf("  Current scoreboard count:    %d / %d\n", getScoreCount(engine), engine->capacity);

    if (outSummary != NULL) {
        *outSummary = summary;
    }
    return STATUS_OK;
}
