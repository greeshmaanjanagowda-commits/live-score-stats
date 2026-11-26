#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include <stdio.h>
#include "median_engine.h"

/* Result classification for single-line score validation. */
typedef enum {
    PARSE_OK = 0,
    PARSE_EMPTY = 1,
    PARSE_QUIT = 2,
    PARSE_INVALID_FORMAT = 3,
    PARSE_OUT_OF_RANGE = 4,
    PARSE_LINE_TOO_LONG = 5
} ParseResult;

/* Summary statistics produced by readReplayFile(). */
typedef struct {
    int totalLines;
    int insertedCount;
    int skippedEmpty;
    int skippedInvalid;
    int skippedCapacity;
    int totalSkipped;
} ReplaySummary;

/*
 * Validates a single text line as a signed 32-bit integer in [-2147483648, 2147483647].
 * Uses strtoll(), errno, and endptr; rejects decimals, trailing text, empty lines,
 * and out-of-range values. Writes an explanation to reasonBuf on non-PARSE_OK results.
 */
ParseResult parseScoreLine(const char *line,
                           bool allowQuit,
                           int32_t *outScore,
                           char *reasonBuf,
                           size_t reasonBufSize);

/* Convenience boolean wrapper for callers checking strict numeric validity. */
bool validateScore(const char *line, int32_t *outScore, char *reasonBuf, size_t reasonBufSize);

/* Interactive Mode 1: reads manual scores from stdin until user quits or EOF. */
StatusCode readManualInput(MedianEngine *engine);

/* Stream-parameterized Mode 1 helper enabling deterministic automated testing. */
StatusCode readManualInputFromStream(MedianEngine *engine, FILE *input, bool interactivePrompt);

/*
 * Mode 2: reads scores sequentially from a text file (one signed integer per line),
 * inserting each valid score immediately without sorting or preloading.
 */
StatusCode readReplayFile(MedianEngine *engine,
                          const char *path,
                          ReplaySummary *outSummary,
                          bool printPerInsertion);

#endif /* INPUT_MANAGER_H */
