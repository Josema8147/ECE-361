#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h>
#include <time.h>

// Stores a sensor reading with its timestamp, temperature and humidity
typedef struct { time_t timestamp; float temp, rh; } reading_t;

// Reads sensor data and stores the result in the output structure
int sensor_read(uint32_t *base, time_t now, reading_t *out);

#endif