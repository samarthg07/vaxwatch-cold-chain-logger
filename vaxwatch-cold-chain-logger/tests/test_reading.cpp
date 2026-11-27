/* Unit tests for reading.c (UT-20 to UT-34). */
#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>

extern "C" {
#include "reading.h"
}

static void makeTimestamp(int minuteOfDay, char *buffer, size_t size)
{
    std::snprintf(buffer, size, "2026-01-01 %02d:%02d", minuteOfDay / 60, minuteOfDay % 60);
}

/* UT-20 */
TEST(Classification, MiddleOfRangeIsNormal)
{
    EXPECT_EQ(classifyTemperature(5.0), TEMP_STATUS_NORMAL);
}

/* UT-21 */
TEST(Classification, LowerBoundaries)
{
    EXPECT_EQ(classifyTemperature(2.5), TEMP_STATUS_NORMAL);
    EXPECT_EQ(classifyTemperature(2.49), TEMP_STATUS_WARNING);
    EXPECT_EQ(classifyTemperature(2.0), TEMP_STATUS_WARNING);
    EXPECT_EQ(classifyTemperature(1.99), TEMP_STATUS_COLD_EXCURSION);
    EXPECT_EQ(classifyTemperature(0.0), TEMP_STATUS_COLD_EXCURSION);
}

/* UT-22 */
TEST(Classification, UpperBoundaries)
{
    EXPECT_EQ(classifyTemperature(7.5), TEMP_STATUS_NORMAL);
    EXPECT_EQ(classifyTemperature(7.51), TEMP_STATUS_WARNING);
    EXPECT_EQ(classifyTemperature(8.0), TEMP_STATUS_WARNING);
    EXPECT_EQ(classifyTemperature(8.01), TEMP_STATUS_HOT_EXCURSION);
}

/* UT-23 */
TEST(Classification, BelowZeroIsFreezeRisk)
{
    EXPECT_EQ(classifyTemperature(-0.01), TEMP_STATUS_FREEZE_RISK);
    EXPECT_EQ(classifyTemperature(-20.0), TEMP_STATUS_FREEZE_RISK);
}

/* UT-24 */
TEST(AddReading, ValidReadingIsStoredWithStatus)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 9.1, "Ravi Kumar"), STATUS_SUCCESS);
    EXPECT_EQ(store.count, 1U);
    EXPECT_STREQ(store.items[0].fridgeId, "FR-001");
    EXPECT_EQ(store.items[0].status, TEMP_STATUS_HOT_EXCURSION);
}

/* UT-25 */
TEST(AddReading, DuplicateFridgeAndTimeIsRejected)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 6.0, "Ravi"), STATUS_ERR_DUPLICATE);
    EXPECT_EQ(store.count, 1U);
}

/* UT-26 */
TEST(AddReading, InvalidFieldsLeaveStoreUnchanged)
{
    ReadingStore_t store;

    initReadingStore(&store);
    EXPECT_EQ(addReading(&store, "bad", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_ERR_INVALID_FRIDGE_ID);
    EXPECT_EQ(addReading(&store, "FR-001", "2026-13-01 08:00", 5.0, "Ravi"), STATUS_ERR_INVALID_TIMESTAMP);
    EXPECT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 99.0, "Ravi"), STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, ""), STATUS_ERR_INVALID_NAME);
    EXPECT_EQ(addReading(NULL, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_ERR_NULL_POINTER);
    EXPECT_EQ(store.count, 0U);
}

/* UT-27 */
TEST(AddReading, StoreCapacityBoundary)
{
    ReadingStore_t store;
    char timestamp[TIMESTAMP_BUFFER_SIZE];

    initReadingStore(&store);
    for (int i = 0; i < MAX_READINGS; i++)
    {
        makeTimestamp(i, timestamp, sizeof(timestamp));
        ASSERT_EQ(addReading(&store, "FR-001", timestamp, 5.0, "Ravi"), STATUS_SUCCESS);
    }
    EXPECT_EQ(store.count, static_cast<size_t>(MAX_READINGS));
    EXPECT_EQ(addReading(&store, "FR-002", "2026-01-01 00:00", 5.0, "Ravi"), STATUS_ERR_STORE_FULL);
    EXPECT_EQ(store.count, static_cast<size_t>(MAX_READINGS));
}

