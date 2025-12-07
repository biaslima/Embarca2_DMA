#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

// Módulos
#include "ui_controller.h"
#include "network_manager.h"
#include "access_controller.h"
#include "rfid_hal.h"
#include "serial_hal.h"
#include "pico/cyw43_arch.h"
#include "lib/display/st7735.h"
#include "lib/display/fonts.h"

// ------------------------------------------------------------
//  Callbacks
// ------------------------------------------------------------
void on_wifi_status_change(bool connected) {
    ui_update_network_status(connected);
}


int main() {
    stdio_init_all();
    sleep_ms(2000);   // Estabiliza USB serial

    printf("=== SafeWay – Controle de Acesso v5.0 ===\n");

    // --------------------------------------------------------
    //  Inicialização de Hardware
    // --------------------------------------------------------
    ui_init();
    ui_show_idle();
    serial_init();

    // Configuração do SPI para o Display ST7735
    spi_init(LCD_SPI_PORT, 4000 * 1000);
    gpio_set_function(LCD_SCK, GPIO_FUNC_SPI);
    gpio_set_function(LCD_MOSI, GPIO_FUNC_SPI);
    gpio_init(LCD_RST);
    gpio_set_dir(LCD_RST, GPIO_OUT);
    gpio_init(LCD_CS);
    gpio_set_dir(LCD_CS, GPIO_OUT);
    gpio_init(LCD_DC);
    gpio_set_dir(LCD_DC, GPIO_OUT);

    ST7735_Init();
    ST7735_FillScreen(ST7735_BLACK);


    if (!rfid_init()) {
        printf("[MAIN] ERRO: Leitor RFID indisponivel.\n");
    }

    // --------------------------------------------------------
    //  Inicialização de Serviços
    // --------------------------------------------------------
    if (!network_init()) {
        printf("[MAIN] Falha ao iniciar Wi-Fi.\n");
    }

    if (!access_init()) {
        printf("[MAIN] AVISO: Cache/SD indisponivel.\n");
    }

    // Buffer de entrada genérico
    char input_buffer[32];

    // --------------------------------------------------------
    //  Super Loop
    // --------------------------------------------------------
    while (true) {
        ST7735_FillScreen(ST7735_BLACK);
        ST7735_DrawString(40, 70,"ENVIANDO", Font_11x18, ST7735_WHITE, ST7735_BLACK);
        ST7735_DrawString(10, 95,"DADOS VIA DMA", Font_11x18, ST7735_WHITE, ST7735_BLACK);


        // Atualização de rede
        network_task();
        access_check_sync();

        // Atualiza UI se o status mudar
        static network_status_t last_net = NET_DISCONNECTED;
        network_status_t current_net = network_get_status();
        if (current_net != last_net) {
            on_wifi_status_change(current_net == NET_CONNECTED || current_net == NET_SYNCED);
            last_net = current_net;
        }

        // Entrada Serial (comandos)
        if (serial_poll_line(input_buffer, sizeof(input_buffer))) {
            printf("[MAIN] Serial: %s\n", input_buffer);

            if (strcmp(input_buffer, "SYNC") == 0) {
                access_force_sync();
            }
            else if (strcmp(input_buffer, "STATUS") == 0) {
                printf("--- STATUS ---\n");
                printf("Rede: %d\n", current_net);
            }
            else {
                access_process_card(input_buffer);
            }
        }

        // Entrada RFID
        if (rfid_read_uid(input_buffer, sizeof(input_buffer)) > 0) {
            access_process_card(input_buffer);
            sleep_ms(500);      // Evita leitura dupla
            serial_init();      // Limpa entrada residual
        }

        sleep_ms(10);           // Idle Task
    }

    return 0;
}
