#ifndef ACCESS_CONTROLLER_H
#define ACCESS_CONTROLLER_H

/* ============================================================
 *  ACCESS CONTROLLER – Core Logic
 *  Núcleo de decisão do SafeWay: processamento de cartões,
 *  integração com API, fallback offline, controle do relé,
 *  display e fluxo de sincronização.
 * ============================================================ */

#include <stdbool.h>

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
/**
 * @brief Inicializa os subsistemas relacionados à autenticação.
 *
 * Relé, cache local, logs/SD (quando habilitado) e estados.
 */
bool access_init(void);


/* ------------------------------------------------------------
 *  Processamento de Cartões
 * ------------------------------------------------------------ */
/**
 * @brief Processa um UID de cartão ou comando vindo da serial.
 *
 * Pipeline:
 *  1. API online
 *  2. Offline cache se falha
 *  3. Decisão
 *  4. Execução (relé + display + logs)
 */
void access_process_card(const char* uid);


/* ------------------------------------------------------------
 *  Sincronização
 * ------------------------------------------------------------ */
/**
 * @brief Verifica se está na hora de sincronizar logs/cache.
 */
void access_check_sync(void);

/**
 * @brief Força sincronização imediata.
 */
void access_force_sync(void);

#endif // ACCESS_CONTROLLER_H
