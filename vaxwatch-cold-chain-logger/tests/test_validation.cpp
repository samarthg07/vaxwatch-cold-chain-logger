/* Unit tests for validation.c and timeutil.c (UT-01 to UT-19). */
#include <gtest/gtest.h>

#include <cmath>
#include <string>

extern "C" {
#include "timeutil.h"
#include "validation.h"
}

/* UT-01 */
TEST(FridgeIdValidation, AcceptsTypicalId)
{
    EXPECT_EQ(validateFridgeId("FR-001"), STATUS_SUCCESS);
    EXPECT_EQ(validateFridgeId("WARD3-FR2"), STATUS_SUCCESS);
}

/* UT-02 */
TEST(FridgeIdValidation, RejectsEmptyText)
{
    EXPECT_EQ(validateFridgeId(""), STATUS_ERR_INVALID_FRIDGE_ID);
}

/* UT-03 */
TEST(FridgeIdValidation, MinimumLengthBoundary)
{
    EXPECT_EQ(validateFridgeId("FR-1"), STATUS_SUCCESS);
    EXPECT_EQ(validateFridgeId("FR1"), STATUS_ERR_INVALID_FRIDGE_ID);
}

/* UT-04 */
TEST(FridgeIdValidation, MaximumLengthBoundary)
{
    EXPECT_EQ(validateFridgeId("ABCDEFGH-1"), STATUS_SUCCESS);
    EXPECT_EQ(validateFridgeId("ABCDEFGH-12"), STATUS_ERR_INVALID_FRIDGE_ID);
}

/* UT-05 */
TEST(FridgeIdValidation, RejectsIllegalCharacters)
{
    EXPECT_EQ(validateFridgeId("fr-001"), STATUS_ERR_INVALID_FRIDGE_ID);
    EXPECT_EQ(validateFridgeId("1FR-001"), STATUS_ERR_INVALID_FRIDGE_ID);
    EXPECT_EQ(validateFridgeId("FR 001"), STATUS_ERR_INVALID_FRIDGE_ID);
    EXPECT_EQ(validateFridgeId("FR|001"), STATUS_ERR_INVALID_FRIDGE_ID);
}

/* UT-06 */
TEST(FridgeIdValidation, NullPointerIsReported)
{
    EXPECT_EQ(validateFridgeId(NULL), STATUS_ERR_NULL_POINTER);
}

