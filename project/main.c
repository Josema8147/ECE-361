
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <inttypes.h>
#include <errno.h>
#include <ctype.h>
#include <math.h>

#include "iom361_r4.h"
#include "sensor.h"
#include "fsm.h"
#include "status.h"
#include "store.h"
#include "aux.h"
#include "report.h"

// Stores the input values for a scenario tick
typedef struct {
    long long tick;
    float temp;
    float rh;
    uint32_t switches;
} scenario_row_t;

// Stores the current controller information
typedef struct {
    uint32_t *base;
    state_t state;
    bool yeast;
    unsigned leds;
    uint32_t previous_switches;
    store_t *store;
    aux_t *history;
    bool report_mode;
} controller_t;

// Removes comments and leading whitespace from a scenario line
static char *clean_line(char *line)
{
    char *comment = strchr(line, '#');

    if (comment)
        *comment = '\0';

    while (isspace((unsigned char)*line))
        line++;

    return line;
}

// Converts a string into a Unix timestamp
static bool parse_timestamp(const char *text, time_t *result)
{
    char *end;

    errno = 0;

    intmax_t value = strtoimax(text, &end, 10);

    if (errno != 0 || end == text)
        return false;

    while (isspace((unsigned char)*end))
        end++;

    if (*end != '\0')
        return false;

    time_t timestamp = (time_t)value;

    if ((intmax_t)timestamp != value)
        return false;

    *result = timestamp;

    return true;
}

// Calculates the timestamp while checking for overflow
static bool tick_timestamp(time_t start,
                           long long tick,
                           time_t *result)
{
    intmax_t value = (intmax_t)start;

    if (tick < 0 || value > INTMAX_MAX - tick)
        return false;

    value += tick;

    time_t timestamp = (time_t)value;

    if ((intmax_t)timestamp != value)
        return false;

    *result = timestamp;

    return true;
}

// Converts a timestamp into a formatted UTC string
static bool format_utc(time_t timestamp,
                       char *buffer,
                       size_t capacity)
{
    struct tm *utc = gmtime(&timestamp);

    if (!utc)
        return false;

    return strftime(buffer, capacity,
                    "%Y-%m-%d %H:%M:%S",
                    utc) != 0;
}

// Reads the start timestamp from the scenario file
static int read_start(FILE *file, time_t *start)
{
    char line[256];

    while (fgets(line, sizeof line, file)) {
        char *text = clean_line(line);

        if (*text == '\0')
            continue;

        if (strncmp(text, "start", 5) != 0 ||
            !isspace((unsigned char)text[5]))
            return -1;

        if (!parse_timestamp(text + 5, start))
            return -1;

        return 0;
    }

    return -1;
}

// Reads the next non-comment scenario row
static int read_row(FILE *file, scenario_row_t *row)
{
    char line[256];

    while (fgets(line, sizeof line, file)) {
        char *text = clean_line(line);

        if (*text == '\0')
            continue;

        unsigned switches;
        char extra;

        int fields = sscanf(
            text,
            "%lld %f %f %x %c",
            &row->tick,
            &row->temp,
            &row->rh,
            &switches,
            &extra
        );

        // Rejects incomplete or invalid scenario rows
        if (fields != 4)
            return -1;

        if (row->tick < 0 ||
            !isfinite(row->temp) ||
            !isfinite(row->rh) ||
            row->temp < -50.0f ||
            row->temp > 150.0f ||
            row->rh < 0.0f ||
            row->rh > 100.0f ||
            switches > 0xFu)
            return -1;

        row->switches = (uint32_t)switches;

        return 1;
    }

    return ferror(file) ? -1 : 0;
}

