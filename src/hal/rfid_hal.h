#ifndef RFID_HAL_H
#define RFID_HAL_H

/* ============================================================
 *  RFID HAL – Hardware Abstraction Layer
 *  Interface de alto nível para comunicação com o módulo
 *  PN532 (I2C). Fornece inicialização e leitura de UID.
 * ============================================================ */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa o módulo PN532 via I2C.
 *
 * Executa um comando de diagnóstico para validar a comunicação.
 *
 * @return true se o módulo respondeu corretamente.
 */
bool rfid_init(void);


/* ------------------------------------------------------------
 *  Leitura de Cartão
 * ------------------------------------------------------------ */
/**
 * @brief Verifica se há um cartão presente e retorna seu UID.
 *
 * O UID retornado é convertido para string hexadecimal.
 *
 * @param uid_buffer   Buffer onde o UID será escrito.
 * @param buffer_size  Tamanho do buffer (>= 20 recomendado).
 *
 * @return Número de caracteres escritos em caso de sucesso,
 *         ou 0 se nenhum cartão for detectado.
 */
int rfid_read_uid(char* uid_buffer, size_t buffer_size);

#endif // RFID_HAL_H
