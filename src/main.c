#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"

// Módulos
#include "ui_controller.h"
#include "network_manager.h"
#include "access_controller.h"
#include "rfid_hal.h"
#include "serial_hal.h"
#include "pico/cyw43_arch.h"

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
