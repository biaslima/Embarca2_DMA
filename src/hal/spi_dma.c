#include "spi_dma.h"
#include "board_config.h"
#include "pico/stdlib.h"
#include "hardware/dma.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* ============================================================
 * SPI DMA Manager - SafeWay Access Control
 * Implementação de transferências DMA para SPI
 * ============================================================ */

// Configurações DMA para cada instância SPI
static spi_dma_config_t spi0_dma_config = {0};
static spi_dma_config_t spi1_dma_config = {0};

// Callback para interrupção DMA (opcional para uso futuro)
static void dma_irq_handler(void) {
    // Placeholder para callback de interrupção
}

/**
 * @brief Inicializa o DMA para uma instância SPI
 */
spi_dma_config_t* spi_dma_init(spi_inst_t *spi) {
    if (!spi) {
        printf("[DMA] Erro: instância SPI inválida\n");
        return NULL;
    }
    
    // Seleciona a configuração apropriada
    spi_dma_config_t *config = NULL;
    if (spi == spi0) {
        config = &spi0_dma_config;
    } else if (spi == spi1) {
        config = &spi1_dma_config;
    } else {
        printf("[DMA] Erro: instância SPI não suportada\n");
        return NULL;
    }
    
    // Se já inicializado, retorna a configuração existente
    if (config->is_initialized) {
        printf("[DMA] SPI%d já inicializado\n", spi == spi0 ? 0 : 1);
        return config;
    }
    
    // Aloca canais DMA
    config->dma_channel_tx = dma_claim_unused_channel(true);
    config->dma_channel_rx = dma_claim_unused_channel(true);
    
    if (config->dma_channel_tx < 0 || config->dma_channel_rx < 0) {
        printf("[DMA] Erro: não foi possível alocar canais DMA\n");
        return NULL;
    }
    
    config->spi_instance = spi;
    config->is_initialized = true;
    config->transfer_busy = false;
    
    printf("\n┌────────────────────────────────────┐\n");
    printf("│ [DMA] SPI%d inicializado           │\n", spi == spi0 ? 0 : 1);
    printf("│   Canal TX: %2d                    │\n", config->dma_channel_tx);
    printf("│   Canal RX: %2d                    │\n", config->dma_channel_rx);
    printf("└────────────────────────────────────┘\n");
    
    return config;
}

/**
 * @brief Transmite dados via SPI usando DMA
 */
void spi_dma_write(spi_dma_config_t *config, const uint8_t *src, size_t len, bool blocking) {
    if (!config || !config->is_initialized) {
        printf("[DMA] Erro: DMA não inicializado\n");
        return;
    }
    
    if (!src || len == 0) {
        return;
    }
    
    // Aguarda se houver transferência em andamento
    if (config->transfer_busy) {
        spi_dma_wait(config);
    }
    
    config->transfer_busy = true;
    
    // Configura canal DMA TX
    dma_channel_config c = dma_channel_get_default_config(config->dma_channel_tx);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(config->spi_instance, true));  // true = TX
    channel_config_set_read_increment(&c, true);   // Incrementa endereço de leitura
    channel_config_set_write_increment(&c, false); // Não incrementa endereço de escrita (registro SPI)
    
    // Configura e inicia transferência
    dma_channel_configure(
        config->dma_channel_tx,
        &c,
        &spi_get_hw(config->spi_instance)->dr,  // Endereço de destino: registro de dados SPI
        src,                                      // Endereço de origem: buffer
        len,                                      // Número de transferências
        true                                      // Inicia imediatamente
    );
    
    if (blocking) {
        dma_channel_wait_for_finish_blocking(config->dma_channel_tx);
        config->transfer_busy = false;
    }
}

/**
 * @brief Recebe dados via SPI usando DMA
 */
void spi_dma_read(spi_dma_config_t *config, uint8_t *dst, size_t len, bool blocking) {
    if (!config || !config->is_initialized) {
        printf("[DMA] Erro: DMA não inicializado\n");
        return;
    }
    
    if (!dst || len == 0) {
        return;
    }
    
    // Aguarda se houver transferência em andamento
    if (config->transfer_busy) {
        spi_dma_wait(config);
    }
    
    config->transfer_busy = true;
    
    // Configura canal DMA RX
    dma_channel_config c = dma_channel_get_default_config(config->dma_channel_rx);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(config->spi_instance, false));  // false = RX
    channel_config_set_read_increment(&c, false);  // Não incrementa endereço de leitura (registro SPI)
    channel_config_set_write_increment(&c, true);  // Incrementa endereço de escrita
    
    // Configura e inicia transferência
    dma_channel_configure(
        config->dma_channel_rx,
        &c,
        dst,                                      // Endereço de destino: buffer
        &spi_get_hw(config->spi_instance)->dr,   // Endereço de origem: registro de dados SPI
        len,                                      // Número de transferências
        true                                      // Inicia imediatamente
    );
    
    if (blocking) {
        dma_channel_wait_for_finish_blocking(config->dma_channel_rx);
        config->transfer_busy = false;
    }
}

