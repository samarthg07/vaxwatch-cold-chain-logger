/**
 * @file file_handler.h
 * @brief Loading and saving readings in a pipe-delimited text file.
 *
 * Line format: FRIDGE_ID|YYYY-MM-DD HH:MM|temperature|recorded by
 * Blank lines and lines beginning with '#' are ignored. The status of each
 * reading is recomputed on load and is not stored in the file.
 */
#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#include "reading.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Parse and validate one data line.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_FILE_FORMAT
 *         (wrong number of fields) or the validation error of a field.
 */
Status_t parseReadingLine(const char *line, Reading_t *reading);

/**
 * @brief Load readings from a file into the store.
 *
 * Invalid, duplicate or surplus lines are skipped and counted.
 *
 * @param[out] loadedCount  Lines added to the store.
 * @param[out] skippedCount Data lines rejected.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_FILE_OPEN or
 *         STATUS_ERR_FILE_IO.
 */
Status_t loadReadingsFromFile(const char *path, ReadingStore_t *store,
                              size_t *loadedCount, size_t *skippedCount);

/**
 * @brief Save all readings. Data is written to "<path>.tmp" first and then
 *        renamed, so a failed save never destroys the previous file.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER, STATUS_ERR_INVALID_ARGUMENT,
 *         STATUS_ERR_FILE_OPEN or STATUS_ERR_FILE_IO.
 */
Status_t saveReadingsToFile(const char *path, const ReadingStore_t *store);

#ifdef __cplusplus
}
#endif

#endif /* FILE_HANDLER_H */
