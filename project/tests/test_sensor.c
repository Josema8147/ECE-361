
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include "sensor.h"
#include "iom361_r4.h"

/* Keep track of successful and failed checks. */
static int passed = 0;
static int failed = 0;

/* Check a condition and update the test counters. */
static void check(bool condition, const char *message)
{
    if (condition) {
        printf("PASS: %s\n", message);
        passed++;
    } else {
        printf("FAIL: %s\n", message);
        failed++;
    }
}

/* Compare floating-point values using a small tolerance. */
static bool nearly_equal(float actual, float expected)
{
    return fabsf(actual - expected) < 0.001f;
}

/* Set simulated sensor values and verify the converted readings. */
static void test_reading(uint32_t *base,
                         float temp, float rh,
                         float expected_temp,
                         float expected_rh,
                         time_t timestamp)
{
    reading_t reading = {0};

    /* Set the simulated temperature and humidity registers. */
    _iom361_set_sensor1(temp, rh);

    /* Read and convert the raw sensor values. */
    int result = sensor_read(base, timestamp, &reading);

    check(result == 0, "Sensor read successful");

    /* Verify temperature, humidity, and timestamp. */
    check(nearly_equal(reading.temp, expected_temp),
          "Temperature conversion");

    check(nearly_equal(reading.rh, expected_rh),
          "Humidity conversion");

    check(reading.timestamp == timestamp,
          "Timestamp preserved");
}

int main(void)
{
    int rc;

    /* Initialize four switches and two LEDs. */
    uint32_t *base = iom361_initialize(4, 2, &rc);

    check(base != NULL && rc == 0,
          "I/O module initialization");

    /* Stop testing if initialization fails. */
    if (base == NULL || rc != 0) {
        printf("\n%d passed, %d failed\n", passed, failed);
        return 1;
    }

    /* Disable automatic hardware display output. */
    iom361_set_display(false);

    /* Use a fixed timestamp for repeatable tests. */
    time_t timestamp = (time_t)1791273600;

    /* Test normal temperature and humidity. */
    test_reading(base, 19.0f, 60.0f,
                 19.0f, 60.0f, timestamp);

    /* Test the lower humidity boundary. */
    test_reading(base, 0.0f, 0.0f,
                 0.0f, 0.0f, timestamp);

    /* Test the upper humidity boundary. */
    test_reading(base, 25.0f, 100.0f,
                 25.0f, 100.0f, timestamp);

    /* Test temperature conversion at 100 degrees Celsius. */
    test_reading(base, 100.0f, 50.0f,
             100.0f, 50.0f, timestamp);

    /* Test rounding down to one decimal place. */
    test_reading(base, 19.24f, 60.24f,
                 19.2f, 60.2f, timestamp);

    /* Test rounding up to one decimal place. */
    test_reading(base, 19.26f, 60.26f,
                 19.3f, 60.3f, timestamp);

    /* Test the yeast pitching temperature threshold. */
    test_reading(base, 22.0f, 65.0f,
                 22.0f, 65.0f, timestamp);

    /* Test the active fermentation heating threshold. */
    test_reading(base, 18.5f, 65.0f,
                 18.5f, 65.0f, timestamp);

    /* Test the active fermentation cooling threshold. */
    test_reading(base, 19.5f, 65.0f,
                 19.5f, 65.0f, timestamp);

    /* Test the crash cooling target temperature. */
    test_reading(base, 2.0f, 70.0f,
                 2.0f, 70.0f, timestamp);

    /* Test the conditioning heating threshold. */
    test_reading(base, 1.0f, 70.0f,
                 1.0f, 70.0f, timestamp);

    /* Test the conditioning cooling threshold. */
    test_reading(base, 3.0f, 70.0f,
                 3.0f, 70.0f, timestamp);

    /* Verify that a different timestamp is preserved. */
    test_reading(base, 19.0f, 60.0f,
                 19.0f, 60.0f, timestamp + 59);

    /* Verify that invalid arguments are rejected. */
    reading_t reading = {0};

    check(sensor_read(NULL, timestamp, &reading) != 0,
          "Reject invalid base address");

    check(sensor_read(base, timestamp, NULL) != 0,
          "Reject NULL output pointer");

    /* Display the final test results. */
    printf("\n%d passed, %d failed\n", passed, failed);

    return failed == 0 ? 0 : 1;
}
