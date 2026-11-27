#include "reading.h"

#include <stdio.h>
#include <string.h>

#include "validation.h"

#define STATUS_LABEL_UNKNOWN "UNKNOWN"

void initReadingStore(ReadingStore_t *store)
{
    if (store != NULL)
    {
        store->count = 0;
    }
}

TempStatus_t classifyTemperature(double temperatureC)
{
    if (temperatureC < FREEZE_POINT_C)
    {
        return TEMP_STATUS_FREEZE_RISK;
    }
    if (temperatureC < SAFE_MIN_C)
    {
        return TEMP_STATUS_COLD_EXCURSION;
    }
    if (temperatureC > SAFE_MAX_C)
    {
        return TEMP_STATUS_HOT_EXCURSION;
    }
    if (temperatureC < SAFE_MIN_C + WARNING_MARGIN_C
        || temperatureC > SAFE_MAX_C - WARNING_MARGIN_C)
    {
        return TEMP_STATUS_WARNING;
    }
    return TEMP_STATUS_NORMAL;
}

const char *tempStatusToString(TempStatus_t status)
{
    switch (status)
    {
        case TEMP_STATUS_NORMAL:
            return "NORMAL";
        case TEMP_STATUS_WARNING:
            return "WARNING";
        case TEMP_STATUS_COLD_EXCURSION:
            return "COLD EXCURSION";
        case TEMP_STATUS_HOT_EXCURSION:
            return "HOT EXCURSION";
        case TEMP_STATUS_FREEZE_RISK:
            return "FREEZE RISK";
        default:
            return STATUS_LABEL_UNKNOWN;
    }
}

bool isExcursionStatus(TempStatus_t status)
{
    return status == TEMP_STATUS_COLD_EXCURSION
        || status == TEMP_STATUS_HOT_EXCURSION
        || status == TEMP_STATUS_FREEZE_RISK;
}

Status_t buildReading(const char *fridgeId, const char *timestamp, double temperatureC,
                      const char *recordedBy, Reading_t *reading)
{
    if (fridgeId == NULL || timestamp == NULL || recordedBy == NULL || reading == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    Status_t status = validateFridgeId(fridgeId);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    status = validateTimestamp(timestamp);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    status = validateTemperature(temperatureC);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    status = validateRecorderName(recordedBy);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }

    /* All lengths were validated above, so these copies cannot truncate. */
    snprintf(reading->fridgeId, sizeof(reading->fridgeId), "%s", fridgeId);
    snprintf(reading->timestamp, sizeof(reading->timestamp), "%s", timestamp);
    snprintf(reading->recordedBy, sizeof(reading->recordedBy), "%s", recordedBy);
    reading->temperatureC = temperatureC;
    reading->status = classifyTemperature(temperatureC);
    return STATUS_SUCCESS;
}

/* Order readings by fridge ID, then by timestamp (fixed-width, so text order works). */
static int compareKey(const Reading_t *reading, const char *fridgeId, const char *timestamp)
{
    int result = strcmp(reading->fridgeId, fridgeId);

    if (result != 0)
    {
        return result;
    }
    return strcmp(reading->timestamp, timestamp);
}

Status_t insertReading(ReadingStore_t *store, const Reading_t *reading)
{
    if (store == NULL || reading == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    size_t position = 0;

    while (position < store->count)
    {
        int order = compareKey(&store->items[position], reading->fridgeId, reading->timestamp);

        if (order == 0)
        {
            return STATUS_ERR_DUPLICATE;
        }
        if (order > 0)
        {
            break;
        }
        position++;
    }

    if (store->count >= MAX_READINGS)
    {
        return STATUS_ERR_STORE_FULL;
    }

    memmove(&store->items[position + 1], &store->items[position],
            (store->count - position) * sizeof(Reading_t));
    store->items[position] = *reading;
    store->count++;
    return STATUS_SUCCESS;
}

Status_t addReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp,
                    double temperatureC, const char *recordedBy)
{
    if (store == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    Reading_t reading;
    Status_t status = buildReading(fridgeId, timestamp, temperatureC, recordedBy, &reading);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    return insertReading(store, &reading);
}

Status_t findReadingIndex(const ReadingStore_t *store, const char *fridgeId,
                          const char *timestamp, size_t *index)
{
    if (store == NULL || fridgeId == NULL || timestamp == NULL || index == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    for (size_t i = 0; i < store->count; i++)
    {
        if (compareKey(&store->items[i], fridgeId, timestamp) == 0)
        {
            *index = i;
            return STATUS_SUCCESS;
        }
    }
    return STATUS_ERR_NOT_FOUND;
}

Status_t correctReadingTemperature(ReadingStore_t *store, const char *fridgeId,
                                   const char *timestamp, double newTemperatureC)
{
    if (store == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    Status_t status = validateTemperature(newTemperatureC);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }

    size_t index = 0;

    status = findReadingIndex(store, fridgeId, timestamp, &index);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    store->items[index].temperatureC = newTemperatureC;
    store->items[index].status = classifyTemperature(newTemperatureC);
    return STATUS_SUCCESS;
}

Status_t deleteReading(ReadingStore_t *store, const char *fridgeId, const char *timestamp)
{
    size_t index = 0;
    Status_t status = findReadingIndex(store, fridgeId, timestamp, &index);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    memmove(&store->items[index], &store->items[index + 1],
            (store->count - index - 1) * sizeof(Reading_t));
    store->count--;
    return STATUS_SUCCESS;
}

Status_t getFridgeRange(const ReadingStore_t *store, const char *fridgeId,
                        size_t *start, size_t *count)
{
    if (store == NULL || fridgeId == NULL || start == NULL || count == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (store->count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    size_t first = 0;

    while (first < store->count && strcmp(store->items[first].fridgeId, fridgeId) != 0)
    {
        first++;
    }
    if (first == store->count)
    {
        return STATUS_ERR_NOT_FOUND;
    }

    size_t last = first;

    while (last + 1 < store->count && strcmp(store->items[last + 1].fridgeId, fridgeId) == 0)
    {
        last++;
    }
    *start = first;
    *count = last - first + 1;
    return STATUS_SUCCESS;
}

size_t countFridges(const ReadingStore_t *store)
{
    if (store == NULL || store->count == 0)
    {
        return 0;
    }

    size_t fridges = 1;

    for (size_t i = 1; i < store->count; i++)
    {
        if (strcmp(store->items[i].fridgeId, store->items[i - 1].fridgeId) != 0)
        {
            fridges++;
        }
    }
    return fridges;
}

size_t countReadingsByStatus(const ReadingStore_t *store, TempStatus_t status)
{
    if (store == NULL)
    {
        return 0;
    }

    size_t matches = 0;

    for (size_t i = 0; i < store->count; i++)
    {
        if (store->items[i].status == status)
        {
            matches++;
        }
    }
    return matches;
}
