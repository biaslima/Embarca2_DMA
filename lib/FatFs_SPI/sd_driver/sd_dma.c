#include "sd_dma.h"
#include "hw_config.h"
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/dma.h"
#include "hardware/spi.h"

static int dma_tx_channel = -1;
static int dma_rx_channel = -1;
static uint8_t dma_buffer[SD_DMA_BUFFER_SIZE] __attribute__((aligned(4)));
static dma_channel_config tx_config;
static dma_channel_config rx_config;
static bool dma_initialized = false;

bool sd_dma_init(void) {
    if (dma_initialized) return true;
    
    dma_tx_channel = dma_claim_unused_channel(true);
    dma_rx_channel = dma_claim_unused_channel(true);
    
    if (dma_tx_channel < 0 || dma_rx_channel < 0) {
        printf("[DMA] Erro ao alocar canais\n");
        return false;
    }
    
    // Configuração TX
    tx_config = dma_channel_get_default_config(dma_tx_channel);
    channel_config_set_transfer_data_size(&tx_config, DMA_SIZE_8);
    channel_config_set_dreq(&tx_config, spi_get_dreq(spi0, true));
    channel_config_set_read_increment(&tx_config, true);
    channel_config_set_write_increment(&tx_config, false);
    
    // Configuração RX
    rx_config = dma_channel_get_default_config(dma_rx_channel);
    channel_config_set_transfer_data_size(&rx_config, DMA_SIZE_8);
    channel_config_set_dreq(&rx_config, spi_get_dreq(spi0, false));
    channel_config_set_read_increment(&rx_config, false);
    channel_config_set_write_increment(&rx_config, true);
    
    printf("[DMA] Inicializado (TX:%d, RX:%d)\n", dma_tx_channel, dma_rx_channel);
    dma_initialized = true;
    return true;
}

size_t sd_dma_write(const uint8_t *data, size_t length) {
    if (!dma_initialized || length == 0 || length > SD_DMA_BUFFER_SIZE) {
        return 0;
    }
    
    memcpy(dma_buffer, data, length);
    
    dma_channel_configure(
        dma_tx_channel,
        &tx_config,
        &spi_get_hw(spi0)->dr,
        dma_buffer,
        length,
        true
    );
    
    dma_channel_wait_for_finish_blocking(dma_tx_channel);
    return length;
}

size_t sd_dma_read(uint8_t *data, size_t length) {
    if (!dma_initialized || length == 0 || length > SD_DMA_BUFFER_SIZE) {
        return 0;
    }
    
    dma_channel_configure(
        dma_rx_channel,
        &rx_config,
        dma_buffer,
        &spi_get_hw(spi0)->dr,
        length,
        true
    );
    
    dma_channel_wait_for_finish_blocking(dma_rx_channel);
    memcpy(data, dma_buffer, length);
    return length;
}

bool sd_dma_is_busy(void) {
    if (!dma_initialized) return false;
    return dma_channel_is_busy(dma_tx_channel) || dma_channel_is_busy(dma_rx_channel);
}
