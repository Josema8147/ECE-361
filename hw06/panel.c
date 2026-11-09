
#include <stdint.h>

#include "panel.h"
#include "iom361_r4.h"

// Return switches that changed from off to on
uint32_t panel_pressed(uint32_t now, uint32_t before)
{
    return now & ~before;
}

// Return switches that changed from on to off
uint32_t panel_released(uint32_t now, uint32_t before)
{
    return before & ~now;
}

// Turn LED n on or off without changing other LEDs
int panel_led(uint32_t *base, int n, int on)
{
    uint32_t led_value;
    uint32_t mask;
    int result;

    // Check that n is between 0 and 31
    if (n < 0 || n > 31) {
        return -1;
    }

    // Create a mask for LED n
    mask = (uint32_t)1 << n;

    // Read the current LED register
    led_value = iom361_readReg(base, LEDS_REG, &result);

    if (result != 0) {
        return result;
    }

    // Turn the selected LED on or off
    if (on) {
        led_value |= mask;
    } else {
        led_value &= ~mask;
    }

    // Write the updated LED register
    iom361_writeReg(base, LEDS_REG, led_value, &result);

    return result;
}

// Toggle LED n without changing other LEDs
int panel_toggle(uint32_t *base, int n)
{
    uint32_t led_value;
    uint32_t mask;
    int result;

    // Check that n is between 0 and 31
    if (n < 0 || n > 31) {
        return -1;
    }

    // Create a mask for LED n
    mask = (uint32_t)1 << n;

    // Read the current LED register
    led_value = iom361_readReg(base, LEDS_REG, &result);

    if (result != 0) {
        return result;
    }

    // Toggle LED n
    led_value ^= mask;

    // Write the updated LED register
    iom361_writeReg(base, LEDS_REG, led_value, &result);

    return result;
}