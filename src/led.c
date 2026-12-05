#include "led.h"

#include "pico/stdlib.h"

#if defined(PICO_DEFAULT_WS2812_PIN)

#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

#define LED_GREEN_LEVEL  24  // dim, the onboard LED is bright

static void put_pixel(uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t const grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
    pio_sm_put_blocking(pio1, 0, grb << 8);
}

void led_init(void)
{
    pio_sm_set_enabled(pio1, 0, false);
    pio_clear_instruction_memory(pio1);

    uint const offset = pio_add_program(pio1, &ws2812_program);

    pio_sm_config c = ws2812_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, PICO_DEFAULT_WS2812_PIN);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / (800000.0f * 10.0f));

    pio_gpio_init(pio1, PICO_DEFAULT_WS2812_PIN);
    pio_sm_set_consecutive_pindirs(pio1, 0, PICO_DEFAULT_WS2812_PIN, 1, true);
    pio_sm_init(pio1, 0, offset, &c);
    pio_sm_set_enabled(pio1, 0, true);

    put_pixel(0, 0, 0);
}

void led_set(bool on)
{
    put_pixel(0, on ? LED_GREEN_LEVEL : 0, 0);
}

#elif defined(PICO_DEFAULT_LED_PIN)

void led_init(void)
{
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 0);
}

void led_set(bool on)
{
    gpio_put(PICO_DEFAULT_LED_PIN, on);
}

#else

void led_init(void) {}
void led_set(bool on) { (void)on; }

#endif
