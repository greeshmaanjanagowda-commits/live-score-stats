#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Maximum number of valid scores supported by the scoreboard engine.
 * Both heaps combined (and the median history) support up to 100,000 scores.
 */
#define MAX_SCORE_CAPACITY 100000

/*
 * Shared status codes returned across modules so errors are handled cleanly
 * without crashing or silently corrupting state.
 */
typedef enum {
    STATUS_OK = 0,
    STATUS_ERR_NULL = -1,
    STATUS_ERR_ALLOC = -2,
    STATUS_ERR_FULL = -3,
    STATUS_ERR_EMPTY = -4,
    STATUS_ERR_INVALID = -5,
    STATUS_ERR_IO = -6,
    STATUS_ERR_INVARIANT = -7
} StatusCode;

#endif /* COMMON_H */
