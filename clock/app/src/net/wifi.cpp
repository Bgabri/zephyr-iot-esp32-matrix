
#include "wifi.hpp"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_REGISTER(wifi, LOG_LEVEL_INF);

void WiFiHandler::event_callback(uint64_t event, const void *info, size_t info_length) {}

namespace WiFi {
struct net_if *interface;
uint64_t event_mask = 0;
struct net_mgmt_event_callback mgmt_cb = {};
WiFiHandler *handlers[MAX_WIFI_HANDLERS];
int handler_count = 0;

void add_handler(WiFiHandler *handler) {
    __ASSERT(handler_count < MAX_WIFI_HANDLERS, "Max WiFi handlers reached");

    event_mask |= handler->event_mask;

    handlers[handler_count++] = handler;
    net_mgmt_init_event_callback(&mgmt_cb, event_handler, event_mask);
    net_mgmt_add_event_callback(&mgmt_cb);
}

void event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
                   struct net_if *interface) {
    LOG_DBG("Event: 0x%llx on interface %s", mgmt_event, interface->if_dev->dev->name);
    bool handled = false;
    for (int i = 0; i < handler_count; i++) {
        if (handlers[i]->event_mask & mgmt_event) {
#if CONFIG_NET_MGMT_EVENT_INFO
            handlers[i]->event_callback(mgmt_event, cb->info, cb->info_length);
#else
            handlers[i]->event_callback(mgmt_event, NULL, 0);
#endif
            handled = true;
        }
    }

    if (!handled) LOG_WRN("Event: 0x%llx not handled", mgmt_event);
}

void init() {
    interface = net_if_get_default();
    // interface = net_if_get_wifi_sta();
    if (!interface) {
        LOG_ERR("No default network interface found");
        return;
    }
    LOG_INF("%s network interface found", interface->if_dev->dev->name);
    net_mgmt_init_event_callback(&mgmt_cb, event_handler, event_mask);
    net_mgmt_add_event_callback(&mgmt_cb);
}
}  // namespace WiFi