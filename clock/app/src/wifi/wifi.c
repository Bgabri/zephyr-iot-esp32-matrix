
#include "wifi.h"

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/sys/__assert.h>

LOG_MODULE_REGISTER(wifi);

#if CONFIG_WIFI_EVENT_WAIT_TIMEOUT > 0
#define WIFI_EVENT_WAIT_TIMEOUT K_MSEC(CONFIG_WIFI_EVENT_WAIT_TIMEOUT)
#else
#define WIFI_EVENT_WAIT_TIMEOUT K_FOREVER
#endif

#define WIFI_EVENT_SCAN_DELAY 100

K_SEM_DEFINE(wifi_event_sem, 1, 1);

wifi_context wifi_ctx_global = {
    .event_sem = &wifi_event_sem,
};

void wifi_default_scan_callback(const struct wifi_scan_result *scan_result) {
    if (scan_result == NULL) {
        LOG_INF("WiFi scan completed");
        return;
    }
    LOG_INF("Found SSID: %s, RSSI: %d", scan_result->ssid, scan_result->rssi);
}

void wifi_default_connect_callback(const enum wifi_conn_status status) {
    if (status == WIFI_STATUS_CONN_SUCCESS) {
        LOG_INF("WiFi connected successfully");
    } else {
        LOG_INF("WiFi connection failed: (%d) %s", status, wifi_conn_status_txt(status));
    }
}

void wifi_default_disconnect_callback(const enum wifi_disconn_reason reason) {
    LOG_INF("WiFi disconnected, reason: %d", reason);
}

/**
 * @brief Default event handler for WiFi events.
 *
 * This function handles various WiFi events such as scan results, connection results,
 * disconnection results, and interface status changes. It invokes the appropriate
 * user-defined callbacks for each event type.
 *
 * @param cb Pointer to the net_mgmt_event_callback structure containing event information.
 * @param mgmt_event The management event type.
 * @param interface Pointer to the network interface associated with the event.
 */
void wifi_default_event_handler(struct net_mgmt_event_callback *cb,
                                uint64_t mgmt_event,
                                struct net_if *interface) {
    LOG_HEXDUMP_DBG(cb->info, cb->info_length, "Event info");
    switch (mgmt_event) {
        case NET_EVENT_WIFI_SCAN_RESULT:
            wifi_ctx_global.scan_event_handler((const struct wifi_scan_result *)cb->info);
            break;
        case NET_EVENT_WIFI_SCAN_DONE:
            LOG_DBG("Scan done event");
            wifi_ctx_global.scan_event_handler(NULL);
            k_sem_give(wifi_ctx_global.event_sem);
            break;
        case NET_EVENT_WIFI_IFACE_STATUS:
            struct wifi_iface_status *iface_status = (struct wifi_iface_status *)cb->info;
            enum wifi_iface_state state = (enum wifi_iface_state) iface_status->state;
            LOG_INF("net interface status: (%d) %s ", state, wifi_state_txt(state));
            break;
        case NET_EVENT_WIFI_CONNECT_RESULT:
            struct wifi_status *status = (struct wifi_status *)cb->info;

            enum wifi_conn_status conn_status = status->conn_status;

            if (conn_status < 0) conn_status = WIFI_STATUS_CONN_FAIL;
            wifi_ctx_global.connect_event_handler(conn_status);

            k_sem_give(wifi_ctx_global.event_sem);
            break;
        case NET_EVENT_WIFI_DISCONNECT_RESULT:
            status = (struct wifi_status *)cb->info;

            enum wifi_disconn_reason reason = status->disconn_reason;
            if (reason < 0) reason = WIFI_REASON_DISCONN_UNSPECIFIED;

            wifi_ctx_global.disconnect_event_handler(reason);

            LOG_INF("Disconnected: (%d)", reason);
            k_sem_give(wifi_ctx_global.event_sem);
            break;
        default:
            LOG_WRN("Unhandled event: %llu", mgmt_event);
            break;
    }
}

/**
 * @brief Sets the WiFi scan event handler.
 * @param handler Function pointer to the scan event handler.
 */
void wifi_set_scan_handler(wifi_scan_handler handler) {
    __ASSERT(handler != NULL, "Scan handler cannot be NULL");
    wifi_ctx_global.scan_event_handler = handler;
}

/**
 * @brief Sets the WiFi connect event handler.
 * @param handler Function pointer to the connect event handler.
 */
void wifi_set_connect_handler(wifi_connect_handler handler) {
    __ASSERT(handler != NULL, "connect handler cannot be NULL");
    wifi_ctx_global.connect_event_handler = handler;
}

/**
 * @brief Sets the WiFi disconnect event handler.
 * @param handler Function pointer to the disconnect event handler.
 */
void wifi_set_disconnect_handler(wifi_disconnect_handler handler) {
    __ASSERT(handler != NULL, "disconnect handler cannot be NULL");
    wifi_ctx_global.disconnect_event_handler = handler;
}

/**
 * @brief triggers a WiFi connect event when the interface is ready.
 *
 * @param ssid SSID of the network to connect to.
 * @param psk Pre-shared key (password) for the network.
 * @param security Security type of the network (e.g., WPA2, WPA3).
 *
 * @return - 0 on success.
 * @return - < 0 on failure.
 */
