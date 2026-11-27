#include "ui.h"

#include <stdio.h>
#include <string.h>

#include "report.h"
#include "validation.h"

typedef Status_t (*TextValidator_t)(const char *text);

static Status_t readInputLine(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL)
    {
        return STATUS_ERR_INPUT_CLOSED;
    }

    size_t length = strcspn(buffer, "\r\n");

    if (buffer[length] == '\0')
    {
        /* No newline found: the line was longer than the buffer. */
        int ch = getchar();

        while (ch != '\n' && ch != EOF)
        {
            ch = getchar();
        }
        return STATUS_ERR_INVALID_ARGUMENT;
    }
    buffer[length] = '\0';
    return STATUS_SUCCESS;
}

/* Ask for text until it passes @p validator or the attempts run out. */
static Status_t promptValidatedText(const char *label, char *buffer, size_t size,
                                    TextValidator_t validator)
{
    Status_t status = STATUS_ERR_INVALID_ARGUMENT;

    for (int attempt = 0; attempt < MAX_INPUT_ATTEMPTS; attempt++)
    {
        printf("%s: ", label);
        status = readInputLine(buffer, size);
        if (status == STATUS_ERR_INPUT_CLOSED)
        {
            return status;
        }
        if (status == STATUS_SUCCESS)
        {
            status = validator(buffer);
        }
        if (status == STATUS_SUCCESS)
        {
            return status;
        }
        printf("  Error: %s\n", statusToMessage(status));
    }
    return status;
}

static Status_t promptTemperature(const char *label, double *temperatureC)
{
    char buffer[LINE_BUFFER_SIZE];
    Status_t status = STATUS_ERR_INVALID_TEMPERATURE;

    for (int attempt = 0; attempt < MAX_INPUT_ATTEMPTS; attempt++)
    {
        printf("%s: ", label);
        status = readInputLine(buffer, sizeof(buffer));
        if (status == STATUS_ERR_INPUT_CLOSED)
        {
            return status;
        }
        if (status == STATUS_SUCCESS)
        {
            status = parseTemperature(buffer, temperatureC);
        }
        if (status == STATUS_SUCCESS)
        {
            status = validateTemperature(*temperatureC);
        }
        if (status == STATUS_SUCCESS)
        {
            return status;
        }
        printf("  Error: %s\n", statusToMessage(status));
    }
    return status;
}

static Status_t promptReadingKey(char *fridgeId, size_t idSize, char *timestamp, size_t tsSize)
{
    Status_t status = promptValidatedText("Fridge ID (e.g. FR-001)", fridgeId, idSize,
                                          validateFridgeId);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    return promptValidatedText("Timestamp (YYYY-MM-DD HH:MM)", timestamp, tsSize,
                               validateTimestamp);
}

static void reportOutcome(Status_t status, const char *successMessage)
{
    if (status == STATUS_SUCCESS)
    {
        printf("%s\n", successMessage);
    }
    else
    {
        printf("Error: %s\n", statusToMessage(status));
    }
}

void displayMainMenu(void)
{
    printf("\n===== VaxWatch: Vaccine Fridge Cold-Chain Logger =====\n");
    printf(" 1. Add temperature reading\n");
    printf(" 2. View readings of a fridge\n");
    printf(" 3. Correct a reading's temperature\n");
    printf(" 4. Delete a reading\n");
    printf(" 5. Fridge summary and stock advice\n");
    printf(" 6. Summary of all fridges\n");
    printf(" 7. List all alerts\n");
    printf(" 8. Export report to file\n");
    printf(" 9. Save data\n");
    printf(" 0. Save and exit\n");
    printf("Enter choice: ");
}

Status_t promptMenuChoice(int *choice)
{
    char buffer[LINE_BUFFER_SIZE];
    Status_t status = readInputLine(buffer, sizeof(buffer));

    if (status == STATUS_ERR_INVALID_ARGUMENT)
    {
        return STATUS_ERR_INVALID_CHOICE;
    }
    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    return parseMenuChoice(buffer, MENU_SAVE_AND_EXIT, MENU_LAST_OPTION, choice);
}

