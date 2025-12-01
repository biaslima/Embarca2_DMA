#include "relay_hal.h"
#include "pico/stdlib.h"
#include "board_config.h"

/* ------------------------------------------------------------
 * Estados do relé (ativo em nível baixo)
 * ------------------------------------------------------------ */
#define RELAY_ON  0
#define RELAY_OFF 1

void relay_init(void)
{
#if ENABLE_RELAY
    gpio_init(PIN_RELAY);
    gpio_set_dir(PIN_RELAY, GPIO_OUT);
    relay_close(); // garante estado inicial seguro
#endif
}

void relay_open(void)
{
#if ENABLE_RELAY
    gpio_put(PIN_RELAY, RELAY_ON);
#endif
}

void relay_close(void)
{
#if ENABLE_RELAY
    gpio_put(PIN_RELAY, RELAY_OFF);
#endif
}

void relay_pulse(uint16_t duration_ms)
{
#if ENABLE_RELAY
    relay_open();
    sleep_ms(duration_ms);
    relay_close();
#endif
}
