/* Unit tests for file_handler.c (UT-47 to UT-54). */
#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <string>

extern "C" {
#include "file_handler.h"
}

static const char *TEST_DATA_PATH = "build/ut_data_tmp.txt";

static void writeTextFile(const char *path, const std::string &content)
{
    std::ofstream output(path);

    output << content;
}

/* UT-47 */
TEST(ParseLine, ParsesValidLine)
{
    Reading_t reading;

    ASSERT_EQ(parseReadingLine("FR-001|2026-01-01 08:00|4.75|Ravi Kumar\n", &reading), STATUS_SUCCESS);
    EXPECT_STREQ(reading.fridgeId, "FR-001");
    EXPECT_STREQ(reading.timestamp, "2026-01-01 08:00");
    EXPECT_DOUBLE_EQ(reading.temperatureC, 4.75);
    EXPECT_STREQ(reading.recordedBy, "Ravi Kumar");
    EXPECT_EQ(reading.status, TEMP_STATUS_NORMAL);
}

/* UT-48 */
TEST(ParseLine, RejectsWrongFieldCount)
{
    Reading_t reading;

    EXPECT_EQ(parseReadingLine("FR-001|2026-01-01 08:00|4.75", &reading), STATUS_ERR_FILE_FORMAT);
    EXPECT_EQ(parseReadingLine("FR-001|2026-01-01 08:00|4.75|Ravi|extra", &reading), STATUS_ERR_FILE_FORMAT);
    EXPECT_EQ(parseReadingLine("", &reading), STATUS_ERR_FILE_FORMAT);
}

/* UT-49 */
TEST(ParseLine, ReportsFieldValidationErrors)
{
    Reading_t reading;

    EXPECT_EQ(parseReadingLine("FR-001|2026-01-01 08:00|warm|Ravi", &reading), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(parseReadingLine("FR-001|2026-01-01 08:00|75|Ravi", &reading), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(parseReadingLine("x|2026-01-01 08:00|5|Ravi", &reading), STATUS_ERR_INVALID_FRIDGE_ID);
    EXPECT_EQ(parseReadingLine(NULL, &reading), STATUS_ERR_NULL_POINTER);
}

/* UT-50 */
TEST(SaveAndLoad, RoundTripKeepsAllReadings)
{
    ReadingStore_t original;
    ReadingStore_t restored;
    size_t loaded = 0;
    size_t skipped = 0;

    initReadingStore(&original);
    initReadingStore(&restored);
    ASSERT_EQ(addReading(&original, "FR-001", "2026-01-01 08:00", 4.5, "Ravi Kumar"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&original, "FR-002", "2026-01-01 09:00", -1.25, "Anita Rao"), STATUS_SUCCESS);
    ASSERT_EQ(saveReadingsToFile(TEST_DATA_PATH, &original), STATUS_SUCCESS);
    ASSERT_EQ(loadReadingsFromFile(TEST_DATA_PATH, &restored, &loaded, &skipped), STATUS_SUCCESS);
    EXPECT_EQ(loaded, 2U);
    EXPECT_EQ(skipped, 0U);
    ASSERT_EQ(restored.count, 2U);
    EXPECT_STREQ(restored.items[1].fridgeId, "FR-002");
    EXPECT_DOUBLE_EQ(restored.items[1].temperatureC, -1.25);
    EXPECT_EQ(restored.items[1].status, TEMP_STATUS_FREEZE_RISK);
    EXPECT_EQ(std::remove(TEST_DATA_PATH), 0);
}

/* UT-51 */
TEST(Load, MissingFileReportsOpenFailure)
{
    ReadingStore_t store;
    size_t loaded = 0;
    size_t skipped = 0;

    initReadingStore(&store);
    EXPECT_EQ(loadReadingsFromFile("build/does_not_exist.txt", &store, &loaded, &skipped),
              STATUS_ERR_FILE_OPEN);
    EXPECT_EQ(store.count, 0U);
}

/* UT-52 */
TEST(Load, SkipsInvalidDuplicateAndIgnoresComments)
{
    ReadingStore_t store;
    size_t loaded = 0;
    size_t skipped = 0;

    writeTextFile(TEST_DATA_PATH,
                  "# comment line\n"
                  "\n"
                  "FR-001|2026-01-01 08:00|5.0|Ravi\n"
                  "FR-001|2026-01-01 08:00|5.5|Ravi\n"
                  "garbage line\n"
                  "FR-001|2026-02-30 08:00|5.0|Ravi\n"
                  "FR-001|2026-01-01 09:00|5.0|Ravi\n");
    initReadingStore(&store);
    ASSERT_EQ(loadReadingsFromFile(TEST_DATA_PATH, &store, &loaded, &skipped), STATUS_SUCCESS);
    EXPECT_EQ(loaded, 2U);
    EXPECT_EQ(skipped, 3U);
    EXPECT_EQ(store.count, 2U);
    EXPECT_EQ(std::remove(TEST_DATA_PATH), 0);
}

/* UT-53 */
TEST(Load, EmptyFileLoadsNothing)
{
    ReadingStore_t store;
    size_t loaded = 9;
    size_t skipped = 9;

    writeTextFile(TEST_DATA_PATH, "");
    initReadingStore(&store);
    ASSERT_EQ(loadReadingsFromFile(TEST_DATA_PATH, &store, &loaded, &skipped), STATUS_SUCCESS);
    EXPECT_EQ(loaded, 0U);
    EXPECT_EQ(skipped, 0U);
    EXPECT_EQ(std::remove(TEST_DATA_PATH), 0);
}

/* UT-54 */
TEST(Load, OverlongLineIsSkippedWithoutBreakingNextLine)
{
    ReadingStore_t store;
    size_t loaded = 0;
    size_t skipped = 0;

    writeTextFile(TEST_DATA_PATH,
                  std::string(300, 'X') + "\nFR-001|2026-01-01 08:00|5.0|Ravi\n");
    initReadingStore(&store);
    ASSERT_EQ(loadReadingsFromFile(TEST_DATA_PATH, &store, &loaded, &skipped), STATUS_SUCCESS);
    EXPECT_EQ(loaded, 1U);
    EXPECT_EQ(skipped, 1U);
    EXPECT_EQ(std::remove(TEST_DATA_PATH), 0);
}

/* UT-55 */
TEST(Save, ReportsFailureForUnwritablePath)
{
    ReadingStore_t store;

    initReadingStore(&store);
    EXPECT_EQ(saveReadingsToFile("no_such_directory/data.txt", &store), STATUS_ERR_FILE_OPEN);
    EXPECT_EQ(saveReadingsToFile(NULL, &store), STATUS_ERR_NULL_POINTER);
}
