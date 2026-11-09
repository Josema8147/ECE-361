
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>

#include "../sensor.h"
#include "../panel.h"
#include "../scenario.h"
#include "iom361_r4.h"

static int failures = 0;
static int tests = 0;

static void check(int condition, const char *name)
{
    tests++;

    if (condition) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

static int write_scenario(const char *filename, const char *contents)
{
    FILE *file = fopen(filename, "w");

    if (file == NULL) {
        perror("Could not create test scenario");
        return -1;
    }

    int result = fputs(contents, file);

    if (fclose(file) != 0 || result == EOF) {
        return -1;
    }

    return 0;
}

static void test_sensor(void)
{
    int result;
    uint32_t *base = iom361_initialize(4, 4, &result);

    check(base != NULL && result == 0, "Initialize sensor test");

    if (base == NULL || result != 0) {
        return;
    }

    // Test temperature conversion at 91.0 C
    _iom361_set_sensor1(91.0f, 40.0f);

    reading_t reading;

    result = sensor_read(base, (time_t)1000, &reading);

    check(result == 0 &&
          reading.t == (time_t)1000 &&
          reading.temp_c == 91.0f,
          "Sensor reads 91.0 C");

    // Test that a failed read changes nothing
    reading.t = (time_t)1234;
    reading.temp_c = 12.3f;
    reading.rh_pct = 45.6f;

    reading_t original = reading;

    // Invalid base should produce an I/O error
    result = sensor_read(base + 1, (time_t)9999, &reading);

    check(result != 0 &&
          reading.t == original.t &&
          reading.temp_c == original.temp_c &&
          reading.rh_pct == original.rh_pct,
          "Failed sensor read changes nothing");
}

static void test_panel_changes(void)
{
    check(panel_pressed(0x1, 0x0) == 0x1,
          "Detect newly pressed switch");

    check(panel_released(0x0, 0x1) == 0x1,
          "Detect released switch");

    check(panel_pressed(0x1, 0x1) == 0,
          "Held switch is not newly pressed");

    check(panel_released(0x1, 0x1) == 0,
          "Held switch is not released");

    check(panel_pressed(0x3, 0x1) == 0x2,
          "Detect one new switch among held switches");
}

static void test_panel_leds(void)
{
    int result;
    uint32_t *base = iom361_initialize(4, 4, &result);

    check(base != NULL && result == 0, "Initialize LED test");

    if (base == NULL || result != 0) {
        return;
    }

    iom361_set_display(false);

    // Start with LEDs 0 and 1 on
    iom361_writeReg(base, LEDS_REG, 0x3, &result);

    check(result == 0, "Initialize LED register");

    // Turn on LED 2
    result = panel_led(base, 2, 1);

    uint32_t leds = iom361_readReg(base, LEDS_REG, &result);

    check(result == 0 && leds == 0x7,
          "panel_led turns on one LED and preserves others");

    // Turn off LED 1
    result = panel_led(base, 1, 0);

    leds = iom361_readReg(base, LEDS_REG, &result);

    check(result == 0 && leds == 0x5,
          "panel_led turns off one LED and preserves others");

    // Toggle LED 0
    result = panel_toggle(base, 0);

    leds = iom361_readReg(base, LEDS_REG, &result);

    check(result == 0 && leds == 0x4,
          "panel_toggle turns off selected LED");

    // Toggle LED 3
    result = panel_toggle(base, 3);

    leds = iom361_readReg(base, LEDS_REG, &result);

    check(result == 0 && leds == 0xC,
          "panel_toggle turns on selected LED");

    check(panel_led(base, -1, 1) == -1,
          "panel_led rejects negative LED number");

    check(panel_led(base, 32, 1) == -1,
          "panel_led rejects LED number above 31");

    check(panel_toggle(base, -1) == -1,
          "panel_toggle rejects negative LED number");

    check(panel_toggle(base, 32) == -1,
          "panel_toggle rejects LED number above 31");
}

static void test_scenarios(void)
{
    scenario_t scenario;

    // Comments and blank lines
    check(write_scenario("tests/scenario_comments.txt",
        "# Example scenario\n"
        "\n"
        "start 2026-10-06T08:00:00\n"
        "\n"
        "# First reading\n"
        "0 21.5 40.0 0x1\n"
        "\n"
        "2 22.0 42.0 0x3\n") == 0,
        "Create scenario with comments and blank lines");

    int result = scenario_load("tests/scenario_comments.txt",
                               &scenario);

    check(result == 0,
          "Load scenario with comments and blank lines");

    if (result == 0) {
        const scenario_line_t *first = scenario_at(&scenario, 0);
        const scenario_line_t *middle = scenario_at(&scenario, 1);
        const scenario_line_t *second = scenario_at(&scenario, 2);

        check(first != NULL &&
              middle != NULL &&
              second != NULL &&
              first->temp == 21.5f &&
              middle->temp == 21.5f &&
              middle->switches == 0x1 &&
              second->temp == 22.0f,
              "Scenario values hold between lines");
    }

    // Missing start line
    check(write_scenario("tests/scenario_no_start.txt",
        "0 21.5 40.0 0x1\n") == 0,
        "Create scenario without start");

    result = scenario_load("tests/scenario_no_start.txt", &scenario);

    check(result != 0,
          "Reject scenario without start line");

    // Missing field
    check(write_scenario("tests/scenario_missing_field.txt",
        "start 2026-10-06T08:00:00\n"
        "0 21.5 40.0\n") == 0,
        "Create scenario with missing field");

    result = scenario_load("tests/scenario_missing_field.txt",
                           &scenario);

    check(result == 2,
          "Reject scenario with missing field");

    // Ticks do not increase
    check(write_scenario("tests/scenario_bad_ticks.txt",
        "start 2026-10-06T08:00:00\n"
        "0 21.5 40.0 0x1\n"
        "2 22.0 42.0 0x3\n"
        "1 23.0 45.0 0x7\n") == 0,
        "Create scenario with non-increasing ticks");

    result = scenario_load("tests/scenario_bad_ticks.txt",
                           &scenario);

    check(result == 4,
          "Reject scenario with non-increasing ticks");
}

int main(void)
{
    printf("\nHW06 Unit Tests\n\n");

    test_sensor();
    test_panel_changes();
    test_panel_leds();
    test_scenarios();

    printf("\n%d tests run, %d failures\n",
           tests, failures);

    return failures == 0 ? 0 : 1;
}