/* UT-07 */
TEST(TemperatureValidation, SensorRangeBoundaries)
{
    EXPECT_EQ(validateTemperature(-50.0), STATUS_SUCCESS);
    EXPECT_EQ(validateTemperature(50.0), STATUS_SUCCESS);
    EXPECT_EQ(validateTemperature(-50.1), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(validateTemperature(50.1), STATUS_ERR_INVALID_TEMPERATURE);
}

/* UT-08 */
TEST(TemperatureValidation, RejectsNotANumber)
{
    EXPECT_EQ(validateTemperature(std::nan("")), STATUS_ERR_INVALID_TEMPERATURE);
}

/* UT-09 */
TEST(TimestampValidation, AcceptsLeapDay)
{
    EXPECT_EQ(validateTimestamp("2024-02-29 10:30"), STATUS_SUCCESS);
}

/* UT-10 */
TEST(TimestampValidation, RejectsFebruary29InNonLeapYear)
{
    EXPECT_EQ(validateTimestamp("2023-02-29 10:30"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp("2100-02-29 10:30"), STATUS_ERR_INVALID_TIMESTAMP);
}

/* UT-11 */
TEST(TimestampValidation, HourAndMinuteBoundaries)
{
    EXPECT_EQ(validateTimestamp("2025-01-01 00:00"), STATUS_SUCCESS);
    EXPECT_EQ(validateTimestamp("2025-01-01 23:59"), STATUS_SUCCESS);
    EXPECT_EQ(validateTimestamp("2025-01-01 24:00"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp("2025-01-01 12:60"), STATUS_ERR_INVALID_TIMESTAMP);
}

/* UT-12 */
TEST(TimestampValidation, RejectsBadFormats)
{
    EXPECT_EQ(validateTimestamp(""), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp("2025-1-1 10:00"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp("2025/01/01 10:00"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp("1999-12-31 10:00"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(validateTimestamp(NULL), STATUS_ERR_NULL_POINTER);
}

/* UT-13 */
TEST(RecorderNameValidation, AcceptsAndRejectsNames)
{
    EXPECT_EQ(validateRecorderName("Nurse A. Rao"), STATUS_SUCCESS);
    EXPECT_EQ(validateRecorderName(""), STATUS_ERR_INVALID_NAME);
    EXPECT_EQ(validateRecorderName("A|B"), STATUS_ERR_INVALID_NAME);
    EXPECT_EQ(validateRecorderName("9Nurse"), STATUS_ERR_INVALID_NAME);
}

/* UT-14 */
TEST(RecorderNameValidation, MaximumLengthBoundary)
{
    EXPECT_EQ(validateRecorderName(std::string(30, 'A').c_str()), STATUS_SUCCESS);
    EXPECT_EQ(validateRecorderName(std::string(31, 'A').c_str()), STATUS_ERR_INVALID_NAME);
}

/* UT-15 */
TEST(MenuChoiceParsing, AcceptsValuesInsideRange)
{
    int choice = -1;

    EXPECT_EQ(parseMenuChoice("3\n", 0, 9, &choice), STATUS_SUCCESS);
    EXPECT_EQ(choice, 3);
    EXPECT_EQ(parseMenuChoice("0", 0, 9, &choice), STATUS_SUCCESS);
    EXPECT_EQ(choice, 0);
    EXPECT_EQ(parseMenuChoice("9", 0, 9, &choice), STATUS_SUCCESS);
    EXPECT_EQ(choice, 9);
}

/* UT-16 */
TEST(MenuChoiceParsing, RejectsInvalidText)
{
    int choice = 7;

    EXPECT_EQ(parseMenuChoice("abc", 0, 9, &choice), STATUS_ERR_INVALID_CHOICE);
    EXPECT_EQ(parseMenuChoice("", 0, 9, &choice), STATUS_ERR_INVALID_CHOICE);
    EXPECT_EQ(parseMenuChoice("3x", 0, 9, &choice), STATUS_ERR_INVALID_CHOICE);
    EXPECT_EQ(parseMenuChoice("10", 0, 9, &choice), STATUS_ERR_INVALID_CHOICE);
    EXPECT_EQ(parseMenuChoice("-1", 0, 9, &choice), STATUS_ERR_INVALID_CHOICE);
    EXPECT_EQ(choice, 7);
}

/* UT-17 */
TEST(TemperatureParsing, AcceptsNumbersAndRejectsText)
{
    double value = 0.0;

    EXPECT_EQ(parseTemperature("4.5", &value), STATUS_SUCCESS);
    EXPECT_DOUBLE_EQ(value, 4.5);
    EXPECT_EQ(parseTemperature("-1.25\n", &value), STATUS_SUCCESS);
    EXPECT_DOUBLE_EQ(value, -1.25);
    EXPECT_EQ(parseTemperature("abc", &value), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(parseTemperature("4.5C", &value), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(parseTemperature("inf", &value), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(parseTemperature("", &value), STATUS_ERR_INVALID_TEMPERATURE);
}

/* UT-18 */
TEST(TimestampConversion, DifferenceAcrossMidnight)
{
    long first = 0;
    long second = 0;

    ASSERT_EQ(timestampToMinutes("2025-03-01 23:50", &first), STATUS_SUCCESS);
    ASSERT_EQ(timestampToMinutes("2025-03-02 00:10", &second), STATUS_SUCCESS);
    EXPECT_EQ(second - first, 20L);
}

/* UT-19 */
TEST(TimestampConversion, LeapYearAffectsFebruaryLength)
{
    long start = 0;
    long end = 0;

    ASSERT_EQ(timestampToMinutes("2024-02-28 12:00", &start), STATUS_SUCCESS);
    ASSERT_EQ(timestampToMinutes("2024-03-01 12:00", &end), STATUS_SUCCESS);
    EXPECT_EQ(end - start, 2L * 1440L);

    ASSERT_EQ(timestampToMinutes("2023-02-28 12:00", &start), STATUS_SUCCESS);
    ASSERT_EQ(timestampToMinutes("2023-03-01 12:00", &end), STATUS_SUCCESS);
    EXPECT_EQ(end - start, 1440L);
}
