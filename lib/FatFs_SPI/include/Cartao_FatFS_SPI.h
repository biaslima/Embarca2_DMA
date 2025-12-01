#ifndef CARTAO_FATFS_SPI_H
#define CARTAO_FATFS_SPI_H

#include <stdint.h>
#include <stdbool.h>
#include "ff.h"

// --- Funções existentes ---
void montar_cartao(void);
void criar_arquivo_csv(void);
void log_acesso_csv(const char* uid, const char* resultado);

// --- ADICIONAR ESTAS FUNÇÕES PARA O CACHE OFFLINE ---
FRESULT abrir_arquivo(FIL* fil, const char* path, BYTE mode);
FRESULT fechar_arquivo(FIL* fil);
FRESULT escrever_arquivo(FIL* fil, const char* data, UINT len);
FRESULT ler_linha_arquivo(FIL* fil, char* buff, UINT len);

#endif // CARTAO_FATFS_SPI_H