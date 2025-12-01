#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "offline_cache.h"
#include "sd_manager.h"
#include "../network/api_client.h"

/* ------------------------------------------------------------
 *  Configurações Internas
 * ------------------------------------------------------------ */
#define CACHE_FILE          "cache.dat"
#define MAX_ENTRIES         150
#define SYNC_BUFFER_SIZE    16384

static cache_entry_t ram_cache[MAX_ENTRIES];
static int cache_count = 0;
static char sync_json_buffer[SYNC_BUFFER_SIZE];


/* ------------------------------------------------------------
 *  Utilidades de Parser JSON
 * ------------------------------------------------------------ */

static const char* json_find_value(const char* json, const char* key)
{
    char search[64];
    snprintf(search, sizeof(search), "\"%s\"", key);

    const char* key_pos = strstr(json, search);
    if (!key_pos) return NULL;

    const char* p = key_pos + strlen(search);

    while (*p && (*p == ' ' || *p == ':' || *p == '\t' || *p == '\n'))
        p++;

    return p;
}

static void json_extract_str(const char* cursor, char* out_buf, size_t max_len)
{
    if (*cursor != '"') {
        out_buf[0] = 0;
        return;
    }

    cursor++;
    size_t i = 0;

    while (*cursor && *cursor != '"' && i < max_len - 1) {
        out_buf[i++] = *cursor++;
    }

    out_buf[i] = 0;
}

static bool json_extract_bool(const char* cursor)
{
    return (strncmp(cursor, "true", 4) == 0);
}


/* ------------------------------------------------------------
 *  Conversão JSON → CSV no SD
 * ------------------------------------------------------------ */

static bool process_json_to_sd(const char* json)
{
    FIL fp;
    if (!sd_open(&fp, CACHE_FILE, true))
        return false;

    f_printf(&fp, "UID,Nome,Restrito,Inicio,Fim\n");

    const char* cursor = json;
    int processed = 0;

    while ((cursor = json_find_value(cursor, "card_id")) != NULL) {

        cache_entry_t entry = {0};
        json_extract_str(cursor, entry.uid, sizeof(entry.uid));

        const char* ptr_name = json_find_value(cursor, "user_name");
        if (ptr_name) json_extract_str(ptr_name, entry.name, sizeof(entry.name));
        else strcpy(entry.name, "Usuario");

        const char* ptr_rest = json_find_value(cursor, "has_time_restriction");
        if (ptr_rest) entry.restricted = json_extract_bool(ptr_rest);

        const char* ptr_start = json_find_value(cursor, "time_window_start");
        if (ptr_start) json_extract_str(ptr_start, entry.start_time, sizeof(entry.start_time));

        const char* ptr_end = json_find_value(cursor, "time_window_end");
        if (ptr_end) json_extract_str(ptr_end, entry.end_time, sizeof(entry.end_time));

        f_printf(&fp, "%s,%s,%d,%s,%s\n",
                 entry.uid, entry.name, entry.restricted,
                 entry.start_time, entry.end_time);

        processed++;
        cursor++;
    }

    sd_close(&fp);
    printf("[CACHE] Sync processado. %d registros salvos no SD.\n", processed);
    return true;
}


/* ------------------------------------------------------------
 *  Carregamento do Cache
 * ------------------------------------------------------------ */
bool cache_init(void)
{
    FIL fp;
    cache_count = 0;

    if (!sd_open(&fp, CACHE_FILE, false)) {
        printf("[CACHE] Arquivo local não encontrado. Cache vazio.\n");
        return false;
    }

    char line[256];
    sd_read_line(&fp, line, sizeof(line));   // ignora cabeçalho

    while (cache_count < MAX_ENTRIES && sd_read_line(&fp, line, sizeof(line))) {

        char* token = strtok(line, ",");
        if (!token) continue;
        strncpy(ram_cache[cache_count].uid, token, 31);

        token = strtok(NULL, ",");
        if (token) strncpy(ram_cache[cache_count].name, token, 63);

        token = strtok(NULL, ",");
        if (token) ram_cache[cache_count].restricted = (atoi(token) == 1);

        token = strtok(NULL, ",");
        if (token) strncpy(ram_cache[cache_count].start_time, token, 7);

        token = strtok(NULL, ",");
        if (token) strncpy(ram_cache[cache_count].end_time, token, 7);

        cache_count++;
    }

    sd_close(&fp);

    printf("[CACHE] Carregado na RAM: %d usuarios.\n", cache_count);
    return true;
}


/* ------------------------------------------------------------
 *  Sincronização Online
 * ------------------------------------------------------------ */
bool cache_sync(void)
{
    printf("[CACHE] Baixando dados da API...\n");

    if (!api_fetch_sync_data(sync_json_buffer, SYNC_BUFFER_SIZE)) {
        printf("[CACHE] Erro no download ou buffer insuficiente.\n");
        return false;
    }

    if (!process_json_to_sd(sync_json_buffer))
        return false;

    return cache_init();
}


/* ------------------------------------------------------------
 *  Busca Local
 * ------------------------------------------------------------ */

bool cache_check_uid(const char* uid, cache_entry_t* result)
{
    for (int i = 0; i < cache_count; i++) {
        if (strcmp(ram_cache[i].uid, uid) == 0) {
            *result = ram_cache[i];
            return true;
        }
    }

    return false;
}