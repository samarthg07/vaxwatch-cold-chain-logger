/**
 * @file validation.h
 * @brief Input validation and safe text-to-number parsing.
 *
 * Validators never modify their input and never write to the console, so they
 * can be tested without user interaction.
 */
#ifndef VALIDATION_H
#define VALIDATION_H

#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Validate a fridge identifier.
 *
 * Rules: 4-10 characters, A-Z / 0-9 / '-', first character must be a letter.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_FRIDGE_ID.
 */
Status_t validateFridgeId(const char *fridgeId);

/**
 * @brief Validate a temperature against the sensor range (-50.0 to 50.0 C).
 * @return STATUS_SUCCESS or STATUS_ERR_INVALID_TEMPERATURE (also for NaN).
 */
Status_t validateTemperature(double temperatureC);

/**
 * @brief Validate a "YYYY-MM-DD HH:MM" timestamp, including calendar rules.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_TIMESTAMP.
 */
Status_t validateTimestamp(const char *timestamp);

/**
 * @brief Validate the name of the person recording a reading.
 *
 * Rules: 1-30 characters; letters, spaces, '.' and '-' only; must start with
 * a letter. The '|' character is excluded because it is the file delimiter.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_NAME.
 */
Status_t validateRecorderName(const char *name);

/**
 * @brief Convert menu text such as "3" to an integer within a range.
 *
 * @param[in]  text      Text typed by the user (trailing whitespace allowed).
 * @param[in]  minChoice Smallest accepted value.
 * @param[in]  maxChoice Largest accepted value.
 * @param[out] choice    Receives the parsed value on success.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_CHOICE.
 */
Status_t parseMenuChoice(const char *text, int minChoice, int maxChoice, int *choice);

/**
 * @brief Convert text such as "4.5" to a temperature value.
 *
 * Only checks that the whole text is a finite number; use
 * validateTemperature() to check the sensor range.
 * @return STATUS_SUCCESS, STATUS_ERR_NULL_POINTER or STATUS_ERR_INVALID_TEMPERATURE.
 */
Status_t parseTemperature(const char *text, double *temperatureC);

#ifdef __cplusplus
}
#endif

#endif /* VALIDATION_H */
