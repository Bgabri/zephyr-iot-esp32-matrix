#ifndef WIFI_H
#define WIFI_H

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi.h>
#include <zephyr/net/wifi_mgmt.h>

#define MAX_WIFI_HANDLERS 8

class WiFiHandler {
   public:
    WiFiHandler(uint64_t mask = 0) : event_mask(mask) {}
    ~WiFiHandler() = default;
    uint64_t event_mask = 0;
    virtual void event_callback(uint64_t event, const void *info, size_t info_length);
};

namespace WiFi {
extern struct net_if *interface;
extern uint64_t event_mask;
extern struct net_mgmt_event_callback mgmt_cb;

extern WiFiHandler *handlers[MAX_WIFI_HANDLERS];
extern int handler_count;

void add_handler(WiFiHandler *handler);

void event_handler(struct net_mgmt_event_callback *cb,
                   uint64_t mgmt_event,
                   struct net_if *interface);
void init();
};  // namespace WiFi
#endif  // WIFI_H