/**
 * @brief Transferência full-duplex via SPI usando DMA
 */
void spi_dma_transfer(spi_dma_config_t *config, const uint8_t *src, uint8_t *dst, size_t len, bool blocking) {
    if (!config || !config->is_initialized) {
        printf("[DMA] Erro: DMA não inicializado\n");
        return;
    }
    
    if (len == 0) {
        return;
    }
    
    // Aguarda se houver transferência em andamento
    if (config->transfer_busy) {
        spi_dma_wait(config);
    }
    
    config->transfer_busy = true;
    
    // Buffer dummy para quando src ou dst for NULL
    static const uint8_t dummy_tx = 0xFF;
    static uint8_t dummy_rx;
    
    const uint8_t *tx_buf = src ? src : &dummy_tx;
    uint8_t *rx_buf = dst ? dst : &dummy_rx;
    
    // Configura canal RX primeiro (deve estar pronto antes do TX)
    dma_channel_config c_rx = dma_channel_get_default_config(config->dma_channel_rx);
    channel_config_set_transfer_data_size(&c_rx, DMA_SIZE_8);
    channel_config_set_dreq(&c_rx, spi_get_dreq(config->spi_instance, false));
    channel_config_set_read_increment(&c_rx, false);
    channel_config_set_write_increment(&c_rx, dst != NULL);  // Só incrementa se tiver buffer válido
    
    dma_channel_configure(
        config->dma_channel_rx,
        &c_rx,
        rx_buf,
        &spi_get_hw(config->spi_instance)->dr,
        len,
        true  // Inicia imediatamente
    );
    
    // Configura canal TX
    dma_channel_config c_tx = dma_channel_get_default_config(config->dma_channel_tx);
    channel_config_set_transfer_data_size(&c_tx, DMA_SIZE_8);
    channel_config_set_dreq(&c_tx, spi_get_dreq(config->spi_instance, true));
    channel_config_set_read_increment(&c_tx, src != NULL);  // Só incrementa se tiver buffer válido
    channel_config_set_write_increment(&c_tx, false);
    
    dma_channel_configure(
        config->dma_channel_tx,
        &c_tx,
        &spi_get_hw(config->spi_instance)->dr,
        tx_buf,
        len,
        true  // Inicia imediatamente
    );
    
    if (blocking) {
        // Aguarda ambos os canais terminarem
        dma_channel_wait_for_finish_blocking(config->dma_channel_tx);
        dma_channel_wait_for_finish_blocking(config->dma_channel_rx);
        config->transfer_busy = false;
    }
}

/**
 * @brief Verifica se a transferência DMA está em andamento
 */
bool spi_dma_is_busy(spi_dma_config_t *config) {
    if (!config || !config->is_initialized) {
        return false;
    }
    
    return config->transfer_busy && 
           (dma_channel_is_busy(config->dma_channel_tx) || 
            dma_channel_is_busy(config->dma_channel_rx));
}

/**
 * @brief Aguarda conclusão da transferência DMA
 */
void spi_dma_wait(spi_dma_config_t *config) {
    if (!config || !config->is_initialized) {
        return;
    }
    
    while (spi_dma_is_busy(config)) {
        tight_loop_contents();
    }
    
    config->transfer_busy = false;
}

/**
 * @brief Libera os canais DMA alocados
 */
void spi_dma_deinit(spi_dma_config_t *config) {
    if (!config || !config->is_initialized) {
        return;
    }
    
    // Aguarda transferências pendentes
    spi_dma_wait(config);
    
    // Libera canais
    dma_channel_unclaim(config->dma_channel_tx);
    dma_channel_unclaim(config->dma_channel_rx);
    
    config->is_initialized = false;
    
    printf("[DMA] SPI%d desinicializado\n", 
           config->spi_instance == spi0 ? 0 : 1);
}
