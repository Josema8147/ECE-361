#ifndef BITS_H
#define BITS_H

#include <stdint.h>

// Prints a binary representation of a value using the specified width
void print_binary(uint32_t x, int width);

// Extracts a bit field from a word using its position and width
uint32_t get_field(uint32_t word, int pos, int width);

// Sets a bit field in a word to the specified value
uint32_t set_field(uint32_t word, int pos, int width, uint32_t value);

// Extends a signed value to 32 bits while preserving its sign
int32_t sign_extend(uint32_t value, int width);

#endif