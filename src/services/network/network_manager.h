#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

/* ============================================================
 *  NETWORK MANAGER – Wi-Fi + NTP
 *  Controla conexão Wi-Fi, reconexões automáticas,
 *  sincronização NTP e geração de timestamps confiáveis.
 * ============================================================ */

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NET_DISCONNECTED,
    NET_CONNECTING,
    NET_CONNECTED,
    NET_SYNCED,
    NET_ERROR
} network_status_t;

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
bool network_init(void);


/* ------------------------------------------------------------
 *  Loop Recorrente
 * ------------------------------------------------------------ */
void network_task(void);


/* ------------------------------------------------------------
 *  Status
 * ------------------------------------------------------------ */
network_status_t network_get_status(void);


/* ------------------------------------------------------------
 *  Timestamp
 * ------------------------------------------------------------ */
void network_get_timestamp(char *buffer, size_t len);

#endif // NETWORK_MANAGER_H
