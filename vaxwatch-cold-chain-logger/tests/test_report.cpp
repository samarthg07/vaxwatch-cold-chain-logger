/* Unit tests for report.c (UT-35 to UT-46). */
#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

extern "C" {
#include "report.h"
}

static const char *TEST_REPORT_PATH = "build/ut_report_tmp.txt";

static void addOrFail(ReadingStore_t *store, const char *fridge, const char *time, double temp)
{
    ASSERT_EQ(addReading(store, fridge, time, temp, "Test Nurse"), STATUS_SUCCESS);
}

/* UT-35 */
TEST(Excursion, NoExcursionGivesZeroMinutes)
{
    ReadingStore_t store;
    long minutes = -1;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 09:00", 5.5);
    EXPECT_EQ(calculateLongestExcursionMinutes(store.items, store.count, &minutes), STATUS_SUCCESS);
    EXPECT_EQ(minutes, 0L);
}

/* UT-36 */
TEST(Excursion, RunEndsAtNextInRangeReading)
{
    ReadingStore_t store;
    long minutes = -1;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 10:00", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:10", 9.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:20", 9.5);
    addOrFail(&store, "FR-001", "2026-01-01 10:40", 5.0);
    EXPECT_EQ(calculateLongestExcursionMinutes(store.items, store.count, &minutes), STATUS_SUCCESS);
    EXPECT_EQ(minutes, 30L);
}

/* UT-37 */
TEST(Excursion, RunAtEndOfDataEndsAtLastReading)
{
    ReadingStore_t store;
    long minutes = -1;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 10:00", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:10", 9.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:25", 9.5);
    EXPECT_EQ(calculateLongestExcursionMinutes(store.items, store.count, &minutes), STATUS_SUCCESS);
    EXPECT_EQ(minutes, 15L);
}

/* UT-38 */
TEST(Excursion, ReturnsLongestOfSeveralRuns)
{
    ReadingStore_t store;
    long minutes = -1;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 9.0);
    addOrFail(&store, "FR-001", "2026-01-01 08:10", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 12:00", 1.0);
    addOrFail(&store, "FR-001", "2026-01-01 12:45", 5.0);
    EXPECT_EQ(calculateLongestExcursionMinutes(store.items, store.count, &minutes), STATUS_SUCCESS);
    EXPECT_EQ(minutes, 45L);
}

/* UT-39 */
TEST(Excursion, RejectsNullAndEmptyInput)
{
    ReadingStore_t store;
    long minutes = 0;

    initReadingStore(&store);
    EXPECT_EQ(calculateLongestExcursionMinutes(NULL, 1, &minutes), STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(calculateLongestExcursionMinutes(store.items, 0, &minutes), STATUS_ERR_EMPTY);
}

/* UT-40 */
TEST(StockAdvice, ExcursionLimitBoundary)
{
    EXPECT_EQ(determineStockAdvice(0, 1, 0, 30), ADVICE_REVIEW);
    EXPECT_EQ(determineStockAdvice(0, 1, 0, 31), ADVICE_QUARANTINE);
}

/* UT-41 */
TEST(StockAdvice, SafeReviewAndFreezeCases)
{
    EXPECT_EQ(determineStockAdvice(0, 0, 0, 0), ADVICE_SAFE);
    EXPECT_EQ(determineStockAdvice(0, 0, 2, 0), ADVICE_REVIEW);
    EXPECT_EQ(determineStockAdvice(1, 0, 0, 0), ADVICE_QUARANTINE);
}

/* UT-42 */
TEST(TemperatureStats, ComputesMinMaxAverage)
{
    ReadingStore_t store;
    double lowest = 0.0;
    double highest = 0.0;
    double average = 0.0;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 4.0);
    addOrFail(&store, "FR-001", "2026-01-01 09:00", 6.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:00", 8.0);
    ASSERT_EQ(calculateTemperatureStats(store.items, store.count, &lowest, &highest, &average),
              STATUS_SUCCESS);
    EXPECT_DOUBLE_EQ(lowest, 4.0);
    EXPECT_DOUBLE_EQ(highest, 8.0);
    EXPECT_NEAR(average, 6.0, 0.0001);
    EXPECT_EQ(calculateTemperatureStats(store.items, 0, &lowest, &highest, &average), STATUS_ERR_EMPTY);
}

/* UT-43 */
TEST(FridgeSummary, BuildsCompleteSummary)
{
    ReadingStore_t store;
    FridgeSummary_t summary;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 09:00", 9.0);
    addOrFail(&store, "FR-001", "2026-01-01 10:00", 5.0);
    addOrFail(&store, "FR-002", "2026-01-01 08:00", 5.0);
    ASSERT_EQ(buildFridgeSummary(&store, "FR-001", &summary), STATUS_SUCCESS);
    EXPECT_EQ(summary.totalReadings, 3U);
    EXPECT_EQ(summary.statusCounts[TEMP_STATUS_NORMAL], 2U);
    EXPECT_EQ(summary.statusCounts[TEMP_STATUS_HOT_EXCURSION], 1U);
    EXPECT_EQ(summary.longestExcursionMinutes, 60L);
    EXPECT_EQ(summary.advice, ADVICE_QUARANTINE);
}

/* UT-44 */
TEST(FridgeSummary, ReportsMissingFridgeAndEmptyStore)
{
    ReadingStore_t store;
    FridgeSummary_t summary;

    initReadingStore(&store);
    EXPECT_EQ(buildFridgeSummary(&store, "FR-001", &summary), STATUS_ERR_EMPTY);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 5.0);
    EXPECT_EQ(buildFridgeSummary(&store, "FR-999", &summary), STATUS_ERR_NOT_FOUND);
    EXPECT_EQ(buildFridgeSummary(&store, "FR-001", NULL), STATUS_ERR_NULL_POINTER);
}

/* UT-45 */
TEST(ReportExport, WritesSummaryAndAlertsToFile)
{
    ReadingStore_t store;

    initReadingStore(&store);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 5.0);
    addOrFail(&store, "FR-001", "2026-01-01 09:00", 9.5);
    ASSERT_EQ(exportReportToFile(&store, TEST_REPORT_PATH), STATUS_SUCCESS);

    std::ifstream input(TEST_REPORT_PATH);
    std::stringstream content;

    content << input.rdbuf();
    EXPECT_NE(content.str().find("Fridge: FR-001"), std::string::npos);
    EXPECT_NE(content.str().find("HOT EXCURSION"), std::string::npos);
    EXPECT_EQ(std::remove(TEST_REPORT_PATH), 0);
}

/* UT-46 */
TEST(ReportExport, ReportsOpenFailureAndEmptyStore)
{
    ReadingStore_t store;

    initReadingStore(&store);
    EXPECT_EQ(exportReportToFile(&store, TEST_REPORT_PATH), STATUS_ERR_EMPTY);
    addOrFail(&store, "FR-001", "2026-01-01 08:00", 5.0);
    EXPECT_EQ(exportReportToFile(&store, "no_such_directory/report.txt"), STATUS_ERR_FILE_OPEN);
    EXPECT_EQ(exportReportToFile(&store, NULL), STATUS_ERR_NULL_POINTER);
}
