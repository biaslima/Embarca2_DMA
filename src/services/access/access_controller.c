#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/rtc.h"

#include "access_controller.h"

// Módulos externos
#include "network_manager.h"
#include "api_client.h"
#include "offline_cache.h"
#include "sd_manager.h"
#include "ui_controller.h"
#include "relay_hal.h"
#include "board_config.h"

// ------------------------------------------------------------
//            Controle de Janela de Horário
// ------------------------------------------------------------
static bool check_time_window(const char* start_str, const char* end_str) {
    int sh, sm, eh, em;

    if (sscanf(start_str, "%d:%d", &sh, &sm) != 2) return true;
    if (sscanf(end_str, "%d:%d", &eh, &em) != 2) return true;

    datetime_t now;
    if (!rtc_get_datetime(&now)) return true;

    int now_mins   = now.hour * 60 + now.min;
    int start_mins = sh * 60 + sm;
    int end_mins   = eh * 60 + em;

    // Janela normal
    if (start_mins < end_mins)
        return (now_mins >= start_mins && now_mins < end_mins);

    // Janela cruzando meia-noite
    return (now_mins >= start_mins || now_mins < end_mins);
}

// ------------------------------------------------------------
//              Controle de Sincronização
// ------------------------------------------------------------
static absolute_time_t last_sync_time;

bool access_init(void) {
    relay_init();

    printf("[ACCESS INFO] Inicializando armazenamento.\n");

    if (!sd_init()) {
        printf("[ACCESS WARN] SD indisponível — modo degradado.\n");
    }

    if (!cache_init()) {
        printf("[ACCESS WARN] Cache offline indisponível.\n");
    }

    last_sync_time = get_absolute_time();
    return true;
}

// ------------------------------------------------------------
//                 Processo de Autenticação
// ------------------------------------------------------------
void access_process_card(const char* uid) {
    bool granted = false;
    bool time_error = false;

    char nome_usuario[64] = "Desconhecido";
    char motivo[64] = {0};

    ui_show_processing();

    // ============================================================
    //                           1. ONLINE
    // ============================================================
    if (network_get_status() >= NET_CONNECTED) {
        api_response_t api_resp;

        if (api_validate_card(uid, &api_resp)) {
            printf("[ACCESS ONLINE] Resposta recebida.\n");

            if (api_resp.access_granted) {
                bool dentro_janela = true;

                if (api_resp.has_time_restriction) {
                    dentro_janela = check_time_window(
                        api_resp.time_window_start,
                        api_resp.time_window_end
                    );
                }

                if (dentro_janela) {
                    granted = true;
                    snprintf(nome_usuario, sizeof(nome_usuario), "%s", api_resp.user_name);
                    strcpy(motivo, "Online OK");
                } else {
                    granted = false;
                    time_error = true;
                    strcpy(motivo, "Horario (Online)");
                }
            } else {
                granted = false;
                snprintf(motivo, sizeof(motivo), "%s", api_resp.message);
            }

            goto decision_made;
        }

        printf("[ACCESS WARN] Falha na API — tentando offline.\n");
    }

    // ============================================================
    //                  2. OFFLINE (CACHE)
    // ============================================================
    {
        cache_entry_t entry;

        if (cache_check_uid(uid, &entry)) {
            printf("[ACCESS OFFLINE] UID encontrado no cache.\n");

            snprintf(nome_usuario, sizeof(nome_usuario), "%s", entry.name);

            if (entry.restricted) {
                datetime_t t;

                if (rtc_get_datetime(&t) && t.year > 2020) {
                    if (check_time_window(entry.start_time, entry.end_time)) {
                        granted = true;
                        strcpy(motivo, "Offline Cache");
                    } else {
                        granted = false;
                        time_error = true;
                        strcpy(motivo, "Horario (Offline)");
                    }
                } else {
                    // RTC inválido
                    granted = true;
                    strcpy(motivo, "Offline (RTC inválido)");
                }
            }
            else {
                granted = true;
                strcpy(motivo, "Offline Cache");
            }
        } else {
            granted = false;
            strcpy(motivo, "Nao Encontrado");
        }
    }

    // ============================================================
    //                 3. DECISÃO FINAL
    // ============================================================
decision_made:

    printf("[ACCESS DECISION] %s -> %s (%s)\n",
           granted ? "PERMITIDO" : "NEGADO",
           granted ? nome_usuario : uid,
           motivo);

    if (granted) {
        ui_show_access_granted(nome_usuario);
        relay_pulse(3000);
        sd_log_access(uid, "PERMITIDO");
    } else {
        ui_show_access_denied(motivo, time_error);
        sd_log_access(uid, "NEGADO");
    }

    sleep_ms(1500);
    ui_show_idle();
}

// ------------------------------------------------------------
//                Sincronização Automática
// ------------------------------------------------------------
void access_check_sync(void) {
    if (network_get_status() < NET_CONNECTED)
        return;

    int64_t delta_us =
        absolute_time_diff_us(last_sync_time, get_absolute_time());

    if (delta_us > (int64_t)SYNC_INTERVAL_MS * 1000) {
        printf("[ACCESS SYNC] Iniciando sincronização automática...\n");
        access_force_sync();
        last_sync_time = get_absolute_time();
    }
}

// ------------------------------------------------------------
//                Sincronização Manual
// ------------------------------------------------------------
void access_force_sync(void) {
    ui_show_syncing();

    if (cache_sync()) {
        printf("[ACCESS SYNC] Concluída.\n");
    } else {
        printf("[ACCESS SYNC] Falhou.\n");
    }

    ui_show_idle();
}