// Returns the RGB register value associated with each state
static uint32_t state_rgb(state_t state)
{
    switch (state) {
        case IDLE:
            return build_rgb_reg(1, 128, 128, 128);

        case PITCH:
            return build_rgb_reg(1, 255, 255, 0);

        case ACTIVE:
            return build_rgb_reg(1, 0, 255, 0);

        case CRASH_COOL:
            return build_rgb_reg(1, 0, 0, 255);

        case CONDITION:
            return build_rgb_reg(1, 0, 255, 255);
    }

    return build_rgb_reg(0, 0, 0, 0);
}

// Writes the actuator and RGB values to the hardware
static int update_outputs(controller_t *c)
{
    int rc;

    iom361_writeReg(
        c->base,
        LEDS_REG,
        c->leds,
        &rc
    );

    if (rc != 0)
        return -1;

    iom361_writeReg(
        c->base,
        RGB_LED_REG,
        state_rgb(c->state),
        &rc
    );

    if (rc != 0)
        return -1;

    return 0;
}

// Prints a single timestamped controller trace
static int print_trace(const record_t *record,
                       unsigned leds)
{
    char timestamp[32];

    if (!format_utc(record->reading.timestamp,
                    timestamp, sizeof timestamp))
        return -1;

    if (printf(
        "%s state=%s temp=%.1f rh=%.1f "
        "leds=0x%X status=0x%08" PRIX32 "\n",
        timestamp,
        state_name(record->state),
        record->reading.temp,
        record->reading.rh,
        leds,
        record->status
    ) < 0)
        return -1;

    return 0;
}

// Executes one simulated second of controller operation
static int run_tick(controller_t *c,
                    const scenario_row_t *input,
                    time_t start,
                    long long tick)
{
    time_t timestamp;

    if (!tick_timestamp(start, tick, &timestamp))
        return -1;

    // Updates the simulated environmental inputs
    _iom361_set_sensor1(input->temp, input->rh);
    _iom361_set_switches(input->switches);

    // Reads the temperature and humidity registers
    reading_t reading;

    if (sensor_read(c->base, timestamp, &reading) != 0)
        return -1;

    // Reads the switch register
    int rc;

    uint32_t switches = iom361_readReg(
        c->base,
        SWITCHES_REG,
        &rc
    );

    if (rc != 0)
        return -1;

    // Detects switches that changed from zero to one
    uint32_t rising =
        switches & ~c->previous_switches;

    c->previous_switches = switches;

    // Determines the current event
    event_t event = fsm_event(
        c->state,
        reading.temp,
        rising
    );

    // Retrieves the next state and action
    state_t old_state = c->state;

    state_t next = fsm_next(old_state, event);

    action_t action = fsm_action(old_state, event);

    // Executes the transition action
    fsm_apply_action(
        action,
        &c->yeast,
        &c->leds
    );

    c->state = next;

    // Records every actual phase change
    if (old_state != c->state) {
        phase_t phase = {
            .tick = tick,
            .from = old_state,
            .to = c->state
        };

        if (aux_push(c->history, phase) != 0)
            return -1;
    }

    // Determines the actuator output for the current state
    c->leds = fsm_leds(
        c->state,
        reading.temp,
        c->leds
    );

    // Updates the simulated hardware outputs
    if (update_outputs(c) != 0)
        return -1;

    // Creates the packed controller status
    status_t status = {
        .state = c->state,
        .heat = (c->leds & 0x1u) != 0,
        .glycol = (c->leds & 0x2u) != 0,
        .yeast = c->yeast
    };

    // Creates a timestamped record for the BST
    record_t record = {
        .reading = reading,
        .state = c->state,
        .status = status_pack(status)
    };

    if (store_insert(c->store, record) != 0)
        return -1;

    // Suppresses trace output when generating a report
    if (!c->report_mode) {
        if (print_trace(&record, c->leds) != 0)
            return -1;
    }

    return 0;
}

