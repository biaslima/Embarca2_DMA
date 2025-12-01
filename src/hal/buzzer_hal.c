#include "buzzer_hal.h"
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "board_config.h"

/* ------------------------------------------------------------
 * Configurações de PWM
 * ------------------------------------------------------------ */
#define BUZZER_DIVCLK 16.0f
#define BUZZER_WRAP 59609
#define BUZZER_DUTY (BUZZER_WRAP / 2)

#if ENABLE_BUZZER
static uint slice_num = 0;
#endif

void buzzer_init(void)
{
#if ENABLE_BUZZER
    gpio_set_function(PIN_BUZZER, GPIO_FUNC_PWM);
    slice_num = pwm_gpio_to_slice_num(PIN_BUZZER);
    pwm_set_clkdiv(slice_num, BUZZER_DIVCLK);
    pwm_set_wrap(slice_num, BUZZER_WRAP);
    pwm_set_chan_level(slice_num, pwm_gpio_to_channel(PIN_BUZZER), 0);
    pwm_set_enabled(slice_num, true);
#endif
}

void buzzer_on(void)
{
#if ENABLE_BUZZER
    pwm_set_gpio_level(PIN_BUZZER, BUZZER_DUTY);
#endif
}

void buzzer_off(void)
{
#if ENABLE_BUZZER
    pwm_set_gpio_level(PIN_BUZZER, 0);
#endif
}

void buzzer_beep(uint16_t duration_ms)
{
#if ENABLE_BUZZER
    buzzer_on();
    sleep_ms(duration_ms);
    buzzer_off();
#endif
}

/* ------------------------------------------------------------
 * Padrões de Notificação
 * ------------------------------------------------------------ */
void buzzer_notify_success(void)
{
#if ENABLE_BUZZER
    buzzer_beep(200);
#endif
}

void buzzer_notify_error(void)
{
#if ENABLE_BUZZER
    for (int i = 0; i < 3; i++) {
        buzzer_beep(100);
        sleep_ms(50);
    }
#endif
}

void buzzer_notify_wifi_connect(void)
{
#if ENABLE_BUZZER
    buzzer_beep(150);
    sleep_ms(50);
    buzzer_beep(150);
#endif
}
