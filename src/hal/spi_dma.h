#ifndef SPI_DMA_H
#define SPI_DMA_H

#include "hardware/spi.h"
#include "hardware/dma.h"
#include <stdint.h>
#include <stdbool.h>

/* ============================================================
 * SPI DMA Manager - SafeWay Access Control
 * Gerencia transferências DMA para periféricos SPI
 * (Display ST7735 e SD Card)
 * ============================================================ */

// Configuração de canal DMA para SPI
typedef struct {
    spi_inst_t *spi_instance;    // Instância SPI (spi0 ou spi1)
    int dma_channel_tx;           // Canal DMA para transmissão
    int dma_channel_rx;           // Canal DMA para recepção
    bool is_initialized;          // Flag de inicialização
    volatile bool transfer_busy;  // Flag de transferência em andamento
} spi_dma_config_t;

/**
 * @brief Inicializa o DMA para uma instância SPI
 * @param spi Instância SPI (spi0 ou spi1)
 * @return Ponteiro para configuração DMA ou NULL em caso de erro
 */
spi_dma_config_t* spi_dma_init(spi_inst_t *spi);

/**
 * @brief Transmite dados via SPI usando DMA
 * @param config Configuração DMA
 * @param src Buffer de origem
 * @param len Tamanho dos dados em bytes
 * @param blocking true = aguarda conclusão, false = não-bloqueante
 */
void spi_dma_write(spi_dma_config_t *config, const uint8_t *src, size_t len, bool blocking);

/**
 * @brief Recebe dados via SPI usando DMA
 * @param config Configuração DMA
 * @param dst Buffer de destino
 * @param len Tamanho dos dados em bytes
 * @param blocking true = aguarda conclusão, false = não-bloqueante
 */
void spi_dma_read(spi_dma_config_t *config, uint8_t *dst, size_t len, bool blocking);

/**
 * @brief Transferência full-duplex via SPI usando DMA
 * @param config Configuração DMA
 * @param src Buffer de transmissão
 * @param dst Buffer de recepção
 * @param len Tamanho dos dados em bytes
 * @param blocking true = aguarda conclusão, false = não-bloqueante
 */
void spi_dma_transfer(spi_dma_config_t *config, const uint8_t *src, uint8_t *dst, size_t len, bool blocking);

/**
 * @brief Verifica se a transferência DMA está em andamento
 * @param config Configuração DMA
 * @return true se ocupado, false se livre
 */
bool spi_dma_is_busy(spi_dma_config_t *config);

/**
 * @brief Aguarda conclusão da transferência DMA
 * @param config Configuração DMA
 */
void spi_dma_wait(spi_dma_config_t *config);

/**
 * @brief Libera os canais DMA alocados
 * @param config Configuração DMA
 */
void spi_dma_deinit(spi_dma_config_t *config);

#endif // SPI_DMA_H
