/**
 * @file timeutil.h
 * @brief Calendar helpers for "YYYY-MM-DD HH:MM" timestamps.
 */
#ifndef TIMEUTIL_H
#define TIMEUTIL_H

#include <stdbool.h>

#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Return true if @p year is a leap year in the Gregorian calendar. */
bool isLeapYear(int year);

/**
 * @brief Number of days in a month.
 * @return Days (28-31), or 0 if @p month is outside 1-12.
 */
int getDaysInMonth(int year, int month);

/**
 * @brief Validate a timestamp and convert it to minutes since 2000-01-01 00:00.
 *
 * @param[in]  timestamp Text in the form "YYYY-MM-DD HH:MM".
 * @param[out] minutes   Receives the minute count on success.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_TIMESTAMP.
 */
Status_t timestampToMinutes(const char *timestamp, long *minutes);

#ifdef __cplusplus
}
#endif

#endif /* TIMEUTIL_H */
