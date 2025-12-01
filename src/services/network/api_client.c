#include "api_client.h"
#include "board_config.h"

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "lwip/dns.h"
#include "lwip/altcp.h"
#include "lwip/altcp_tcp.h"
#include "lwip/ip_addr.h"

// =====================================================================
//  Buffers internos
// =====================================================================
#define HTTP_BUFFER_SIZE 4096

static char  http_response[HTTP_BUFFER_SIZE];
static size_t response_len      = 0;
static bool   request_done      = false;
static bool   connection_error  = false;

static char last_error[128] = "None";


// =====================================================================
//  Helpers de JSON Muito Simples (sem parsing real)
// =====================================================================
static bool json_extract_bool(const char* json, const char* key, bool* out) {
    char search[64];
    snprintf(search, sizeof(search), "\"%s\":", key);

    char* found = strstr(json, search);
    if (!found) return false;

    found += strlen(search);
    while (*found == ' ') found++;

    if (strncmp(found, "true", 4) == 0) {
        *out = true;
        return true;
    }
    if (strncmp(found, "false", 5) == 0) {
        *out = false;
        return true;
    }

    return false;
}

static bool json_extract_string(const char* json, const char* key, char* out, size_t max) {
    char search[64];
    snprintf(search, sizeof(search), "\"%s\"", key);

    char* start = strstr(json, search);
    if (!start) return false;

    start = strchr(start, ':');
    if (!start) return false;
    start++;

    while (*start == ' ') start++;

    if (*start != '"') return false;
    start++;

    char* end = strchr(start, '"');
    if (!end) return false;

    size_t len = end - start;
    if (len >= max) len = max - 1;

    strncpy(out, start, len);
    out[len] = '\0';

    return true;
}


// =====================================================================
//  Callbacks TCP / lwIP
// =====================================================================
static err_t tcp_recv_cb(void* arg, struct altcp_pcb* pcb, struct pbuf* p, err_t err) {
    if (!p) {
        request_done = true;
        return ERR_OK;
    }

    if (p->tot_len > 0 && response_len < HTTP_BUFFER_SIZE - 1) {
        size_t to_copy = p->tot_len;

        if (response_len + to_copy >= HTTP_BUFFER_SIZE) {
            to_copy = HTTP_BUFFER_SIZE - response_len - 1;
        }

        pbuf_copy_partial(p, http_response + response_len, to_copy, 0);
        response_len += to_copy;
        http_response[response_len] = '\0';

        altcp_recved(pcb, p->tot_len);
    }

    pbuf_free(p);
    return ERR_OK;
}

static err_t tcp_connected_cb(void* arg, struct altcp_pcb* pcb, err_t err) {
    if (err != ERR_OK) {
        printf("[API] Erro na conexao TCP: %d\n", err);
        connection_error = true;
        request_done = true;
        return err;
    }

    const char* req = (const char*)arg;
    err_t w = altcp_write(pcb, req, strlen(req), TCP_WRITE_FLAG_COPY);

    if (w != ERR_OK) {
        printf("[API] Erro ao enviar requisicao: %d\n", w);
        connection_error = true;
        request_done = true;
        return w;
    }

    altcp_output(pcb);
    return ERR_OK;
}

static void tcp_err_cb(void* arg, err_t err) {
    printf("[API] Erro TCP callback: %d\n", err);
    connection_error = true;
    request_done = true;
}


