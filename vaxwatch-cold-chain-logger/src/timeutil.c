#include "timeutil.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#include "config.h"

#define MONTHS_PER_YEAR     12
#define HOURS_PER_DAY       24
#define MINUTES_PER_HOUR    60
#define MINUTES_PER_DAY     (HOURS_PER_DAY * MINUTES_PER_HOUR)
#define DAYS_COMMON_YEAR    365
#define DAYS_LEAP_YEAR      366
#define DECIMAL_BASE        10

/* Character positions inside "YYYY-MM-DD HH:MM". */
enum
{
    POS_YEAR = 0,
    POS_DASH_1 = 4,
    POS_MONTH = 5,
    POS_DASH_2 = 7,
    POS_DAY = 8,
    POS_SPACE = 10,
    POS_HOUR = 11,
    POS_COLON = 13,
    POS_MINUTE = 14,
    LEN_YEAR = 4,
    LEN_PART = 2
};

static bool hasDigits(const char *text, size_t start, size_t length)
{
    for (size_t i = start; i < start + length; i++)
    {
        if (!isdigit((unsigned char)text[i]))
        {
            return false;
        }
    }
    return true;
}

static int parseDigits(const char *text, size_t start, size_t length)
{
    int value = 0;

    for (size_t i = start; i < start + length; i++)
    {
        value = (value * DECIMAL_BASE) + (text[i] - '0');
    }
    return value;
}

bool isLeapYear(int year)
{
    return ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0);
}

int getDaysInMonth(int year, int month)
{
    static const int DAYS[MONTHS_PER_YEAR] = {31, 28, 31, 30, 31, 30,
                                              31, 31, 30, 31, 30, 31};
    const int FEBRUARY = 2;

    if (month < 1 || month > MONTHS_PER_YEAR)
    {
        return 0;
    }
    if (month == FEBRUARY && isLeapYear(year))
    {
        return DAYS[month - 1] + 1;
    }
    return DAYS[month - 1];
}

static bool hasValidLayout(const char *timestamp)
{
    return strlen(timestamp) == TIMESTAMP_LEN
        && timestamp[POS_DASH_1] == '-'
        && timestamp[POS_DASH_2] == '-'
        && timestamp[POS_SPACE] == ' '
        && timestamp[POS_COLON] == ':'
        && hasDigits(timestamp, POS_YEAR, LEN_YEAR)
        && hasDigits(timestamp, POS_MONTH, LEN_PART)
        && hasDigits(timestamp, POS_DAY, LEN_PART)
        && hasDigits(timestamp, POS_HOUR, LEN_PART)
        && hasDigits(timestamp, POS_MINUTE, LEN_PART);
}

Status_t timestampToMinutes(const char *timestamp, long *minutes)
{
    if (timestamp == NULL || minutes == NULL)
    {
        return STATUS_ERR_NULL_POINTER;
    }
    if (!hasValidLayout(timestamp))
    {
        return STATUS_ERR_INVALID_TIMESTAMP;
    }

    int year = parseDigits(timestamp, POS_YEAR, LEN_YEAR);
    int month = parseDigits(timestamp, POS_MONTH, LEN_PART);
    int day = parseDigits(timestamp, POS_DAY, LEN_PART);
    int hour = parseDigits(timestamp, POS_HOUR, LEN_PART);
    int minute = parseDigits(timestamp, POS_MINUTE, LEN_PART);

    if (year < TIMESTAMP_MIN_YEAR || year > TIMESTAMP_MAX_YEAR
        || month < 1 || month > MONTHS_PER_YEAR
        || day < 1 || day > getDaysInMonth(year, month)
        || hour >= HOURS_PER_DAY || minute >= MINUTES_PER_HOUR)
    {
        return STATUS_ERR_INVALID_TIMESTAMP;
    }

    long days = 0;

    for (int y = TIMESTAMP_MIN_YEAR; y < year; y++)
    {
        days += isLeapYear(y) ? DAYS_LEAP_YEAR : DAYS_COMMON_YEAR;
    }
    for (int m = 1; m < month; m++)
    {
        days += getDaysInMonth(year, m);
    }
    days += day - 1;

    *minutes = (days * MINUTES_PER_DAY) + (hour * MINUTES_PER_HOUR) + minute;
    return STATUS_SUCCESS;
}
