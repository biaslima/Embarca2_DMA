#include <stdio.h>
#include <time.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/dns.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwip/ip_addr.h"

#include "hardware/rtc.h"

#include "network_manager.h"
#include "board_config.h"

/* ------------------------------------------------------------
 *  Network Manager — Wi-Fi + NTP (retries adaptativos)
 * ------------------------------------------------------------ */

#define NTP_SERVER                 "pool.ntp.org"
#define NTP_PORT                   123
#define NTP_MSG_LEN                48
#define NTP_DELTA                  2208988800UL

#define WIFI_CONNECT_TIMEOUT_MS    5000
#define FAST_RETRY_LIMIT           5
#define FAST_RETRY_INTERVAL_MS     5000
#define SLOW_RETRY_INTERVAL_MS     150000

#define NTP_SYNC_INTERVAL_MS       (3600 * 1000)

static struct udp_pcb *ntp_pcb = NULL;
static network_status_t current_status = NET_DISCONNECTED;

static absolute_time_t state_timer;
static absolute_time_t last_ntp_sync;

static int retry_count = 0;
static uint32_t current_retry_interval_ms = FAST_RETRY_INTERVAL_MS;

static bool ntp_synced_once = false;

/* ------------------------------------------------------------
 *  Callback NTP
 * ------------------------------------------------------------ */
static void ntp_recv(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                     const ip_addr_t *addr, u16_t port)
{
    if (!p) return;

    if (p->tot_len >= NTP_MSG_LEN) {

        uint8_t mode = pbuf_get_at(p, 0) & 0x07;
        uint8_t stratum = pbuf_get_at(p, 1);

        if (mode == 4 && stratum != 0) {
            uint8_t sec_buf[4];
            pbuf_copy_partial(p, sec_buf, sizeof(sec_buf), 40);

            uint32_t seconds_since_1900 =
                ((uint32_t)sec_buf[0] << 24) |
                ((uint32_t)sec_buf[1] << 16) |
                ((uint32_t)sec_buf[2] << 8)  |
                (uint32_t)sec_buf[3];

            time_t epoch = (time_t)(seconds_since_1900 - NTP_DELTA);
            epoch -= (3 * 3600);

            struct tm tm_buf;
            if (gmtime_r(&epoch, &tm_buf) != NULL) {

                datetime_t dt = {
                    .year  = (int16_t)(tm_buf.tm_year + 1900),
                    .month = (int8_t)(tm_buf.tm_mon + 1),
                    .day   = (int8_t) tm_buf.tm_mday,
                    .dotw  = (int8_t) tm_buf.tm_wday,
                    .hour  = (int8_t) tm_buf.tm_hour,
                    .min   = (int8_t) tm_buf.tm_min,
                    .sec   = (int8_t) tm_buf.tm_sec
                };

                rtc_set_datetime(&dt);
                ntp_synced_once = true;
                last_ntp_sync = get_absolute_time();
                current_status = NET_SYNCED;

                printf("[NET] NTP OK: %04d-%02d-%02d %02d:%02d:%02d\n",
                       dt.year, dt.month, dt.day, dt.hour, dt.min, dt.sec);
            }
        }
    }

    pbuf_free(p);
}

/* ------------------------------------------------------------
 *  DNS → envia requisição NTP
 * ------------------------------------------------------------ */
static void ntp_dns_found(const char *hostname, const ip_addr_t *ipaddr, void *arg)
{
    if (!ipaddr || !ntp_pcb) return;

    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, NTP_MSG_LEN, PBUF_RAM);
    if (!p) return;

    uint8_t *req = (uint8_t *)p->payload;
    memset(req, 0, NTP_MSG_LEN);
    req[0] = 0x1b;

    udp_sendto(ntp_pcb, p, (ip_addr_t*)ipaddr, NTP_PORT);
    pbuf_free(p);

    printf("[NET] NTP enviado: %s\n", ipaddr_ntoa(ipaddr));
}

/* ------------------------------------------------------------
 *  Envio de requisição NTP
 * ------------------------------------------------------------ */
static void ntp_request(void)
{
    if (!ntp_pcb) return;

    ip_addr_t cached_ip;
    err_t r = dns_gethostbyname(NTP_SERVER, &cached_ip, ntp_dns_found, NULL);

    if (r == ERR_OK) {

        struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, NTP_MSG_LEN, PBUF_RAM);
        if (!p) return;

        uint8_t *req = (uint8_t *)p->payload;
        memset(req, 0, NTP_MSG_LEN);
        req[0] = 0x1b;

        udp_sendto(ntp_pcb, p, &cached_ip, NTP_PORT);
        pbuf_free(p);

        printf("[NET] NTP enviado (cache)\n");
    }
}

