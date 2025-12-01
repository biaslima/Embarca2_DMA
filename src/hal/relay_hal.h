#ifndef RELAY_HAL_H
#define RELAY_HAL_H

/* ============================================================
 *  RELAY HAL – Hardware Abstraction Layer
 *  Controle do relé utilizado para acionamento da fechadura no
 *  sistema SafeWay. Todas as operações de abertura/fechamento
 *  são centralizadas aqui.
 * ============================================================ */

#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Configura o pino do relé e define estado inicial.
 */
void relay_init(void);


/* ------------------------------------------------------------
 *  Ações Básicas
 * ------------------------------------------------------------ */
/**
 * @brief Ativa a carga do relé (abre a porta).
 */
void relay_open(void);

/**
 * @brief Desativa a carga do relé (fecha/neutraliza).
 */
void relay_close(void);


/* ------------------------------------------------------------
 *  Operações Temporizadas
 * ------------------------------------------------------------ */
/**
 * @brief Ativa o relé, aguarda o tempo definido e desativa.
 * @param duration_ms  Tempo em milissegundos.
 */
void relay_pulse(uint16_t duration_ms);

#endif // RELAY_HAL_H
