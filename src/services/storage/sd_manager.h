#ifndef SD_MANAGER_H
#define SD_MANAGER_H

/* ============================================================
 *  SD MANAGER – Abstração de acesso ao cartão SD via FatFs
 *  Gerencia abertura, leitura, escrita e logs estruturados.
 *  Usado pelos módulos de cache e registro de acessos.
 * ============================================================ */

#include <stdbool.h>
#include "../../lib/FatFs_SPI/ff15/source/ff.h"


/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa o driver FatFs e prepara o cartão SD.
 */
bool sd_init(void);


/* ------------------------------------------------------------
 *  Operações de Arquivo
 * ------------------------------------------------------------ */
/**
 * @brief Abre um arquivo no SD em modo leitura/escrita.
 *
 * @param fp          Ponteiro para estrutura FIL.
 * @param path        Caminho para o arquivo.
 * @param write_mode  true = abrir para escrita; false = leitura.
 */
bool sd_open(FIL* fp, const char* path, bool write_mode);

/**
 * @brief Fecha um arquivo previamente aberto.
 */
void sd_close(FIL* fp);


/* ------------------------------------------------------------
 *  Utilidades
 * ------------------------------------------------------------ */
/**
 * @brief Adiciona uma linha ao final de um arquivo texto.
 */
bool sd_append_line(const char* filename, const char* line);

/**
 * @brief Lê uma única linha de um arquivo texto.
 *
 * @return true se uma linha válida foi lida.
 */
bool sd_read_line(FIL* fp, char* buffer, int len);


/* ------------------------------------------------------------
 *  Logs
 * ------------------------------------------------------------ */
/**
 * @brief Registra um evento de acesso (UID + resultado).
 *        Ex.: "2025-05-10 12:31:22,RFID123,PERMITIDO"
 */
void sd_log_access(const char* uid, const char* result);

#endif // SD_MANAGER_H
