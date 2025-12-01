#ifndef BUZZER_HAL_H
#define BUZZER_HAL_H

/* ============================================================
 *  BUZZER HAL – Hardware Abstraction Layer
 *  Controlador de buzzer baseado em PWM para notificações do
 *  sistema SafeWay. Todos os padrões sonoros são definidos aqui.
 * ============================================================ */

#include <stdint.h>
#include <stdbool.h>

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa o módulo de buzzer (PWM e pino).
 */
void buzzer_init(void);


/* ------------------------------------------------------------
 *  Controle Básico
 * ------------------------------------------------------------ */
/**
 * @brief Emite um beep de duração fixa (bloqueante).
 *
 * @param duration_ms  Duração do beep em milissegundos.
 */
void buzzer_beep(uint16_t duration_ms);

/**
 * @brief Liga o buzzer continuamente.
 */
void buzzer_on(void);

/**
 * @brief Desliga o buzzer.
 */
void buzzer_off(void);


/* ------------------------------------------------------------
 *  Padrões de Notificação
 * ------------------------------------------------------------ */
/**
 * @brief Padrão sonoro para sucesso.
 */
void buzzer_notify_success(void);

/**
 * @brief Padrão sonoro para erro.
 */
void buzzer_notify_error(void);

/**
 * @brief Padrão para conexão Wi-Fi estabelecida.
 */
void buzzer_notify_wifi_connect(void);

#endif // BUZZER_HAL_H