int wifi_connect(const char *ssid, const char *psk, enum wifi_security_type security) {
#if CONFIG_WIFI_SCAN_ONLY
    return -ENOSYS;
#else
    __ASSERT(wifi_ctx_global.interface != NULL, "WiFi interface is uninitialized");
    LOG_DBG("Connecting to SSID: %s psk: %s security: %d", ssid, psk, security);

    if (wifi_state() == WIFI_STATE_COMPLETED) return -EISCONN;  // Already connected

    int ret = 0;
    ret = k_sem_take(wifi_ctx_global.event_sem, WIFI_EVENT_WAIT_TIMEOUT);
    if (ret != 0) return ret;

    struct wifi_connect_req_params params = {
        .ssid = (const uint8_t*) ssid,
        .ssid_length = strlen(ssid),
        .psk = (const uint8_t*)  psk,
        .psk_length = strlen(psk),
        .channel = WIFI_CHANNEL_ANY,
        .security = security,
    };

    ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, wifi_ctx_global.interface, &params, sizeof(params));

    if (ret) {
        k_sem_give(wifi_ctx_global.event_sem);
        LOG_DBG("Failed to connect to %s : %d", ssid, ret);
    } else LOG_DBG("Connection request sent to %s", ssid);

    return ret;
#endif
}

/**
 * @brief triggers a WiFi disconnect event when the interface is connected.
 *
 * @return - 0 on success.
 * @return - < 0 on failure.
 */
int wifi_disconnect() {
#if CONFIG_WIFI_SCAN_ONLY
    return -ENOSYS;
#else
    __ASSERT(wifi_ctx_global.interface != NULL, "WiFi interface is uninitialized");

    if (wifi_state() != WIFI_STATE_COMPLETED) return -ENOTCONN;  // Not connected

    int ret = 0;
    ret = k_sem_take(wifi_ctx_global.event_sem, WIFI_EVENT_WAIT_TIMEOUT);
    if (ret != 0) return ret;

    ret = net_mgmt(NET_REQUEST_WIFI_DISCONNECT, wifi_ctx_global.interface, NULL, 0);

    if (ret) {
        k_sem_give(wifi_ctx_global.event_sem);
        LOG_DBG("net_mgmt disconnect request failed: %d", ret);
    } else LOG_DBG("Disconnect request sent");
    return ret;
#endif
}

/**
 * @brief Triggers a WiFI scan event when the interface is ready.
 *
 * @return - 0 on success.
 * @return - < 0 on failure.
 */
int wifi_scan() {
    __ASSERT(wifi_ctx_global.interface != NULL, "WiFi interface is uninitialized");
    int ret = 0;
    ret = k_sem_take(wifi_ctx_global.event_sem, WIFI_EVENT_WAIT_TIMEOUT);
    k_msleep(WIFI_EVENT_SCAN_DELAY);  // give time for prev wifi events to be ended/processed
    if (ret != 0) return ret;

    ret = net_mgmt(NET_REQUEST_WIFI_SCAN, wifi_ctx_global.interface, NULL, 0);

    if (ret) {
        k_sem_give(wifi_ctx_global.event_sem);
        LOG_DBG("net_mgmt scan request failed: %d", ret);
    } else LOG_DBG("Scan request sent");

    return ret;
}

/**
 * @brief Get the current WiFi interface status.
 *
 * @param iface_status Pointer to a wifi_iface_status structure to be filled with the current status.
 *
 * @return - 0 on success.
 * @return - < 0  on failure.
 */
int wifi_status(struct wifi_iface_status *iface_status) {
    __ASSERT(wifi_ctx_global.interface != NULL, "WiFi interface is uninitialized");
    int ret = 0;
    ret = k_sem_take(wifi_ctx_global.event_sem, WIFI_EVENT_WAIT_TIMEOUT);
    if (ret != 0) return ret;

    ret = net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, wifi_ctx_global.interface, iface_status, sizeof(struct wifi_iface_status));
    if (ret) LOG_DBG("net_mgmt status request failed: %d", ret);
    else LOG_DBG("Status request sent");

    k_sem_give(wifi_ctx_global.event_sem);
    return ret;
}

/**
 * @brief Get the current WiFi interface state.
 *
 * @return enum wifi_iface_state Current state of the WiFi interface.
 */
enum wifi_iface_state wifi_state() {
    struct wifi_iface_status iface_status = {0};
    int ret = wifi_status(&iface_status);
    if (ret != 0) return (enum wifi_iface_state)-1;

    enum wifi_iface_state state = (enum wifi_iface_state) iface_status.state;
    LOG_DBG("net interface status: (%d) %s ", state, wifi_state_txt(state));
    return state;
}

/**
 * @brief Initialize the WiFi context and set up event handling.
 *
 * @return wifi_context* Pointer to the initialized WiFi context, or NULL on failure.
 */
wifi_context *wifi_init() {
    wifi_ctx_global.interface = net_if_get_default();
    // ctx.interface = net_if_get_wifi_sta(); // TODO: which one is better?
    if (wifi_ctx_global.interface == NULL) return NULL;

    wifi_ctx_global.event_mask = DEFAULT_WIFI_EVENT_MASK;
    wifi_ctx_global.event_handler = wifi_default_event_handler;

    wifi_ctx_global.scan_event_handler = wifi_default_scan_callback;
    wifi_ctx_global.connect_event_handler = wifi_default_connect_callback;
    wifi_ctx_global.disconnect_event_handler = wifi_default_disconnect_callback;

    net_mgmt_init_event_callback(&wifi_ctx_global.mgmt_cb, wifi_ctx_global.event_handler, wifi_ctx_global.event_mask);
    net_mgmt_add_event_callback(&wifi_ctx_global.mgmt_cb);
    return &wifi_ctx_global;
}
