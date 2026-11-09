
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>

#include "scenario.h"

/* Convert a calendar date to days since January 1, 1970. */
static int64_t days_from_civil(int year, unsigned month, unsigned day)
{
    year -= (month <= 2);

    int era = (year >= 0 ? year : year - 399) / 400;
    unsigned yoe = (unsigned)(year - era * 400);

    int adjusted_month = (int)month + (month > 2 ? -3 : 9);

    unsigned doy =
        (153U * (unsigned)adjusted_month + 2U) / 5U + day - 1U;

    unsigned doe =
        yoe * 365U + yoe / 4U - yoe / 100U + doy;

    return (int64_t)era * 146097 + doe - 719468;
}

/* Check whether a character is a decimal digit. */
static int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* Parse YYYY-MM-DDTHH:MM:SS as UTC. */
static int parse_start(const char *text, time_t *result)
{
    int year, month, day;
    int hour, minute, second;

    if (strlen(text) < 19) {
        return -1;
    }

    if (text[4] != '-' || text[7] != '-' ||
        text[10] != 'T' || text[13] != ':' ||
        text[16] != ':') {
        return -1;
    }

    const int positions[] = {
        0, 1, 2, 3, 5, 6, 8, 9,
        11, 12, 14, 15, 17, 18
    };

    for (size_t i = 0;
         i < sizeof(positions) / sizeof(positions[0]);
         i++) {
        if (!is_digit(text[positions[i]])) {
            return -1;
        }
    }

    if (sscanf(text, "%4d-%2d-%2dT%2d:%2d:%2d",
               &year, &month, &day,
               &hour, &minute, &second) != 6) {
        return -1;
    }

    const char *p = text + 19;

    while (isspace((unsigned char)*p)) {
        p++;
    }

    if (*p != '\0') {
        return -1;
    }

    if (year < 1 || year > 9999 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31 ||
        hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 ||
        second < 0 || second > 59) {
        return -1;
    }

    static const int month_days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    int leap = (year % 4 == 0 &&
                (year % 100 != 0 || year % 400 == 0));

    int max_day = month_days[month - 1];

    if (month == 2 && leap) {
        max_day++;
    }

    if (day > max_day) {
        return -1;
    }

    int64_t seconds =
        days_from_civil(year, (unsigned)month, (unsigned)day)
        * 86400
        + hour * 3600
        + minute * 60
        + second;

    time_t converted = (time_t)seconds;

    if ((int64_t)converted != seconds) {
        return -1;
    }

    *result = converted;

    return 0;
}

/* Read a decimal unsigned integer. */
static int read_uint(char **p, unsigned long long *value)
{
    char *end;

    while (isspace((unsigned char)**p)) {
        (*p)++;
    }

    if (**p == '-' || **p == '\0') {
        return -1;
    }

    errno = 0;
    *value = strtoull(*p, &end, 10);

    if (end == *p || errno == ERANGE) {
        return -1;
    }

    if (*end != '\0' && !isspace((unsigned char)*end)) {
        return -1;
    }

    *p = end;

    return 0;
}

/* Read a floating-point value. */
static int read_float(char **p, float *value)
{
    char *end;

    while (isspace((unsigned char)**p)) {
        (*p)++;
    }

    errno = 0;
    *value = strtof(*p, &end);

    if (end == *p || errno == ERANGE || !isfinite(*value)) {
        return -1;
    }

    if (*end != '\0' && !isspace((unsigned char)*end)) {
        return -1;
    }

    *p = end;

    return 0;
}

/* Read a hexadecimal switch value. */
static int read_hex(char **p, uint32_t *value)
{
    char *end;

    while (isspace((unsigned char)**p)) {
        (*p)++;
    }

    if ((*p)[0] != '0' ||
        ((*p)[1] != 'x' && (*p)[1] != 'X')) {
        return -1;
    }

    errno = 0;

    unsigned long number = strtoul(*p, &end, 16);

    if (end == *p + 2 ||
        errno == ERANGE ||
        number > 0xF) {
        return -1;
    }

    if (*end != '\0' && !isspace((unsigned char)*end)) {
        return -1;
    }

    *value = (uint32_t)number;
    *p = end;

    return 0;
}

