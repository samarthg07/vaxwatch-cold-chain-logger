#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "timeutil.h"

#define DECIMAL_BASE 10

static const char *skipTrailingSpace(const char *text)
{
    while (*text != '\0' && isspace((unsigned char)*text))
    {
        text++;
    }
    return text;
}

Status_t validateFridgeId(const char *fridgeId)
{
    if (fridgeId == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    size_t length = strlen(fridgeId);

    if (length < FRIDGE_ID_MIN_LEN || length > FRIDGE_ID_MAX_LEN)
    {
        return STATUS_ERR_INVALID_FRIDGE_ID;
    }
    if (!isupper((unsigned char)fridgeId[0]))
    {
        return STATUS_ERR_INVALID_FRIDGE_ID;
    }
    for (size_t i = 1; i < length; i++)
    {
        unsigned char ch = (unsigned char)fridgeId[i];

        if (!isupper(ch) && !isdigit(ch) && ch != '-')
        {
            return STATUS_ERR_INVALID_FRIDGE_ID;
        }
    }
    return STATUS_SUCCESS;
}

Status_t validateTemperature(double temperatureC)
{
    if (isnan(temperatureC) || temperatureC < SENSOR_MIN_C || temperatureC > SENSOR_MAX_C)
    {
        return STATUS_ERR_INVALID_TEMPERATURE;
    }
    return STATUS_SUCCESS;
}

Status_t validateTimestamp(const char *timestamp)
{
    long ignoredMinutes = 0;

    return timestampToMinutes(timestamp, &ignoredMinutes);
}

Status_t validateRecorderName(const char *name)
{
    if (name == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    size_t length = strlen(name);

    if (length < 1 || length > RECORDER_NAME_MAX_LEN)
    {
        return STATUS_ERR_INVALID_NAME;
    }
    if (!isalpha((unsigned char)name[0]))
    {
        return STATUS_ERR_INVALID_NAME;
    }
    for (size_t i = 1; i < length; i++)
    {
        unsigned char ch = (unsigned char)name[i];

        if (!isalpha(ch) && ch != ' ' && ch != '.' && ch != '-')
        {
            return STATUS_ERR_INVALID_NAME;
        }
    }
    return STATUS_SUCCESS;
}

Status_t parseMenuChoice(const char *text, int minChoice, int maxChoice, int *choice)
{
    if (text == NULL || choice == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, DECIMAL_BASE);

    if (end == text || errno != 0 || *skipTrailingSpace(end) != '\0')
    {
        return STATUS_ERR_INVALID_CHOICE;
    }
    if (value < minChoice || value > maxChoice)
    {
        return STATUS_ERR_INVALID_CHOICE;
    }
    *choice = (int)value;
    return STATUS_SUCCESS;
}

Status_t parseTemperature(const char *text, double *temperatureC)
{
    if (text == NULL || temperatureC == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }

    char *end = NULL;

    errno = 0;
    double value = strtod(text, &end);

    if (end == text || errno != 0 || *skipTrailingSpace(end) != '\0' || !isfinite(value))
    {
        return STATUS_ERR_INVALID_TEMPERATURE;
    }
    *temperatureC = value;
    return STATUS_SUCCESS;
}
