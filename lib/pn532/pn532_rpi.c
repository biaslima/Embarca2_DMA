#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Incluindo cabeçalhos do Pico SDK
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/timer.h" // Para usar us_to_ms e time_us_64
#include "hardware/gpio.h"  // Para controle de pinos

#include "pn532_rpi.h"
#include "pn532.h"

// --- DEFINIÇÕES DE PINO PARA BITDOGLAB (I2C0) e PN532 ---
// O reset e REQ (usado no I2C_Wakeup) são GPIOs comuns no Pico.
// Para a BitDogLab (RP2040), vamos usar pinos arbitrários de I/O que você possa ligar.
// No entanto, para I2C0, a BitDogLab usa GP0/GP1.
#define _RESET_PIN      20  // Exemplo de pino GPIO para Reset (você pode ajustar)
#define _REQ_PIN        21  // Exemplo de pino GPIO para REQ/IRQ (usado para wakeup)

// Endereço I2C do PN532 (0x48 >> 1 = 0x24)
#define _I2C_ADDRESS    (0x48 >> 1) 
#define I2C_PORT        i2c0 // Usamos a porta 0
#define PIN_SDA         0    // GP0 - Conector I2C0 da BitDogLab
#define PIN_SCL         1    // GP1 - Conector I2C0 da BitDogLab

// --- Variáveis Globais (Necessário para o driver I2C do RP2040) ---
// Note que o driver original usava 'static int fd', que não é necessário aqui.

/**************************************************************************
 * Reset and Log implements (Ajustado para Pico SDK)
 **************************************************************************/
int PN532_Reset(void) {
    // Configura o pino de reset como saída (se não estiver)
    gpio_init(_RESET_PIN);
    gpio_set_dir(_RESET_PIN, GPIO_OUT);
    
    gpio_put(_RESET_PIN, true);
    sleep_ms(100);
    gpio_put(_RESET_PIN, false);
    sleep_ms(500);
    gpio_put(_RESET_PIN, true);
    sleep_ms(100);
    return PN532_STATUS_OK;
}

void PN532_Log(const char* log) {
    // Usa o printf padrão do Pico SDK (que vai para o USB Serial)
    printf("%s\r\n", log);
}
/**************************************************************************
 * End: Reset and Log implements
 **************************************************************************/

// *** FUNÇÕES SPI E UART FORAM REMOVIDAS, POIS SÃO IRRELEVANTES PARA O TESTE I2C ***

/**************************************************************************
 * I2C IMPLEMENTAÇÃO PARA PICO SDK (RP2040)
 **************************************************************************/
int PN532_I2C_ReadData(uint8_t* data, uint16_t count) {
    // A biblioteca espera que o ReadData leia o byte de status (0x01) + os dados.
    // Lemos count + 1 bytes: 1 byte de status + 'count' bytes de dados.
    uint8_t frame[count + 1]; 
    
    // Tenta ler o frame inteiro do endereço do PN532
    int ret = i2c_read_blocking(I2C_PORT, _I2C_ADDRESS, frame, count + 1, false);

    if (ret != count + 1) {
        // Se a quantidade de bytes lidos não for a esperada, algo deu errado
        return PN532_STATUS_ERROR;
    }
    
    // A biblioteca espera que ignoremos o primeiro byte (o byte de status 0x01)
    for (uint8_t i = 0; i < count; i++) {
        data[i] = frame[i + 1];
    }
    return PN532_STATUS_OK;
}

int PN532_I2C_WriteData(uint8_t *data, uint16_t count) {
    // Apenas escreve os dados. A biblioteca PN532.c já montou o frame.
    int ret = i2c_write_blocking(I2C_PORT, _I2C_ADDRESS, data, count, false);
    
    if (ret != count) {
        return PN532_STATUS_ERROR; // Erro de escrita I2C
    }
    return PN532_STATUS_OK;
}

bool PN532_I2C_WaitReady(uint32_t timeout_ms) {
    uint8_t status_byte[1] = {0x00};
    uint32_t start_time = us_to_ms(time_us_64()); 

    while ((us_to_ms(time_us_64()) - start_time) < timeout_ms) {
        // Tenta ler 1 byte (o byte de status/pronto).
        // A leitura falhará se o PN532 não estiver pronto, mas não deve travar.
        int ret = i2c_read_blocking(I2C_PORT, _I2C_ADDRESS, status_byte, 1, false);

        if (ret == 1 && status_byte[0] == 0x01) {
            // Status 0x01 significa: Resposta pronta para o mestre ler
            return true;
        }
        sleep_ms(5); // Pequena pausa
    }
    return false; // Timeout
}

int PN532_I2C_Wakeup(void) {
    // Usa um pino GPIO como REQ/IRQ para "acordar" o módulo (imita o código original)
    gpio_init(_REQ_PIN);
    gpio_set_dir(_REQ_PIN, GPIO_OUT);
    
    gpio_put(_REQ_PIN, true);
    sleep_ms(100);
    gpio_put(_REQ_PIN, false);
    sleep_ms(100);
    gpio_put(_REQ_PIN, true);
    sleep_ms(500);
    return PN532_STATUS_OK;
}

void PN532_I2C_Init(PN532* pn532) {
    // 1. Inicializa o I2C do RP2040
    i2c_init(I2C_PORT, 400 * 1000); // 400 kHz é um padrão comum

    // 2. Mapeamento e Pull-up para os pinos da BitDogLab I2C0
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA); 
    gpio_pull_up(PIN_SCL);
    
    // 3. Atribuição das Funções ao ponteiro PN532
    pn532->reset = PN532_Reset;
    pn532->read_data = PN532_I2C_ReadData;
    pn532->write_data = PN532_I2C_WriteData;
    pn532->wait_ready = PN532_I2C_WaitReady;
    pn532->wakeup = PN532_I2C_Wakeup;
    pn532->log = PN532_Log;
    
    // 4. Reset e Wakeup de hardware
    pn532->reset();
    pn532->wakeup();
    
    // 5. Leitura Dummy para limpar o buffer I2C (solução para o problema de timeout anterior)
    uint8_t dummy_read[16];
    i2c_read_blocking(I2C_PORT, _I2C_ADDRESS, dummy_read, 16, false); 
    sleep_ms(10);
}
/**************************************************************************
 * End: I2C
 **************************************************************************/