#ifndef OFFLINE_CACHE_H
#define OFFLINE_CACHE_H

/* ============================================================
 *  OFFLINE CACHE – Whitelist Local
 *  Implementa o funcionamento offline do SafeWay: carregamento,
 *  busca de UID, restrições de horário e sincronização com SD.
 * ============================================================ */

#include <stdbool.h>
#include <stddef.h>

/* ------------------------------------------------------------
 *  Estruturas
 * ------------------------------------------------------------ */
typedef struct {
    char uid[32];
    char name[64];
    bool restricted;
    char start_time[8];
    char end_time[8];
} cache_entry_t;


/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
bool cache_init(void);


/* ------------------------------------------------------------
 *  Consulta
 * ------------------------------------------------------------ */
bool cache_check_uid(const char* uid, cache_entry_t* result);


/* ------------------------------------------------------------
 *  Sincronização
 * ------------------------------------------------------------ */
bool cache_sync(void);

#endif // OFFLINE_CACHE_H
