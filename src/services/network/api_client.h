#ifndef API_CLIENT_H
#define API_CLIENT_H

/* ============================================================
 *  API CLIENT – Comunicação HTTP/TCP
 *  Responsável por validação online de cartões, download de
 *  dados de sincronização e registro de erros da camada API.
 * ============================================================ */

#include <stdbool.h>
#include <stddef.h>

/* ------------------------------------------------------------
 *  Estruturas
 * ------------------------------------------------------------ */
/**
 * @brief Estrutura retornada pela API após validação de um cartão.
 */
typedef struct {
    bool access_granted;
    bool has_time_restriction;

    char user_name[64];
    char message[128];

    char time_window_start[16];
    char time_window_end[16];
} api_response_t;


/* ------------------------------------------------------------
 *  Validação Remota
 * ------------------------------------------------------------ */
/**
 * @brief Envia o UID para validação na API.
 */
bool api_validate_card(const char* uid, api_response_t* response);


/* ------------------------------------------------------------
 *  Download de Dados
 * ------------------------------------------------------------ */
/**
 * @brief Baixa o JSON de sincronização (cache completo).
 */
bool api_fetch_sync_data(char* json_buffer, size_t size);


/* ------------------------------------------------------------
 *  Erros
 * ------------------------------------------------------------ */
/**
 * @brief Obtém a última mensagem de erro do cliente API.
 */
void api_get_last_error(char* buffer, size_t size);

#endif // API_CLIENT_H
