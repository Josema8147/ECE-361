
#include <stdio.h>
#include <stdint.h>
#include <time.h>

#include "iom361_r4.h"
#include "sensor.h"
#include "panel.h"
#include "scenario.h"

int main(int argc, char *argv[])
{
    int result;

    // Check command-line arguments
    if (argc != 2) {
        fprintf(stderr, "Usage: ./replay scenario.txt\n");
        return 1;
    }

    // Load the scenario
    scenario_t scenario;

    result = scenario_load(argv[1], &scenario);

    if (result != 0) {
        fprintf(stderr, "ERROR: Invalid scenario at line %d\n", result);
        return 1;
    }

    // Initialize I/O module with 4 switches and 4 LEDs
    uint32_t *base = iom361_initialize(4, 4, &result);

    if (result != 0 || base == NULL) {
        fprintf(stderr, "ERROR: Could not initialize I/O module\n");
        return 1;
    }

    // Turn off LED display printing
    iom361_set_display(false);

    uint32_t previous_switches = 0;

    // Get the final tick
    uint32_t last_tick =
        scenario.lines[scenario.count - 1].tick;

    // Replay every tick
    for (uint64_t tick = 0; tick <= last_tick; tick++) {

        // Find the scenario values in force
        const scenario_line_t *entry =
            scenario_at(&scenario, (uint32_t)tick);

        if (entry == NULL) {
            fprintf(stderr, "ERROR: No scenario entry at tick %llu\n",
                    (unsigned long long)tick);
            return 1;
        }

        // Set the simulated sensor and switches
        _iom361_set_sensor1(entry->temp, entry->rh);
        _iom361_set_switches(entry->switches);

        // Calculate timestamp
        time_t now = scenario.start + (time_t)tick;

        // Read sensor
        reading_t reading;

        result = sensor_read(base, now, &reading);

        if (result != 0) {
            fprintf(stderr, "ERROR: Sensor read failed\n");
            return 1;
        }

        // Read switches through the register
        uint32_t switches =
            iom361_readReg(base, SWITCHES_REG, &result);

        if (result != 0) {
            fprintf(stderr, "ERROR: Switch read failed\n");
            return 1;
        }

        // Detect newly pressed switches
        uint32_t pressed =
            panel_pressed(switches, previous_switches);

        // Toggle the corresponding LEDs
        for (int k = 0; k < 4; k++) {

            if (pressed & ((uint32_t)1 << k)) {

                result = panel_toggle(base, k);

                if (result != 0) {
                    fprintf(stderr, "ERROR: LED toggle failed\n");
                    return 1;
                }
            }
        }

        // Read the current LED register
        uint32_t leds =
            iom361_readReg(base, LEDS_REG, &result);

        if (result != 0) {
            fprintf(stderr, "ERROR: LED read failed\n");
            return 1;
        }

        // Convert timestamp to UTC
        struct tm *utc = gmtime(&reading.t);

        if (utc == NULL) {
            fprintf(stderr, "ERROR: Invalid timestamp\n");
            return 1;
        }

        char timestamp[32];

        if (strftime(timestamp, sizeof(timestamp),
                     "%Y-%m-%d %H:%M:%S", utc) == 0) {
            fprintf(stderr, "ERROR: Could not format timestamp\n");
            return 1;
        }

        // Print one line of output
        printf("%s temp=%.1f rh=%.1f switches=0x%X "
               "pressed=0x%X leds=0x%X\n",
               timestamp,
               reading.temp_c,
               reading.rh_pct,
               (unsigned)switches,
               (unsigned)pressed,
               (unsigned)leds);

        // Remember switches for the next tick
        previous_switches = switches;
    }

    return 0;
}
