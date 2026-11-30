#include "status.h"
#include "bits.h"

// Packs the status fields into a single 32-bit word
uint32_t status_pack(status_t status)
{
    uint32_t word = 0;

    // Stores the state field in its assigned bit positions
    word = set_field(word, STATUS_STATE_POS,
                     STATUS_STATE_WIDTH, status.state);

    // Stores the heat field
    word = set_field(word, STATUS_HEAT_POS,
                     STATUS_HEAT_WIDTH, status.heat);

    // Stores the glycol field
    word = set_field(word, STATUS_GLYCOL_POS,
                     STATUS_GLYCOL_WIDTH, status.glycol);

    // Stores the yeast field
    word = set_field(word, STATUS_YEAST_POS,
                     STATUS_YEAST_WIDTH, status.yeast);

    return word;
}

// Extracts the individual status fields from a 32-bit word
status_t status_unpack(uint32_t word)
{
    status_t status;

    // Extracts the state field and converts it to state_t
    status.state = (state_t)get_field(
        word, STATUS_STATE_POS, STATUS_STATE_WIDTH);

    // Extracts the heat field
    status.heat = get_field(
        word, STATUS_HEAT_POS, STATUS_HEAT_WIDTH);

    // Extracts the glycol field
    status.glycol = get_field(
        word, STATUS_GLYCOL_POS, STATUS_GLYCOL_WIDTH);

    // Extracts the yeast field
    status.yeast = get_field(
        word, STATUS_YEAST_POS, STATUS_YEAST_WIDTH);

    return status;
}