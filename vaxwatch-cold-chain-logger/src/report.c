#include "report.h"

#include <string.h>

#include "timeutil.h"

Status_t calculateTemperatureStats(const Reading_t *readings, size_t count,
                                   double *minTempC, double *maxTempC, double *avgTempC)
{
    if (readings == NULL || minTempC == NULL || maxTempC == NULL || avgTempC == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    double lowest = readings[0].temperatureC;
    double highest = readings[0].temperatureC;
    double total = 0.0;

    for (size_t i = 0; i < count; i++)
    {
        double value = readings[i].temperatureC;

        if (value < lowest)
        {
            lowest = value;
        }
        if (value > highest)
        {
            highest = value;
        }
        total += value;
    }
    *minTempC = lowest;
    *maxTempC = highest;
    *avgTempC = total / (double)count;
    return STATUS_SUCCESS;
}

Status_t calculateLongestExcursionMinutes(const Reading_t *readings, size_t count, long *minutes)
{
    if (readings == NULL || minutes == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    long longest = 0;
    size_t i = 0;

    while (i < count)
    {
        if (!isExcursionStatus(readings[i].status))
        {
            i++;
            continue;
        }

        size_t last = i;

        while (last + 1 < count && isExcursionStatus(readings[last + 1].status))
        {
            last++;
        }

        /* End at the first reading after the run, or at the last reading of the run. */
        size_t endIndex = (last + 1 < count) ? last + 1 : last;
        long startMinutes = 0;
        long endMinutes = 0;
        Status_t status = timestampToMinutes(readings[i].timestamp, &startMinutes);

        if (status != STATUS_SUCCESS)
        {
            return status;
        }
        status = timestampToMinutes(readings[endIndex].timestamp, &endMinutes);
        if (status != STATUS_SUCCESS)
        {
            return status;
        }
        if (endMinutes - startMinutes > longest)
        {
            longest = endMinutes - startMinutes;
        }
        i = last + 1;
    }
    *minutes = longest;
    return STATUS_SUCCESS;
}

StockAdvice_t determineStockAdvice(size_t freezeCount, size_t excursionCount,
                                   size_t warningCount, long longestExcursionMinutes)
{
    if (freezeCount > 0 || longestExcursionMinutes > EXCURSION_LIMIT_MINUTES)
    {
        return ADVICE_QUARANTINE;
    }
    if (excursionCount > 0 || warningCount > 0)
    {
        return ADVICE_REVIEW;
    }
    return ADVICE_SAFE;
}

const char *stockAdviceToString(StockAdvice_t advice)
{
    switch (advice)
    {
        case ADVICE_SAFE:
            return "SAFE - stock may be used";
        case ADVICE_REVIEW:
            return "REVIEW - ask the supervisor before use";
        case ADVICE_QUARANTINE:
            return "QUARANTINE - do not use until cleared";
        default:
            return "UNKNOWN";
    }
}

Status_t buildFridgeSummary(const ReadingStore_t *store, const char *fridgeId,
                            FridgeSummary_t *summary)
{
    if (summary == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    size_t start = 0;
    size_t count = 0;
    Status_t status = getFridgeRange(store, fridgeId, &start, &count);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }

    const Reading_t *readings = &store->items[start];

    status = calculateTemperatureStats(readings, count, &summary->minTempC,
                                       &summary->maxTempC, &summary->avgTempC);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    status = calculateLongestExcursionMinutes(readings, count, &summary->longestExcursionMinutes);
    if (status != STATUS_SUCCESS)
    {
        return status;
    }

    memset(summary->statusCounts, 0, sizeof(summary->statusCounts));
    for (size_t i = 0; i < count; i++)
    {
        summary->statusCounts[readings[i].status]++;
    }
    snprintf(summary->fridgeId, sizeof(summary->fridgeId), "%s", fridgeId);
    summary->totalReadings = count;

    size_t excursions = summary->statusCounts[TEMP_STATUS_COLD_EXCURSION]
                      + summary->statusCounts[TEMP_STATUS_HOT_EXCURSION];

    summary->advice = determineStockAdvice(summary->statusCounts[TEMP_STATUS_FREEZE_RISK],
                                           excursions,
                                           summary->statusCounts[TEMP_STATUS_WARNING],
                                           summary->longestExcursionMinutes);
    return STATUS_SUCCESS;
}

Status_t printFridgeSummary(const FridgeSummary_t *summary, FILE *out)
{
    if (summary == NULL || out == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    int written = fprintf(out,
        "Fridge: %s\n"
        "  Readings          : %zu\n"
        "  Temperature (C)   : min %.2f | max %.2f | avg %.2f\n"
        "  Status counts     : normal %zu | warning %zu | cold %zu | hot %zu | freeze %zu\n"
        "  Longest excursion : %ld min\n"
        "  Stock advice      : %s\n",
        summary->fridgeId, summary->totalReadings,
        summary->minTempC, summary->maxTempC, summary->avgTempC,
        summary->statusCounts[TEMP_STATUS_NORMAL],
        summary->statusCounts[TEMP_STATUS_WARNING],
        summary->statusCounts[TEMP_STATUS_COLD_EXCURSION],
        summary->statusCounts[TEMP_STATUS_HOT_EXCURSION],
        summary->statusCounts[TEMP_STATUS_FREEZE_RISK],
        summary->longestExcursionMinutes,
        stockAdviceToString(summary->advice));

    return (written < 0) ? STATUS_ERR_FILE_IO : STATUS_SUCCESS;
}

Status_t writeAllSummaries(const ReadingStore_t *store, FILE *out)
{
    if (store == NULL || out == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (store->count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    size_t index = 0;

    while (index < store->count)
    {
        FridgeSummary_t summary;
        size_t start = 0;
        size_t count = 0;
        Status_t status = getFridgeRange(store, store->items[index].fridgeId, &start, &count);

        if (status == STATUS_SUCCESS)
        {
            status = buildFridgeSummary(store, store->items[index].fridgeId, &summary);
        }
        if (status == STATUS_SUCCESS)
        {
            status = printFridgeSummary(&summary, out);
        }
        if (status == STATUS_SUCCESS && fputc('\n', out) == EOF)
        {
            status = STATUS_ERR_FILE_IO;
        }
        if (status != STATUS_SUCCESS)
        {
            return status;
        }
        index = start + count;
    }
    return STATUS_SUCCESS;
}

Status_t writeAlertList(const ReadingStore_t *store, FILE *out)
{
    if (store == NULL || out == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (store->count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    size_t alerts = store->count - countReadingsByStatus(store, TEMP_STATUS_NORMAL);

    if (alerts == 0)
    {
        return (fprintf(out, "  No alerts. All readings are normal.\n") < 0) ? STATUS_ERR_FILE_IO
                                                                            : STATUS_SUCCESS;
    }
    if (fprintf(out, "  %zu reading(s) need attention:\n", alerts) < 0)
    {
        return STATUS_ERR_FILE_IO;
    }

    for (size_t i = 0; i < store->count; i++)
    {
        const Reading_t *reading = &store->items[i];

        if (reading->status != TEMP_STATUS_NORMAL
            && fprintf(out, "  %s | %s | %6.2f C | %-14s | %s\n", reading->fridgeId,
                       reading->timestamp, reading->temperatureC,
                       tempStatusToString(reading->status), reading->recordedBy) < 0)
        {
            return STATUS_ERR_FILE_IO;
        }
    }
    return STATUS_SUCCESS;
}

Status_t exportReportToFile(const ReadingStore_t *store, const char *path)
{
    if (store == NULL || path == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (store->count == 0)
    {
        return STATUS_ERR_EMPTY;
    }

    FILE *file = fopen(path, "w");

    if (file == NULL)
    {
        return STATUS_ERR_FILE_OPEN;
    }

    Status_t status = STATUS_SUCCESS;

    if (fprintf(file, "VaxWatch Cold-Chain Report\nFridges monitored: %zu\n\n",
                countFridges(store)) < 0)
    {
        status = STATUS_ERR_FILE_IO;
    }
    if (status == STATUS_SUCCESS)
    {
        status = writeAllSummaries(store, file);
    }
    if (status == STATUS_SUCCESS && fprintf(file, "Alerts:\n") < 0)
    {
        status = STATUS_ERR_FILE_IO;
    }
    if (status == STATUS_SUCCESS)
    {
        status = writeAlertList(store, file);
    }
    if (fclose(file) != 0 && status == STATUS_SUCCESS)
    {
        status = STATUS_ERR_FILE_IO;
    }
    return status;
}
