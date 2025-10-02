#ifndef WIFI_H
#define WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/wifi_mgmt.h>

#define DEFAULT_WIFI_EVENT_MASK                                         \
    (NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT | \
     NET_EVENT_WIFI_DISCONNECT_COMPLETE |                               \
     NET_EVENT_WIFI_SCAN_RESULT | NET_EVENT_WIFI_SCAN_DONE |            \
     NET_EVENT_WIFI_RAW_SCAN_RESULT |                                   \
     NET_EVENT_WIFI_IFACE_STATUS | NET_WIFI_EVENT)

/**
 * Callback type for handling scan results.
 * A NULL scan_result indicates the end of the scan.
 * @param scan_result the scan results.
 */
typedef void (*wifi_scan_handler)(const struct wifi_scan_result *scan_result);
typedef void (*wifi_connect_handler)(const enum wifi_conn_status status);
typedef void (*wifi_disconnect_handler)(const enum wifi_disconn_reason reason);

/**
 * Structure to hold the WiFi interface status.
 */
typedef struct {
    struct net_if *interface;

    struct net_mgmt_event_callback mgmt_cb;

    uint64_t event_mask;
    net_mgmt_event_handler_t event_handler;

    wifi_scan_handler scan_event_handler;
    wifi_connect_handler connect_event_handler;
    wifi_disconnect_handler disconnect_event_handler;

    struct k_sem *event_sem;
} wifi_context;

void wifi_default_event_handler(struct net_mgmt_event_callback *cb,
                                uint64_t mgmt_event,
                                struct net_if *iface);

void wifi_set_scan_handler(wifi_scan_handler handler);
void wifi_set_connect_handler(wifi_connect_handler handler);
void wifi_set_disconnect_handler(wifi_disconnect_handler handler);

int wifi_connect(const char *ssid, const char *psk, enum wifi_security_type security);

int wifi_disconnect();

int wifi_scan();
int wifi_status(struct wifi_iface_status *iface_status);

enum wifi_iface_state wifi_state();

wifi_context *wifi_init();

#ifdef __cplusplus
}
#endif
#endif  // WIFI_H