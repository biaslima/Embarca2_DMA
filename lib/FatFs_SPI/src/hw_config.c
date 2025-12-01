#include <assert.h>
#include <string.h>
//
#include "my_debug.h"
//
#include "hw_config.h"
#include "board_config.h"  // ADICIONAR ESTA LINHA
//
#include "ff.h"     /* Obtains integer types */
//
#include "diskio.h" /* Declarations of disk functions */

/* ============================================================
 * Hardware Configuration - SD Card via SPI
 * 
 * Configuração centralizada no board_config.h
 * Este arquivo apenas instancia as estruturas com os valores
 * definidos no arquivo de configuração da placa.
 * ============================================================ */

// Hardware Configuration of SPI "objects"
// Note: multiple SD cards can be driven by one SPI if they use different slave selects.
static spi_t spis[] = {  // One for each SPI.
    {
        .hw_inst = SD_SPI_PORT,        // SPI component (spi0)
        .miso_gpio = SD_PIN_MISO,      // GPIO number (not Pico pin number)
        .mosi_gpio = SD_PIN_MOSI,
        .sck_gpio = SD_PIN_SCK,
        .baud_rate = SPI_BAUDRATE_SD   // 12.5 MHz
    }
};

// Hardware Configuration of the SD Card "objects"
static sd_card_t sd_cards[] = {  // One for each SD card
    {
        .pcName = "0:",                      // Name used to mount device
        .spi = &spis[0],                     // Pointer to the SPI driving this card
        .ss_gpio = SD_PIN_CS,                // The SPI slave select GPIO for this SD card
        .use_card_detect = SD_USE_CARD_DETECT,
        .card_detect_gpio = SD_PIN_DETECT,   // Card detect
        .card_detected_true = -1             // What the GPIO read returns when a card is present.
    }
};

/* ********************************************************************** */

size_t sd_get_num() { 
    return count_of(sd_cards); 
}

sd_card_t *sd_get_by_num(size_t num) {
    assert(num <= sd_get_num());
    if (num <= sd_get_num()) {
        return &sd_cards[num];
    } else {
        return NULL;
    }
}

size_t spi_get_num() { 
    return count_of(spis); 
}

spi_t *spi_get_by_num(size_t num) {
    assert(num <= spi_get_num());
    if (num <= spi_get_num()) {
        return &spis[num];
    } else {
        return NULL;
    }
}

/* [] END OF FILE */