// Replays every tick through the final scenario row
static int replay_scenario(FILE *file,
                           controller_t *c)
{
    time_t start;

    if (read_start(file, &start) != 0) {
        fprintf(stderr, "Invalid scenario start time\n");
        return -1;
    }

    scenario_row_t current;
    scenario_row_t next;

    int result = read_row(file, &current);

    // Requires the first scenario reading at tick zero
    if (result != 1 || current.tick != 0) {
        fprintf(stderr, "Scenario must begin at tick 0\n");
        return -1;
    }

    while (true) {
        result = read_row(file, &next);

        if (result < 0) {
            fprintf(stderr, "Invalid scenario row\n");
            return -1;
        }

        // Processes the final scenario tick
        if (result == 0) {
            return run_tick(
                c, &current, start, current.tick
            );
        }

        // Requires strictly increasing scenario ticks
        if (next.tick <= current.tick) {
            fprintf(stderr,
                    "Scenario ticks must increase\n");
            return -1;
        }

        // Holds the current input values until the next row
        for (long long tick = current.tick;
             tick < next.tick;
             tick++) {

            if (run_tick(c, &current, start, tick) != 0) {
                fprintf(stderr,
                        "Controller failed at tick %lld\n",
                        tick);
                return -1;
            }
        }

        current = next;
    }
}

// Prints phase changes from newest to oldest
static void print_history(aux_t *history)
{
    phase_t phase;

    printf("Phase history (newest first):\n");

    if (aux_is_empty(history)) {
        printf("No phase changes\n");
        return;
    }

    while (aux_pop(history, &phase)) {
        printf(
            "tick=%lld %s -> %s\n",
            phase.tick,
            state_name(phase.from),
            state_name(phase.to)
        );
    }
}

// Displays the supported command-line arguments
static void print_usage(const char *program)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s scenario.txt\n"
            "  %s scenario.txt --report t0 t1\n",
            program, program);
}

int main(int argc, char *argv[])
{
    bool report_mode = false;

    time_t t0 = 0;
    time_t t1 = 0;

    // Validates the command-line arguments
    if (argc == 5 &&
        strcmp(argv[2], "--report") == 0) {

        report_mode = true;

        if (!parse_timestamp(argv[3], &t0) ||
            !parse_timestamp(argv[4], &t1)) {
            fprintf(stderr, "Invalid report timestamps\n");
            return EXIT_FAILURE;
        }

    } else if (argc != 2) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    // Opens the scenario file
    FILE *file = fopen(argv[1], "r");

    if (!file) {
        perror("Unable to open scenario");
        return EXIT_FAILURE;
    }

    // Initializes the simulated hardware
    int rc;

    uint32_t *base = iom361_initialize(4, 2, &rc);

    if (!base || rc != 0) {
        fprintf(stderr,
                "Hardware initialization failed: %d\n",
                rc);

        fclose(file);

        return EXIT_FAILURE;
    }

    // Prevents hardware display messages from mixing with output
    iom361_set_display(false);

    // Initializes the controller and opaque data structures
    controller_t controller = {
        .base = base,
        .state = IDLE,
        .yeast = false,
        .leds = 0,
        .previous_switches = 0,
        .store = store_create(),
        .history = aux_create(),
        .report_mode = report_mode
    };

    int result = EXIT_FAILURE;

    // Checks whether both data structures were created
    if (!controller.store || !controller.history) {
        fprintf(stderr,
                "Unable to allocate controller storage\n");

        goto cleanup;
    }

    // Executes the scenario
    if (replay_scenario(file, &controller) != 0) {
        fprintf(stderr, "Scenario replay failed\n");
        goto cleanup;
    }

    // Prints either the report or the phase history
    if (report_mode) {
        if (report_print(controller.store,
                         t0, t1, stdout) != 0) {
            fprintf(stderr, "Report generation failed\n");
            goto cleanup;
        }
    } else {
        print_history(controller.history);
    }

    result = EXIT_SUCCESS;

cleanup:

    // Releases all dynamically allocated controller storage
    store_destroy(controller.store);
    aux_destroy(controller.history);

    fclose(file);

    return result;
}
