#ifndef SERIAL_HAL_H
#define SERIAL_HAL_H

/* ============================================================
 *  SERIAL HAL – Hardware Abstraction Layer
 *  Gerencia entrada de texto via USB/UART para comandos, debug
 *  e configuração do sistema SafeWay. Oferece leitura de linha
 *  completa com buffer interno e detecção de ENTER.
 * ============================================================ */

#include <stdbool.h>
#include <stddef.h>

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa a comunicação serial (USB/UART).
 *
 * Deve ser chamada no início da aplicação. Se stdio_init_all() já
 * é usado no main, esta função apenas limpa buffers e estados.
 */
void serial_init(void);


/* ------------------------------------------------------------
 *  Leitura de Linha
 * ------------------------------------------------------------ */
/**
 * @brief Verifica se há caracteres novos e monta o buffer interno até Enter.
 *
 * @param out_buffer Buffer onde a linha final será copiada.
 * @param max_len Tamanho máximo do buffer do usuário.
 *
 * @return true quando uma linha completa foi digitada.
 */
bool serial_poll_line(char* out_buffer, size_t max_len);

#endif // SERIAL_HAL_H
