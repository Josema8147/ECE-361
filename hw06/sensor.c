
#include <stdint.h>
#include <time.h>
#include <math.h>

#include "sensor.h"
#include "iom361_r4.h"

#define SENSOR_MASK 0xFFFFF

int sensor_read(uint32_t *base, time_t now, reading_t *r)
{
    uint32_t temp_raw;
    uint32_t humid_raw;

    int result;

    // Read temperature register
    temp_raw = iom361_readReg(base, TEMP_REG, &result);

    if (result != 0) {
        return result;
    }

    // Read humidity register
    humid_raw = iom361_readReg(base, HUMID_REG, &result);

    if (result != 0) {
        return result;
    }

    // Keep only bits 19 through 0
    temp_raw &= SENSOR_MASK;
    humid_raw &= SENSOR_MASK;

    // Convert raw values using the formulas from iom361_r4.h
    float temp = ((float)temp_raw / 1048576.0f) * 200.0f - 50.0f;
    float humidity = ((float)humid_raw / 1048576.0f) * 100.0f;

    // Round to one decimal place
    temp = roundf(temp * 10.0f) / 10.0f;
    humidity = roundf(humidity * 10.0f) / 10.0f;

    // Store results
    r->t = now;
    r->temp_c = temp;
    r->rh_pct = humidity;

    return 0;
}