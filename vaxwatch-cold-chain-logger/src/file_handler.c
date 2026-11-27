#include "file_handler.h"

#include <stdio.h>
#include <string.h>

#include "validation.h"

#define FIELD_DELIMITER     '|'
#define COMMENT_MARKER      '#'
#define FIELDS_PER_LINE     4
#define TEMP_FILE_SUFFIX    ".tmp"
#define PATH_BUFFER_SIZE    256
#define FILE_HEADER         "# VaxWatch readings: FRIDGE_ID|YYYY-MM-DD HH:MM|temperature_C|recorded_by\n"

Status_t parseReadingLine(const char *line, Reading_t *reading)
{
    if (line == NULL || reading == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    char buffer[LINE_BUFFER_SIZE];
    int copied = snprintf(buffer, sizeof(buffer), "%s", line);

    if (copied < 0 || (size_t)copied >= sizeof(buffer))
    {
        return STATUS_ERR_FILE_FORMAT;
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';

    char *fields[FIELDS_PER_LINE];
    size_t fieldCount = 0;
    char *cursor = buffer;

    fields[fieldCount++] = cursor;
    while ((cursor = strchr(cursor, FIELD_DELIMITER)) != NULL)
    {
        if (fieldCount == FIELDS_PER_LINE)
        {
            return STATUS_ERR_FILE_FORMAT;
        }
        *cursor = '\0';
        cursor++;
        fields[fieldCount++] = cursor;
    }
    if (fieldCount != FIELDS_PER_LINE)
    {
        return STATUS_ERR_FILE_FORMAT;
    }

    double temperatureC = 0.0;
    Status_t status = parseTemperature(fields[2], &temperatureC);

    if (status != STATUS_SUCCESS)
    {
        return status;
    }
    return buildReading(fields[0], fields[1], temperatureC, fields[3], reading);
}

static bool isIgnorableLine(const char *line)
{
    return line[0] == COMMENT_MARKER || line[strspn(line, " \t\r\n")] == '\0';
}

/* Discard the rest of an over-long line so it is not read as a new line. */
static void discardRestOfLine(FILE *file)
{
    int ch = fgetc(file);

    while (ch != '\n' && ch != EOF)
    {
        ch = fgetc(file);
    }
}

Status_t loadReadingsFromFile(const char *path, ReadingStore_t *store,
                              size_t *loadedCount, size_t *skippedCount)
{
    if (path == NULL || store == NULL || loadedCount == NULL || skippedCount == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    FILE *file = fopen(path, "r");

    if (file == NULL)
    {
        return STATUS_ERR_FILE_OPEN;
    }

    char line[LINE_BUFFER_SIZE];

    *loadedCount = 0;
    *skippedCount = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        bool tooLong = (strchr(line, '\n') == NULL) && !feof(file);

        if (tooLong)
        {
            discardRestOfLine(file);
            (*skippedCount)++;
            continue;
        }
        if (isIgnorableLine(line))
        {
            continue;
        }

        Reading_t reading;
        Status_t status = parseReadingLine(line, &reading);

        if (status == STATUS_SUCCESS)
        {
            status = insertReading(store, &reading);
        }
        if (status == STATUS_SUCCESS)
        {
            (*loadedCount)++;
        }
        else
        {
            (*skippedCount)++;
        }
    }

    bool readFailed = ferror(file) != 0;

    if (fclose(file) != 0 || readFailed)
    {
        return STATUS_ERR_FILE_IO;
    }
    return STATUS_SUCCESS;
}

Status_t saveReadingsToFile(const char *path, const ReadingStore_t *store)
{
    if (path == NULL || store == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    char tempPath[PATH_BUFFER_SIZE];
    int length = snprintf(tempPath, sizeof(tempPath), "%s%s", path, TEMP_FILE_SUFFIX);

    if (length < 0 || (size_t)length >= sizeof(tempPath))
    {
        return STATUS_ERR_INVALID_ARGUMENT;
    }

    FILE *file = fopen(tempPath, "w");

    if (file == NULL)
    {
        return STATUS_ERR_FILE_OPEN;
    }

    bool writeFailed = fputs(FILE_HEADER, file) == EOF;

    for (size_t i = 0; i < store->count && !writeFailed; i++)
    {
        const Reading_t *reading = &store->items[i];

        writeFailed = fprintf(file, "%s|%s|%.2f|%s\n", reading->fridgeId, reading->timestamp,
                              reading->temperatureC, reading->recordedBy) < 0;
    }
    if (fclose(file) != 0)
    {
        writeFailed = true;
    }
    if (writeFailed || rename(tempPath, path) != 0)
    {
        /* Best-effort cleanup; the write error below is what the caller needs. */
        (void)remove(tempPath);
        return STATUS_ERR_FILE_IO;
    }
    return STATUS_SUCCESS;
}
