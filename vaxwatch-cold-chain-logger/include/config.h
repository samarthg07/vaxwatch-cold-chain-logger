/**
 * @file config.h
 * @brief Project-wide constants for the VaxWatch cold-chain logger.
 *
 * Every limit and clinical threshold used by the program is named here so
 * that no module contains unexplained numeric values.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Text-field sizes (characters, excluding the terminating '\0') ---- */
#define FRIDGE_ID_MIN_LEN        4
#define FRIDGE_ID_MAX_LEN        10
#define FRIDGE_ID_BUFFER_SIZE    (FRIDGE_ID_MAX_LEN + 1)

#define TIMESTAMP_LEN            16   /* "YYYY-MM-DD HH:MM" */
#define TIMESTAMP_BUFFER_SIZE    (TIMESTAMP_LEN + 1)
#define TIMESTAMP_MIN_YEAR       2000
#define TIMESTAMP_MAX_YEAR       2099

#define RECORDER_NAME_MAX_LEN    30
#define RECORDER_NAME_BUFFER_SIZE (RECORDER_NAME_MAX_LEN + 1)

/* ---- Storage limits ---- */
#define MAX_READINGS             500

/* ---- Sensor limits (degrees Celsius) ---- */
#define SENSOR_MIN_C             (-50.0)
#define SENSOR_MAX_C             50.0

/* ---- Vaccine storage thresholds (degrees Celsius) ----
 * Most refrigerated vaccines must be stored between 2 C and 8 C.
 * Readings that are in range but close to a limit raise a WARNING. */
#define SAFE_MIN_C               2.0
#define SAFE_MAX_C               8.0
#define WARNING_MARGIN_C         0.5
#define FREEZE_POINT_C           0.0

/* A continuous excursion longer than this is treated as unsafe stock. */
#define EXCURSION_LIMIT_MINUTES  30

/* ---- Input handling ---- */
#define LINE_BUFFER_SIZE         128
#define MAX_INPUT_ATTEMPTS       3

/* ---- Default file locations (relative paths only) ---- */
#define DEFAULT_DATA_FILE        "data/readings.txt"
#define REPORT_FILE_PATH         "data/fridge_report.txt"

#endif /* CONFIG_H */
