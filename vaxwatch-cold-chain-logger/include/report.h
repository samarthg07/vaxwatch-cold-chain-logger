/**
 * @file report.h
 * @brief Statistics, excursion analysis, stock advice and report output.
 */
#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>

#include "reading.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Recommended action for the vaccines stored in a fridge. */
typedef enum
{
    ADVICE_SAFE = 0,
    ADVICE_REVIEW,
    ADVICE_QUARANTINE
} StockAdvice_t;

/** Computed results for one fridge. */
typedef struct
{
    char fridgeId[FRIDGE_ID_BUFFER_SIZE];
    size_t totalReadings;
    size_t statusCounts[TEMP_STATUS_COUNT];
    double minTempC;
    double maxTempC;
    double avgTempC;
    long longestExcursionMinutes;
    StockAdvice_t advice;
} FridgeSummary_t;

/**
 * @brief Compute minimum, maximum and average temperature.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_EMPTY.
 */
Status_t calculateTemperatureStats(const Reading_t *readings, size_t count,
                                   double *minTempC, double *maxTempC, double *avgTempC);

/**
 * @brief Find the longest continuous excursion in time-ordered readings of one fridge.
 *
 * An excursion starts at the first out-of-range reading and is assumed to last
 * until the next in-range reading (a conservative estimate). If the data ends
 * while still out of range, it lasts until the last reading.
 *
 * @param[out] minutes Longest excursion in minutes (0 if none).
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_EMPTY or
 *         STATUS_ERR_INVALID_TIMESTAMP.
 */
Status_t calculateLongestExcursionMinutes(const Reading_t *readings, size_t count, long *minutes);

/**
 * @brief Decide what to do with the stock.
 *
 * Quarantine if any freeze risk exists or the longest excursion exceeds
 * EXCURSION_LIMIT_MINUTES; review if any warning or shorter excursion exists;
 * otherwise safe.
 */
StockAdvice_t determineStockAdvice(size_t freezeCount, size_t excursionCount,
                                   size_t warningCount, long longestExcursionMinutes);

/** @brief Text for an advice value. Never NULL. */
const char *stockAdviceToString(StockAdvice_t advice);

/**
 * @brief Build the summary of one fridge from the store.
 * @return STATUS_SUCCESS or an error from getFridgeRange() / the calculations.
 */
Status_t buildFridgeSummary(const ReadingStore_t *store, const char *fridgeId,
                            FridgeSummary_t *summary);

/** @brief Print one summary to @p out. */
Status_t printFridgeSummary(const FridgeSummary_t *summary, FILE *out);

/** @brief Print the summary of every fridge in the store. STATUS_ERR_EMPTY if no data. */
Status_t writeAllSummaries(const ReadingStore_t *store, FILE *out);

/** @brief Print every reading that is not NORMAL. STATUS_ERR_EMPTY if no data. */
Status_t writeAlertList(const ReadingStore_t *store, FILE *out);

/** @brief Write the full report (summaries and alerts) to a text file. */
Status_t exportReportToFile(const ReadingStore_t *store, const char *path);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_H */