/* Load and validate a scenario file. */
int scenario_load(const char *filename, scenario_t *scenario)
{
    if (filename == NULL || scenario == NULL) {
        return 1;
    }

    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        return 1;
    }

    scenario_t temp = {0};

    char line[256];

    int line_number = 0;
    int have_start = 0;
    int have_previous = 0;

    uint32_t previous_tick = 0;

    while (fgets(line, sizeof(line), file) != NULL) {

        line_number++;

        /* Detect lines that exceed the buffer. */
        if (strchr(line, '\n') == NULL) {
            int ch = fgetc(file);

            if (ch != EOF) {
                while (ch != '\n' && ch != EOF) {
                    ch = fgetc(file);
                }

                fclose(file);
                return line_number;
            }
        }

        /* Remove comments. */
        char *comment = strchr(line, '#');

        if (comment != NULL) {
            *comment = '\0';
        }

        /* Skip leading whitespace. */
        char *p = line;

        while (isspace((unsigned char)*p)) {
            p++;
        }

        /* Skip blank lines. */
        if (*p == '\0') {
            continue;
        }

        /* Read the start timestamp. */
        if (strncmp(p, "start", 5) == 0 &&
            isspace((unsigned char)p[5])) {

            if (have_start || temp.count != 0) {
                fclose(file);
                return line_number;
            }

            p += 5;

            while (isspace((unsigned char)*p)) {
                p++;
            }

            if (parse_start(p, &temp.start) != 0) {
                fclose(file);
                return line_number;
            }

            have_start = 1;
            continue;
        }

        /* Scenario entries require a start line first. */
        if (!have_start || temp.count >= SCENARIO_MAX_LINES) {
            fclose(file);
            return line_number;
        }

        scenario_line_t entry;
        unsigned long long tick;

        /* Read tick, temperature, humidity and switches. */
        if (read_uint(&p, &tick) != 0 ||
            tick > UINT32_MAX ||
            read_float(&p, &entry.temp) != 0 ||
            read_float(&p, &entry.rh) != 0 ||
            read_hex(&p, &entry.switches) != 0) {

            fclose(file);
            return line_number;
        }

        /* Reject unexpected trailing characters. */
        while (isspace((unsigned char)*p)) {
            p++;
        }

        if (*p != '\0') {
            fclose(file);
            return line_number;
        }

        /* Check sensor ranges. */
        if (entry.temp < -50.0f || entry.temp > 150.0f ||
            entry.rh < 0.0f || entry.rh > 100.0f) {

            fclose(file);
            return line_number;
        }

        entry.tick = (uint32_t)tick;

        /* Ticks must increase strictly. */
        if (have_previous && entry.tick <= previous_tick) {
            fclose(file);
            return line_number;
        }

        temp.lines[temp.count++] = entry;

        previous_tick = entry.tick;
        have_previous = 1;
    }

    if (ferror(file)) {
        fclose(file);
        return line_number + 1;
    }

    fclose(file);

    /* A start line and at least one entry are required. */
    if (!have_start || temp.count == 0) {
        return line_number + 1;
    }

    /* Replay starts at tick zero. */
    if (temp.lines[0].tick != 0) {
        return line_number + 1;
    }

    /* Only replace the caller's scenario after successful loading. */
    *scenario = temp;

    return 0;
}

/* Return the scenario entry in force at the requested tick. */
const scenario_line_t *scenario_at(const scenario_t *scenario,
                                   uint32_t tick)
{
    if (scenario == NULL ||
        scenario->count == 0 ||
        tick < scenario->lines[0].tick) {
        return NULL;
    }

    const scenario_line_t *current = &scenario->lines[0];

    for (size_t i = 1; i < scenario->count; i++) {

        if (scenario->lines[i].tick > tick) {
            break;
        }

        current = &scenario->lines[i];
    }

    return current;
}
