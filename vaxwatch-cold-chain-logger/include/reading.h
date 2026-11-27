/**
 * @file reading.h
 * @brief Temperature-reading data model and the in-memory reading store.
 *
 * The store keeps readings sorted by fridge ID and then by timestamp, so all
 * readings of one fridge are contiguous and in time order.
 */
#ifndef READING_H
#define READING_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Classification of a single temperature reading. */
typedef enum
{
    TEMP_STATUS_NORMAL = 0,
    TEMP_STATUS_WARNING,
    TEMP_STATUS_COLD_EXCURSION,
    TEMP_STATUS_HOT_EXCURSION,
    TEMP_STATUS_FREEZE_RISK,
    TEMP_STATUS_COUNT
} TempStatus_t;

/** One temperature measurement taken from a vaccine refrigerator. */
typedef struct
{
    char fridgeId[FRIDGE_ID_BUFFER_SIZE];
    char timestamp[TIMESTAMP_BUFFER_SIZE];
    double temperatureC;
    char recordedBy[RECORDER_NAME_BUFFER_SIZE];
    TempStatus_t status;
} Reading_t;

/** Fixed-capacity collection of readings. */
typedef struct
{
    Reading_t items[MAX_READINGS];
    size_t count;
} ReadingStore_t;

/** @brief Make @p store empty. Does nothing if @p store is NULL. */
void initReadingStore(ReadingStore_t *store);

/**
 * @brief Classify a temperature using the 2-8 C vaccine storage rules.
 *
 * Below 0.0: freeze risk. 0.0 to below 2.0: cold excursion. 2.0 to below 2.5
 * and above 7.5 up to 8.0: warning. 2.5 to 7.5: normal. Above 8.0: hot excursion.
 */
TempStatus_t classifyTemperature(double temperatureC);

/** @brief Text label for a status, e.g. "HOT EXCURSION". Never NULL. */
const char *tempStatusToString(TempStatus_t status);

/** @brief True for cold excursion, hot excursion and freeze risk. */
bool isExcursionStatus(TempStatus_t status);

/**
 * @brief Validate the fields and fill a Reading_t, including its status.
 * @return STATUS_SUCCESS or the first validation error found.
 */
Status_t buildReading(const char *fridgeId, const char *timestamp, double temperatureC,
                      const char *recordedBy, Reading_t *reading);

/**
 * @brief Insert a built reading in sorted position.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_DUPLICATE or
 *         STATUS_ERR_STORE_FULL.
 */
Status_t insertReading(ReadingStore_t *store, const Reading_t *reading);

/** @brief Validate the fields, then build and insert a reading. */
Status_t addReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp,
                    double temperatureC, const char *recordedBy);

/**
 * @brief Find the index of the reading with the given fridge ID and timestamp.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_NOT_FOUND.
 */
Status_t findReadingIndex(const ReadingStore_t *store, const char *fridgeId,
                          const char *timestamp, size_t *index);

/** @brief Replace the temperature of an existing reading and re-classify it. */
Status_t correctReadingTemperature(ReadingStore_t *store, const char *fridgeId,
                                   const char *timestamp, double newTemperatureC);

/** @brief Remove a reading; later readings shift down by one position. */
Status_t deleteReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp);

/**
 * @brief Locate the contiguous block of readings belonging to one fridge.
 *
 * @param[out] start Index of the fridge's first reading.
 * @param[out] count Number of readings of that fridge.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_EMPTY or
 *         STATUS_ERR_NOT_FOUND.
 */
Status_t getFridgeRange(const ReadingStore_t *store, const char *fridgeId,
                        size_t *start, size_t *count);

/** @brief Number of different fridges in the store (0 if @p store is NULL). */
size_t countFridges(const ReadingStore_t *store);

/** @brief Number of readings with the given status (0 if arguments are invalid). */
size_t countReadingsByStatus(const ReadingStore_t *store, TempStatus_t status);

#ifdef __cplusplus
}
#endif

#endif /* READING_H */
