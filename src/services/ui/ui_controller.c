#include "ui_controller.h"
#include "board_config.h"
#include "buzzer_hal.h"
#include "st7735.h"
#include "fonts.h"
#include "interface.h"
#include "pico/stdlib.h"
#include <stdio.h>

// Inicializa LEDs, buzzer e display
void ui_init(void) {
    gpio_init(PIN_LED_VERDE); 
    gpio_set_dir(PIN_LED_VERDE, GPIO_OUT);
    gpio_init(PIN_LED_VERMELHO); 
    gpio_set_dir(PIN_LED_VERMELHO, GPIO_OUT);
    gpio_init(PIN_LED_AZUL); 
    gpio_set_dir(PIN_LED_AZUL, GPIO_OUT);
    
    buzzer_init();
    
#if ENABLE_DISPLAY
    ST7735_Init();
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_DrawMonochromeBMP(0, 0, interface);
    ST7735_BateryCharge(4);
#else
    printf("[UI] Display desabilitado.\n");
#endif
}

// Atualiza ícone Wi-Fi e LED azul
void ui_update_network_status(bool connected) {
#if ENABLE_DISPLAY
    ST77335_WifiSignal(connected);
#endif
    
    gpio_put(PIN_LED_AZUL, connected);
    
    static bool last_state = false;
    if (connected && !last_state) {
        buzzer_notify_wifi_connect();
        printf("[UI] Icone WiFi: CONECTADO\n");
    } else if (!connected && last_state) {
        printf("[UI] Icone WiFi: DESCONECTADO\n");
    }
    last_state = connected;
}

// Exibe tela de repouso
void ui_show_idle(void) {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║                                    ║\n");
    printf("║          APROXIME O CARTÃO         ║\n");
    printf("║                                    ║\n");
    printf("╚════════════════════════════════════╝\n");
    
#if ENABLE_DISPLAY
    ST7735_FillRectangle(0, 60, 128, 60, ST7735_BLACK);
    ST7735_DrawString(30, 70, "APROXIME", Font_11x18, ST7735_WHITE, ST7735_BLACK);
    ST7735_DrawString(30, 90, "O CARTAO", Font_11x18, ST7735_WHITE, ST7735_BLACK);
#endif
    
    gpio_put(PIN_LED_VERDE, 0);
    gpio_put(PIN_LED_VERMELHO, 0);
}

// Exibe tela de processamento
void ui_show_processing(void) {
    printf("[DISPLAY] >> PROCESSANDO... <<\n");
    
#if ENABLE_DISPLAY
    ST7735_FillRectangle(0, 60, 128, 60, ST7735_BLACK);
    ST7735_DrawString(20, 80, "PROCESSANDO...", Font_7x10, ST7735_YELLOW, ST7735_BLACK);
#endif
}

// Exibe tela de sincronização
void ui_show_syncing(void) {
    printf("[DISPLAY] >> SYNC... <<\n");
    
#if ENABLE_DISPLAY
    ST7735_FillRectangle(0, 60, 128, 60, ST7735_BLACK);
    ST7735_DrawString(30, 80, "SYNC...", Font_11x18, ST7735_BLUE, ST7735_BLACK);
#endif
}

// Exibe acesso permitido
void ui_show_access_granted(const char* name) {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║                                    ║\n");
    printf("║       ✓  ACESSO PERMITIDO          ║\n");
    printf("║                                    ║\n");
    printf("║       Usuário: %-19s║\n", name);
    printf("║                                    ║\n");
    printf("╚════════════════════════════════════╝\n");
    
#if ENABLE_DISPLAY
    ST7735_FillRectangle(0, 60, 128, 60, ST7735_BLACK);
    ST7735_DrawString(30, 70, "ACESSO", Font_11x18, ST7735_GREEN, ST7735_BLACK);
    ST7735_DrawString(20, 90, "PERMITIDO", Font_11x18, ST7735_GREEN, ST7735_BLACK);
#endif
    
    gpio_put(PIN_LED_VERDE, 1);
    buzzer_notify_success();
}

// Exibe acesso negado
void ui_show_access_denied(const char* reason, bool is_time_error) {
    printf("\n╔════════════════════════════════════╗\n");
    printf("║                                    ║\n");
    printf("║       ✗  ACESSO NEGADO             ║\n");
    printf("║                                    ║\n");
    printf("║       Motivo: %-20s║\n", reason);
    printf("║                                    ║\n");
    printf("╚════════════════════════════════════╝\n");
    
#if ENABLE_DISPLAY
    ST7735_FillRectangle(0, 60, 128, 60, ST7735_BLACK);
    ST7735_DrawString(30, 70, "ACESSO", Font_11x18, ST7735_RED, ST7735_BLACK);
    ST7735_DrawString(30, 90, "NEGADO", Font_11x18, ST7735_RED, ST7735_BLACK);
    ST7735_DrawString(10, 110, reason, Font_7x10, ST7735_RED, ST7735_BLACK);
#endif
    
    gpio_put(PIN_LED_VERMELHO, 1);
    if (is_time_error) gpio_put(PIN_LED_VERDE, 1);
    buzzer_notify_error();
}