Status_t handleAddReading(ReadingStore_t *store)
{
    char fridgeId[LINE_BUFFER_SIZE];
    char timestamp[LINE_BUFFER_SIZE];
    char name[LINE_BUFFER_SIZE];
    double temperatureC = 0.0;

    Status_t status = promptReadingKey(fridgeId, sizeof(fridgeId), timestamp, sizeof(timestamp));

    if (status == STATUS_SUCCESS)
    {
        status = promptTemperature("Temperature in C", &temperatureC);
    }
    if (status == STATUS_SUCCESS)
    {
        status = promptValidatedText("Recorded by", name, sizeof(name), validateRecorderName);
    }
    if (status == STATUS_SUCCESS)
    {
        status = addReading(store, fridgeId, timestamp, temperatureC, name);
    }
    reportOutcome(status, "Reading added.");
    if (status == STATUS_SUCCESS)
    {
        TempStatus_t result = classifyTemperature(temperatureC);

        printf("Classification: %s\n", tempStatusToString(result));
        if (result != TEMP_STATUS_NORMAL)
        {
            printf("ALERT: check fridge %s immediately.\n", fridgeId);
        }
    }
    return status;
}

void handleViewFridge(const ReadingStore_t *store)
{
    char fridgeId[LINE_BUFFER_SIZE];
    size_t start = 0;
    size_t count = 0;

    Status_t status = promptValidatedText("Fridge ID", fridgeId, sizeof(fridgeId),
                                          validateFridgeId);

    if (status == STATUS_SUCCESS)
    {
        status = getFridgeRange(store, fridgeId, &start, &count);
    }
    if (status != STATUS_SUCCESS)
    {
        reportOutcome(status, "");
        return;
    }

    printf("%-16s %9s  %-14s %s\n", "Time", "Temp (C)", "Status", "Recorded by");
    for (size_t i = start; i < start + count; i++)
    {
        const Reading_t *reading = &store->items[i];

        printf("%-16s %9.2f  %-14s %s\n", reading->timestamp, reading->temperatureC,
               tempStatusToString(reading->status), reading->recordedBy);
    }
}

Status_t handleCorrectReading(ReadingStore_t *store)
{
    char fridgeId[LINE_BUFFER_SIZE];
    char timestamp[LINE_BUFFER_SIZE];
    double newTemperatureC = 0.0;

    Status_t status = promptReadingKey(fridgeId, sizeof(fridgeId), timestamp, sizeof(timestamp));

    if (status == STATUS_SUCCESS)
    {
        status = promptTemperature("Corrected temperature in C", &newTemperatureC);
    }
    if (status == STATUS_SUCCESS)
    {
        status = correctReadingTemperature(store, fridgeId, timestamp, newTemperatureC);
    }
    reportOutcome(status, "Reading corrected.");
    return status;
}

Status_t handleDeleteReading(ReadingStore_t *store)
{
    char fridgeId[LINE_BUFFER_SIZE];
    char timestamp[LINE_BUFFER_SIZE];
    char answer[LINE_BUFFER_SIZE];

    Status_t status = promptReadingKey(fridgeId, sizeof(fridgeId), timestamp, sizeof(timestamp));

    if (status == STATUS_SUCCESS)
    {
        printf("Delete this reading? (y/n): ");
        status = readInputLine(answer, sizeof(answer));
    }
    if (status == STATUS_SUCCESS && strcmp(answer, "y") != 0 && strcmp(answer, "Y") != 0)
    {
        printf("Deletion cancelled.\n");
        return STATUS_SUCCESS;
    }
    if (status == STATUS_SUCCESS)
    {
        status = deleteReading(store, fridgeId, timestamp);
    }
    reportOutcome(status, "Reading deleted.");
    return status;
}

void handleFridgeSummary(const ReadingStore_t *store)
{
    char fridgeId[LINE_BUFFER_SIZE];
    FridgeSummary_t summary;

    Status_t status = promptValidatedText("Fridge ID", fridgeId, sizeof(fridgeId),
                                          validateFridgeId);

    if (status == STATUS_SUCCESS)
    {
        status = buildFridgeSummary(store, fridgeId, &summary);
    }
    if (status == STATUS_SUCCESS)
    {
        status = printFridgeSummary(&summary, stdout);
    }
    if (status != STATUS_SUCCESS)
    {
        reportOutcome(status, "");
    }
}

void handleAllSummaries(const ReadingStore_t *store)
{
    Status_t status = writeAllSummaries(store, stdout);

    if (status != STATUS_SUCCESS)
    {
        reportOutcome(status, "");
    }
}

void handleAlertList(const ReadingStore_t *store)
{
    printf("Alerts:\n");

    Status_t status = writeAlertList(store, stdout);

    if (status != STATUS_SUCCESS)
    {
        reportOutcome(status, "");
    }
}

void handleExportReport(const ReadingStore_t *store)
{
    reportOutcome(exportReportToFile(store, REPORT_FILE_PATH),
                  "Report written to " REPORT_FILE_PATH);
}
