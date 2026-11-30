#include "sensor.h"
#include "iom361_r4.h"
#include <math.h>

// Reads temperature and humidity data from the sensor
int sensor_read(uint32_t *base, time_t now, reading_t *out) {
    int rc;

    // Checks that the output pointer is valid
    if (!out) return -1;

    // Reads the raw temperature value from the sensor register
    uint32_t t = iom361_readReg(base, TEMP_REG, &rc);
    if (rc) return -1;

    // Reads the raw humidity value from the sensor register
    uint32_t h = iom361_readReg(base, HUMID_REG, &rc);
    if (rc) return -1;

    // Converts raw sensor values into temperature and humidity readings
    // Rounds both measurements to one decimal place
    *out = (reading_t) {
        now,
        roundf((t / 1048576.0 * 200 - 50) * 10) / 10,
        roundf(h / 1048576.0 * 1000) / 10
    };

    return 0;
}