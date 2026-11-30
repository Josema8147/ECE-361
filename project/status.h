#ifndef STATUS_H
#define STATUS_H

#include <stdint.h>
#include <stdbool.h>
#include "fsm.h"

// Defines the bit positions and widths of each status field
#define STATUS_STATE_POS     0
#define STATUS_STATE_WIDTH   3

#define STATUS_HEAT_POS      3
#define STATUS_HEAT_WIDTH    1

#define STATUS_GLYCOL_POS    4
#define STATUS_GLYCOL_WIDTH  1

#define STATUS_YEAST_POS     5
#define STATUS_YEAST_WIDTH   1

// Stores the current fermentation state and controller outputs
typedef struct {
    state_t state;
    bool heat;
    bool glycol;
    bool yeast;
} status_t;

// Packs controller information into a 32-bit word
uint32_t status_pack(status_t status);

// Extracts controller information from a 32-bit word
status_t status_unpack(uint32_t word);

#endif