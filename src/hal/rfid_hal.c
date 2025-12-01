#include <stdio.h>
#include <string.h>
#include "rfid_hal.h"
#include "board_config.h"

#if ENABLE_RFID
#include "../../lib/pn532/pn532.h"
#include "../../lib/pn532/pn532_rpi.h"
static PN532 nfc_device;
#endif

/* ------------------------------------------------------------
 * Converte bytes para string hexadecimal (uso interno)
 * ------------------------------------------------------------ */
static int bytes_to_hex(const uint8_t *src, int len, char *dest, size_t dest_size)
{
    if (dest_size < (size_t)(len * 2 + 1))
        return 0;
    
    for (int i = 0; i < len; i++) {
        sprintf(dest + (i * 2), "%02X", src[i]);
    }
    dest[len * 2] = '\0';
    return len * 2;
}

/* ------------------------------------------------------------
 * Inicialização do RFID
 * ------------------------------------------------------------ */
bool rfid_init(void)
{
#if ENABLE_RFID
    uint8_t version[4];
    PN532_I2C_Init(&nfc_device);
    
    if (PN532_GetFirmwareVersion(&nfc_device, version) != PN532_STATUS_OK) {
        printf("[RFID ERRO] PN532 não encontrado.\n");
        return false;
    }
    
    printf("[RFID INFO] PN532 detectado — Firmware v%d.%d\n",
           version[1], version[2]);
    
    if (PN532_SamConfiguration(&nfc_device) != PN532_STATUS_OK) {
        printf("[RFID ERRO] Falha na configuração SAM.\n");
        return false;
    }
    
    return true;
#else
    printf("[RFID] Módulo desabilitado.\n");
    return true;
#endif
}

/* ------------------------------------------------------------
 * Leitura de UID
 * ------------------------------------------------------------ */
int rfid_read_uid(char* uid_buffer, size_t buffer_size)
{
#if ENABLE_RFID
    uint8_t raw_uid[10];
    int uid_len = PN532_ReadPassiveTarget(
        &nfc_device,
        raw_uid,
        PN532_MIFARE_ISO14443A,
        50
    );
    
    if (uid_len > 0) {
        return bytes_to_hex(raw_uid, uid_len, uid_buffer, buffer_size);
    }
    
    return 0;
#else
    return 0;  // Módulo desabilitado, retorna 0
#endif
}
