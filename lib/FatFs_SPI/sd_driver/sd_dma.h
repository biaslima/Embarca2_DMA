#ifndef SD_DMA_H
#define SD_DMA_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define SD_DMA_BUFFER_SIZE 4096

// Inicializa DMA
bool sd_dma_init(void);

// Escreve dados via DMA
size_t sd_dma_write(const uint8_t *data, size_t length);

// Lê dados via DMA
size_t sd_dma_read(uint8_t *data, size_t length);

// Verifica se DMA está ocupado
bool sd_dma_is_busy(void);

#endif // SD_DMA_H