/* UT-28 */
TEST(AddReading, KeepsReadingsSortedByFridgeThenTime)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-002", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 12:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(store.count, 3U);
    EXPECT_STREQ(store.items[0].timestamp, "2026-01-01 08:00");
    EXPECT_STREQ(store.items[0].fridgeId, "FR-001");
    EXPECT_STREQ(store.items[1].timestamp, "2026-01-01 12:00");
    EXPECT_STREQ(store.items[2].fridgeId, "FR-002");
}

/* UT-29 */
TEST(FindReading, FindsExistingAndReportsMissing)
{
    ReadingStore_t store;
    size_t index = 99;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 12:00", 5.0, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(findReadingIndex(&store, "FR-001", "2026-01-01 12:00", &index), STATUS_SUCCESS);
    EXPECT_EQ(index, 1U);
    EXPECT_EQ(findReadingIndex(&store, "FR-001", "2026-01-01 16:00", &index), STATUS_ERR_NOT_FOUND);
    EXPECT_EQ(findReadingIndex(&store, NULL, "2026-01-01 16:00", &index), STATUS_ERR_NULL_POINTER);
}

/* UT-30 */
TEST(CorrectReading, UpdatesTemperatureAndStatus)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 12.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(store.items[0].status, TEMP_STATUS_HOT_EXCURSION);
    EXPECT_EQ(correctReadingTemperature(&store, "FR-001", "2026-01-01 08:00", 5.0), STATUS_SUCCESS);
    EXPECT_DOUBLE_EQ(store.items[0].temperatureC, 5.0);
    EXPECT_EQ(store.items[0].status, TEMP_STATUS_NORMAL);
}

/* UT-31 */
TEST(CorrectReading, RejectsBadTemperatureAndMissingRecord)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(correctReadingTemperature(&store, "FR-001", "2026-01-01 08:00", 80.0),
              STATUS_ERR_INVALID_TEMPERATURE);
    EXPECT_EQ(correctReadingTemperature(&store, "FR-001", "2026-01-01 09:00", 5.0),
              STATUS_ERR_NOT_FOUND);
    EXPECT_DOUBLE_EQ(store.items[0].temperatureC, 5.0);
}

/* UT-32 */
TEST(DeleteReading, RemovesRecordAndShiftsOthers)
{
    ReadingStore_t store;

    initReadingStore(&store);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 09:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 10:00", 5.0, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(deleteReading(&store, "FR-001", "2026-01-01 09:00"), STATUS_SUCCESS);
    EXPECT_EQ(store.count, 2U);
    EXPECT_STREQ(store.items[1].timestamp, "2026-01-01 10:00");
    EXPECT_EQ(deleteReading(&store, "FR-001", "2026-01-01 09:00"), STATUS_ERR_NOT_FOUND);
}

/* UT-33 */
TEST(FridgeRange, FindsContiguousBlock)
{
    ReadingStore_t store;
    size_t start = 0;
    size_t count = 0;

    initReadingStore(&store);
    EXPECT_EQ(getFridgeRange(&store, "FR-001", &start, &count), STATUS_ERR_EMPTY);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-002", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-002", "2026-01-01 09:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-003", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(getFridgeRange(&store, "FR-002", &start, &count), STATUS_SUCCESS);
    EXPECT_EQ(start, 1U);
    EXPECT_EQ(count, 2U);
    EXPECT_EQ(getFridgeRange(&store, "FR-999", &start, &count), STATUS_ERR_NOT_FOUND);
}

/* UT-34 */
TEST(StoreCounts, CountsFridgesAndStatuses)
{
    ReadingStore_t store;

    initReadingStore(&store);
    EXPECT_EQ(countFridges(&store), 0U);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 08:00", 5.0, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-001", "2026-01-01 09:00", 9.5, "Ravi"), STATUS_SUCCESS);
    ASSERT_EQ(addReading(&store, "FR-002", "2026-01-01 08:00", 9.5, "Ravi"), STATUS_SUCCESS);
    EXPECT_EQ(countFridges(&store), 2U);
    EXPECT_EQ(countReadingsByStatus(&store, TEMP_STATUS_HOT_EXCURSION), 2U);
    EXPECT_EQ(countReadingsByStatus(&store, TEMP_STATUS_NORMAL), 1U);
    EXPECT_EQ(countReadingsByStatus(NULL, TEMP_STATUS_NORMAL), 0U);
}
