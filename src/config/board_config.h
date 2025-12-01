#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/* ============================================================
 * BOARD CONFIGURATION – SafeWay Access Control System
 * Arquivo responsável por mapear todos os pinos e parâmetros
 * de hardware utilizados no projeto.
 * ============================================================ */

/* ------------------------------------------------------------
 * Habilitação de Módulos Físicos Opcionais
 * Defina como 1 para habilitar ou 0 para desabilitar cada módulo.
 * ------------------------------------------------------------ */
#define ENABLE_RFID      0  // Habilita módulo RFID
#define ENABLE_DISPLAY   0  // Habilita display LCD
#define ENABLE_SD        1  // Habilita cartão SD
#define ENABLE_BUZZER    1  // Habilita buzzer
#define ENABLE_RELAY     0  // Habilita relé

/* ------------------------------------------------------------
 * LEDs de Status
 * ------------------------------------------------------------ */
#define PIN_LED_VERDE       11  // LED verde (acesso permitido)
#define PIN_LED_AZUL        12  // LED azul (status WiFi)
#define PIN_LED_VERMELHO    13  // LED vermelho (acesso negado)

/* ------------------------------------------------------------
 * Buzzer (PWM)
 * ------------------------------------------------------------ */
#define PIN_BUZZER          10  // Buzzer para feedback sonoro

/* ------------------------------------------------------------
 * Relé (Controle de Trava)
 * ------------------------------------------------------------ */
#define PIN_RELAY           15  // Relé para abertura de porta

/* ------------------------------------------------------------
 * Display LCD ST7735 (SPI0)
 * ------------------------------------------------------------ */
#define LCD_SPI_PORT        spi0
#define LCD_PIN_CS          17  // Chip Select
#define LCD_PIN_SCK         18  // SPI Clock
#define LCD_PIN_MOSI        19  // SPI MOSI (Master Out Slave In)
#define LCD_PIN_DC          20  // Data/Command
#define LCD_PIN_RST         28  // Reset
#define LCD_PIN_BL          -1  // Backlight (-1 = sem controle PWM)

/* ------------------------------------------------------------
 * RFID PN532 (I2C0)
 * ------------------------------------------------------------ */
#define RFID_I2C_PORT       i2c0
#define RFID_PIN_SDA        0   // I2C Data
#define RFID_PIN_SCL        1   // I2C Clock
#define RFID_PIN_RESET      20  // Reset (compartilhado com LCD_DC - verificar)
#define RFID_PIN_IRQ        21  // Interrupt Request (opcional)

/* ------------------------------------------------------------
 * Cartão SD (SPI0)
 * Compartilha barramento SPI com o display LCD
 * ------------------------------------------------------------ */
#define SD_SPI_PORT         spi0
#define SD_PIN_MISO         16  // SPI MISO (Master In Slave Out)
#define SD_PIN_MOSI         19  // SPI MOSI (compartilhado com LCD)
#define SD_PIN_SCK          18  // SPI Clock (compartilhado com LCD)
#define SD_PIN_CS           17  // Chip Select (compartilhado com LCD_CS - CONFLITO!)
#define SD_PIN_DETECT       22  // Card Detect (opcional, -1 se não usado)
#define SD_USE_CARD_DETECT  0   // 1 = usar detecção, 0 = não usar

/* ------------------------------------------------------------
 * Configurações de Comunicação SPI
 * ------------------------------------------------------------ */
#define SPI_BAUDRATE_LCD    25000000  // 25 MHz para LCD
#define SPI_BAUDRATE_SD     12500000  // 12.5 MHz para SD Card

/* ------------------------------------------------------------
 * Configurações de Sistema
 * ------------------------------------------------------------ */
#define WIFI_SSID           ""
#define WIFI_PASS           ""
#define API_BASE_URL        "192.168.0.168:8000"
#define SYNC_INTERVAL_MS    (60 * 60 * 1000)  // 1 hora

/* ------------------------------------------------------------
 * ATENÇÃO: CONFLITOS DE PINAGEM DETECTADOS!
 * ------------------------------------------------------------ */
//    CONFLITO 1: PIN 17 está definido como LCD_CS e SD_PIN_CS
//    Solução: Usar pinos diferentes para CS do LCD e SD
//    Sugestão: SD_PIN_CS = 22 (se card detect não for usado)
//
//    CONFLITO 2: PIN 20 está definido como LCD_DC e RFID_PIN_RESET
//    Solução: Mover RFID_RESET para outro pino disponível
//    Sugestão: RFID_PIN_RESET = 2 ou 3

#endif // BOARD_CONFIG_H
