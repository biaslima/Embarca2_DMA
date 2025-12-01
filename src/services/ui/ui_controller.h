#ifndef UI_CONTROLLER_H
#define UI_CONTROLLER_H

/* ============================================================
 *  UI CONTROLLER – Camada de interface do sistema SafeWay
 *  Exibição no display, LEDs de status e padrões sonoros.
 * ============================================================ */

#include <stdbool.h>

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa display, LEDs e buzzer.
 */
void ui_init(void);

/* ------------------------------------------------------------
 *  Status de Conexão
 * ------------------------------------------------------------ */
/**
 * @brief Atualiza indicadores visuais do estado Wi-Fi.
 */
void ui_update_network_status(bool connected);

/* ------------------------------------------------------------
 *  Telas da Interface
 * ------------------------------------------------------------ */
/**
 * @brief Exibe o estado de espera.
 */
void ui_show_idle(void);

/**
 * @brief Exibe o estado de processamento.
 */
void ui_show_processing(void);

/**
 * @brief Exibe tela de sincronização.
 */
void ui_show_syncing(void);

/**
 * @brief Exibe acesso concedido.
 */
void ui_show_access_granted(const char* name);

/**
 * @brief Exibe acesso negado.
 *
 * @param reason         Motivo textual.
 * @param is_time_error  Se true, indica erro de horário.
 */
void ui_show_access_denied(const char* reason, bool is_time_error);

#endif // UI_CONTROLLER_H
