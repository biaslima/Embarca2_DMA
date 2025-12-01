#include <stdio.h>
#include <string.h>
#include "sd_manager.h"
#include "pico/stdlib.h"
#include "board_config.h"
#include "../../lib/FatFs_SPI/sd_driver/sd_card.h"
#include "network_manager.h"

#if ENABLE_SD
static FATFS fs;
static bool is_mounted = false;
#endif

// Inicializa e monta o cartão SD
bool sd_init(void) {
#if ENABLE_SD
    FRESULT fr = f_mount(&fs, "0:", 1);
    if (fr != FR_OK) {
        printf("[SD] Erro ao montar cartao: %d\n", fr);
        is_mounted = false;
        return false;
    }
    printf("[SD] Sistema de arquivos montado.\n");
    is_mounted = true;
    return true;
#else
    printf("[SD] Módulo desabilitado.\n");
    return false;
#endif
}

// Abre arquivo em modo leitura ou escrita
bool sd_open(FIL* fp, const char* path, bool write_mode) {
#if ENABLE_SD
    if (!is_mounted) return false;
    BYTE mode = write_mode ? (FA_WRITE | FA_CREATE_ALWAYS) : FA_READ;
    FRESULT fr = f_open(fp, path, mode);
    if (fr != FR_OK) {
        printf("[SD] Erro ao abrir %s: %d\n", path, fr);
        return false;
    }
    return true;
#else
    return false;
#endif
}

// Fecha arquivo
void sd_close(FIL* fp) {
#if ENABLE_SD
    f_close(fp);
#endif
}

// Adiciona linha ao final de um arquivo
bool sd_append_line(const char* filename, const char* line) {
#if ENABLE_SD
    if (!is_mounted) return false;
    FIL fp;
    FRESULT fr = f_open(&fp, filename, FA_WRITE | FA_OPEN_APPEND);
    if (fr != FR_OK) return false;
    UINT bw;
    f_write(&fp, line, strlen(line), &bw);
    f_close(&fp);
    return (bw == strlen(line));
#else
    return false;
#endif
}

// Lê linha e remove quebras de linha
bool sd_read_line(FIL* fp, char* buffer, int len) {
#if ENABLE_SD
    if (!f_gets(buffer, len, fp)) return false;
    int l = strlen(buffer);
    while (l > 0 && (buffer[l-1] == '\n' || buffer[l-1] == '\r')) {
        buffer[--l] = 0;
    }
    return (l > 0);
#else
    return false;
#endif
}

// Registra log de acesso em acessos.csv
void sd_log_access(const char* uid, const char* result) {
#if ENABLE_SD
    char timestamp[32];
    char log_line[128];
    network_get_timestamp(timestamp, sizeof(timestamp));
    snprintf(log_line, sizeof(log_line), "%s,%s,%s\n", uid, result, timestamp);
    if (sd_append_line("acessos.csv", log_line)) {
        printf("[SD] Log gravado: %s -> %s\n", uid, result);
    } else {
        printf("[SD] Falha ao gravar log.\n");
    }
#endif
}
