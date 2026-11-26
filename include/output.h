#ifndef OUTPUT_H
#define OUTPUT_H

#include "median_engine.h"

/* Default CSV export paths inside output/. */
#define DEFAULT_INPUT_SCORES_CSV "output/input_scores.csv"
#define DEFAULT_MEDIAN_HISTORY_CSV "output/median_history.csv"
#define DEFAULT_RUNNING_MEDIANS_CSV "output/running_medians.csv"

/*
 * Displays the live scoreboard state: latest incoming score, total successful
 * scores, current median, lower/upper heap sizes, and both heap roots when non-empty.
 */
void displayLiveScoreboard(const MedianEngine *engine);

/*
 * Displays the running median table directly from recorded medianHistory:
 *   Step | Score | Count | Median
 * Never sorts or recalculates previous medians. Handles empty history safely.
 */
void displayScoreTable(const MedianEngine *engine);

/* Displays a summary header followed by the complete running median history table. */
void displayMedianHistory(const MedianEngine *engine);

/* Exports recorded scores in insertion order as CSV (insertion_number,score). */
StatusCode exportInputScoresCSV(const MedianEngine *engine, const char *path);

/* Exports exact running medians in insertion order as CSV (insertion_number,incoming_score,running_median,total_count). */
StatusCode exportMedianHistoryCSV(const MedianEngine *engine, const char *path);

/* Exports exact running medians in insertion order as CSV (Insertion,Score,Count,Median). */
StatusCode exportRunningMediansCSV(const MedianEngine *engine, const char *path);

/* Convenience helper exporting both input_scores.csv and running_medians.csv. */
StatusCode exportScoreboardCSVs(const MedianEngine *engine,
                                const char *inputCsvPath,
                                const char *medianCsvPath);

#endif /* OUTPUT_H */
