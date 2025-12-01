#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "pico/stdlib.h"
#include "serial_hal.h"

#define SERIAL_BUFFER_SIZE 64

static char rx_buffer[SERIAL_BUFFER_SIZE];
static int rx_index = 0;


/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
void serial_init(void)
{
    memset(rx_buffer, 0, SERIAL_BUFFER_SIZE);
    rx_index = 0;
}


/* ------------------------------------------------------------
 *  Coleta não-bloqueante de uma linha do terminal
 * ------------------------------------------------------------ */
bool serial_poll_line(char* out_buffer, size_t max_len)
{
    int c = getchar_timeout_us(0);

    if (c == PICO_ERROR_TIMEOUT)
        return false;

    /* Backspace */
    if (c == 127 || c == 8) {
        if (rx_index > 0) {
            rx_index--;
            rx_buffer[rx_index] = '\0';
            printf("\b \b");
        }
        return false;
    }

    /* Enter */
    if (c == '\n' || c == '\r') {
        if (rx_index > 0) {
            printf("\n");

            strncpy(out_buffer, rx_buffer, max_len - 1);
            out_buffer[max_len - 1] = '\0';

            memset(rx_buffer, 0, SERIAL_BUFFER_SIZE);
            rx_index = 0;
            return true;
        }
        return false;
    }

    /* Caracteres normais */
    if (isprint(c) && rx_index < (SERIAL_BUFFER_SIZE - 1)) {
        c = toupper(c);
        rx_buffer[rx_index++] = (char)c;
        putchar(c);
    }

    return false;
}
