#ifndef REPORT_H
#define REPORT_H

#include "store.h"
#include <stdio.h>

// Prints a report of stored records within the specified time range
int report_print(const store_t *, time_t, time_t, FILE *);

#endif