// =====================================================================
//  Função genérica de requisição HTTP (bloqueante)
// =====================================================================
static bool perform_request(const char* method, const char* path, const char* body) {
    response_len     = 0;
    request_done     = false;
    connection_error = false;
    memset(http_response, 0, HTTP_BUFFER_SIZE);

    // --------------------------------------------------------------
    //  Parsing do host:porta
    // --------------------------------------------------------------
    char host[64];
    int port = 8000;

    if (sscanf(API_BASE_URL, "%[^:]:%d", host, &port) < 1) {
        strcpy(last_error, "Invalid API_BASE_URL");
        printf("[API] URL invalida: %s\n", API_BASE_URL);
        return false;
    }

    printf("[API] Conectando a %s:%d\n", host, port);

    // --------------------------------------------------------------
    //  PCB lwIP
    // --------------------------------------------------------------
    struct altcp_pcb* pcb = altcp_new(NULL);
    if (!pcb) {
        strcpy(last_error, "PCB Alloc Fail");
        printf("[API] Falha ao alocar PCB\n");
        return false;
    }

    altcp_recv(pcb, tcp_recv_cb);
    altcp_err(pcb,  tcp_err_cb);

    // --------------------------------------------------------------
    //  Construção da requisição HTTP
    // --------------------------------------------------------------
    static char req_buf[1024];

    int body_len = body ? strlen(body) : 0;

    snprintf(req_buf, sizeof(req_buf),
             "%s %s HTTP/1.1\r\n"
             "Host: %s\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %d\r\n"
             "Connection: close\r\n"
             "\r\n%s",
             method, path, host, body_len, body ? body : "");

    printf("[API] Request:\n%s\n", req_buf);

    altcp_arg(pcb, (void*)req_buf);

    // --------------------------------------------------------------
    //  Conversão do endereço IP
    // --------------------------------------------------------------
    ip_addr_t ip;
    if (!ipaddr_aton(host, &ip)) {
        strcpy(last_error, "Invalid IP");
        printf("[API] IP invalido: %s\n", host);
        altcp_abort(pcb);
        return false;
    }

    // --------------------------------------------------------------
    //  Conectar
    // --------------------------------------------------------------
    err_t conn = altcp_connect(pcb, &ip, port, tcp_connected_cb);

    if (conn != ERR_OK) {
        printf("[API] Erro ao iniciar conexao: %d\n", conn);
        strcpy(last_error, "Connection Failed");
        altcp_abort(pcb);
        return false;
    }

    // --------------------------------------------------------------
    //  Espera por resposta (timeout 10s)
    // --------------------------------------------------------------
    uint32_t start = to_ms_since_boot(get_absolute_time());

    while (!request_done && (to_ms_since_boot(get_absolute_time()) - start < 10000)) {
#if PICO_CYW43_ARCH_POLL
        cyw43_arch_poll();
#endif
        sleep_ms(10);
    }

    if (!request_done) {
        printf("[API] Timeout aguardando resposta\n");
        altcp_abort(pcb);
        strcpy(last_error, "Timeout");
        return false;
    }

    if (connection_error) {
        printf("[API] Erro de conexao detectado\n");
        strcpy(last_error, "Connection Error");
        return false;
    }

    if (response_len == 0) {
        printf("[API] Resposta vazia\n");
        strcpy(last_error, "Empty Response");
        return false;
    }

    printf("[API] Resposta recebida (%d bytes)\n", response_len);
    printf("[API] Response:\n%s\n", http_response);

    return true;
}


// =====================================================================
//  API: Validação de cartão
// =====================================================================
bool api_validate_card(const char* uid, api_response_t* resp) {
    memset(resp, 0, sizeof(api_response_t));
    resp->access_granted = false;
    strcpy(resp->message, "API Error");

    char body[256];
    snprintf(body, sizeof(body),
             "{\"card_id\":\"%s\", \"location\":\"Entrada Principal\"}",
             uid);

    if (!perform_request("POST", "/api/v1/rfid/validate-access", body)) {
        printf("[API] Falha na requisicao\n");
        return false;
    }

    // --------------------------------------------------------------
    //  Extrai JSON do corpo
    // --------------------------------------------------------------
    const char* json = strstr(http_response, "\r\n\r\n");
    if (!json) json = strstr(http_response, "\n\n");

    if (!json) {
        json = http_response;
    } else {
        json += 4;
    }

    printf("[API] JSON extraido: %s\n", json);

    // --------------------------------------------------------------
    //  Erro em FastAPI (422)
    // --------------------------------------------------------------
    if (strstr(json, "\"detail\":")) {
        printf("[API] Erro de validacao da API\n");
        strcpy(resp->message, "Erro Protocolo API");
        return false;
    }

    // --------------------------------------------------------------
    //  Parse dos campos
    // --------------------------------------------------------------
    json_extract_bool(json, "access_granted", &resp->access_granted);
    json_extract_bool(json, "has_time_restriction", &resp->has_time_restriction);

    json_extract_string(json, "user_name", resp->user_name, sizeof(resp->user_name));
    json_extract_string(json, "message",   resp->message,   sizeof(resp->message));

    json_extract_string(json, "time_window_start", resp->time_window_start, sizeof(resp->time_window_start));
    json_extract_string(json, "time_window_end",   resp->time_window_end,   sizeof(resp->time_window_end));

    printf("[API] Parse completo: access=%d, user=%s, msg=%s\n",
           resp->access_granted, resp->user_name, resp->message);

    return true;
}


// =====================================================================
//  API: Sincronização JSON Completo
// =====================================================================
bool api_fetch_sync_data(char* json_buffer, size_t size) {
    if (!perform_request("GET", "/api/v1/rfid/credentials/sync", NULL))
        return false;

    const char* body = strstr(http_response, "\r\n\r\n");
    if (!body) body = strstr(http_response, "\n\n");

    if (!body) {
        body = http_response;
    } else {
        body += 4;
    }

    if (strlen(body) >= size) {
        strcpy(last_error, "Buffer too small");
        return false;
    }

    strcpy(json_buffer, body);
    return true;
}


// =====================================================================
//  API: Último erro registrado
// =====================================================================
void api_get_last_error(char* buffer, size_t size) {
    strncpy(buffer, last_error, size - 1);
    buffer[size - 1] = '\0';
}