/* ------------------------------------------------------------
 *  Inicialização
 * ------------------------------------------------------------ */
bool network_init(void)
{
    printf("[NET] Init Wi-Fi\n");

    if (cyw43_arch_init()) {
        printf("[NET] ERRO cyw43\n");
        return false;
    }

    cyw43_arch_enable_sta_mode();
    rtc_init();

    ntp_pcb = udp_new();
    if (ntp_pcb) {
        udp_bind(ntp_pcb, IP_ADDR_ANY, 0);
        udp_recv(ntp_pcb, ntp_recv, NULL);
    }

    current_status = NET_DISCONNECTED;
    state_timer = get_absolute_time();
    last_ntp_sync = (absolute_time_t){0};
    retry_count = 0;
    current_retry_interval_ms = FAST_RETRY_INTERVAL_MS;
    ntp_synced_once = false;

    return true;
}

/* ------------------------------------------------------------
 *  Checagem curta de conectividade
 * ------------------------------------------------------------ */
static bool quick_connectivity_check(void)
{
    ip_addr_t tmp;
    err_t r = dns_gethostbyname(NTP_SERVER, &tmp, NULL, NULL);
    return (r == ERR_OK || r == ERR_INPROGRESS);
}

/* ------------------------------------------------------------
 *  Máquina de estados (loop)
 * ------------------------------------------------------------ */
void network_task(void)
{
#if PICO_CYW43_ARCH_POLL
    cyw43_arch_poll();
#endif

    uint64_t elapsed_us =
        absolute_time_diff_us(state_timer, get_absolute_time());

    switch (current_status) {

        case NET_DISCONNECTED:
        case NET_ERROR:

            if (elapsed_us > (uint64_t)current_retry_interval_ms * 1000ULL) {

                printf("[NET] Tentativa %d...\n", retry_count + 1);

                int res = cyw43_arch_wifi_connect_timeout_ms(
                    WIFI_SSID, WIFI_PASS,
                    CYW43_AUTH_WPA2_AES_PSK,
                    WIFI_CONNECT_TIMEOUT_MS);

                if (res == 0) {

                    uint32_t start_ms = to_ms_since_boot(get_absolute_time());
                    bool ok = false;

                    while (to_ms_since_boot(get_absolute_time()) - start_ms < 3000) {
#if PICO_CYW43_ARCH_POLL
                        cyw43_arch_poll();
#endif
                        if (quick_connectivity_check()) {
                            ok = true;
                            break;
                        }
                        sleep_ms(100);
                    }

                    if (ok) {
                        printf("[NET] Conectado\n");

                        current_status = NET_CONNECTED;
                        retry_count = 0;
                        current_retry_interval_ms = FAST_RETRY_INTERVAL_MS;
                        state_timer = get_absolute_time();

                        ntp_request();
                    } else {
                        retry_count++;
                        state_timer = get_absolute_time();
                    }
                } else {
                    retry_count++;
                    state_timer = get_absolute_time();
                }

                if (retry_count >= FAST_RETRY_LIMIT) {
                    current_retry_interval_ms = SLOW_RETRY_INTERVAL_MS;
                    printf("[NET] Recuo: %u ms\n", current_retry_interval_ms);
                }
            }
            break;

        case NET_CONNECTED:
            if (ntp_synced_once) {
                current_status = NET_SYNCED;
                state_timer = get_absolute_time();
            }
            break;

        case NET_SYNCED:
            if (ntp_synced_once &&
                absolute_time_diff_us(last_ntp_sync, get_absolute_time()) >
                (int64_t)NTP_SYNC_INTERVAL_MS * 1000LL) {

                ntp_request();
                last_ntp_sync = get_absolute_time();
            }
            break;

        default:
            break;
    }
}

/* ------------------------------------------------------------
 *  API pública
 * ------------------------------------------------------------ */
network_status_t network_get_status(void)
{
    return current_status;
}

void network_get_timestamp(char *buffer, size_t len)
{
    datetime_t t;

    if (rtc_get_datetime(&t) &&
        (current_status == NET_SYNCED || ntp_synced_once)) {

        snprintf(buffer, len,
                 "%04d-%02d-%02d %02d:%02d:%02d",
                 t.year, t.month, t.day,
                 t.hour, t.min, t.sec);

    } else {
        uint32_t ms = to_ms_since_boot(get_absolute_time());
        uint32_t s = ms / 1000;
        uint32_t hh = s / 3600;
        uint32_t mm = (s % 3600) / 60;
        uint32_t ss = s % 60;

        snprintf(buffer, len,
                 "BOOT+%02u:%02u:%02u",
                 (unsigned)hh, (unsigned)mm, (unsigned)ss);
    }
}
