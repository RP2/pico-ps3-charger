/*
 * PS3 Pico Charger - Status LED
 *
 * The LED backend is chosen by the Pico SDK board definition:
 *
 *   - Boards with PICO_DEFAULT_WS2812_PIN (for example the Waveshare
 *     RP2040-Zero, GP16): a single WS2812 RGB LED driven by PIO1.
 *     PIO0 stays reserved for PIO-USB.
 *   - Boards with PICO_DEFAULT_LED_PIN (for example the Raspberry Pi
 *     Pico, GP25): a plain GPIO LED.
 *   - Boards with neither: no status LED, the calls do nothing.
 *
 * Select the board with -DPICO_BOARD=<board> when running cmake.
 */

#ifndef LED_H
#define LED_H

#include <stdbool.h>

// Call after the system clock is set.
void led_init(void);

// on = LED lit (green on a WS2812), off = dark.
void led_set(bool on);

#endif /* LED_H */
