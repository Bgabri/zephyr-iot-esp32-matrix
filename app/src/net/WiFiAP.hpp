#ifndef WIFI_AP_H
#define WIFI_AP_H

#include <zephyr/net/wifi_mgmt.h>

#include "errors.h"
#include "wifi.hpp"

#define DEFAULT_NET_EVENT_WIFI_AP_MASK                                    \
    (NET_EVENT_WIFI_AP_ENABLE_RESULT | NET_EVENT_WIFI_AP_DISABLE_RESULT | \
     NET_EVENT_WIFI_AP_STA_CONNECTED | NET_EVENT_WIFI_AP_STA_DISCONNECTED)

#define DEFAULT_WIFI_AP_SSID CONFIG_AP_SSID
#define DEFAULT_WIFI_AP_PSK CONFIG_AP_PSK
#define DEFAULT_WIFI_AP_IP_ADDRESS CONFIG_AP_IP_ADDRESS
#define DEFAULT_WIFI_AP_NETMASK CONFIG_AP_NETMASK

#define MAC_STR "%02X:%02X:%02X:%02X:%02X:%02X"
#define MAC_STR_ARGS(mac) \
    (mac)[0], (mac)[1], (mac)[2], (mac)[3], (mac)[4], (mac)[5]

class WiFiAP : public WiFiHandler {
   private:
    struct wifi_connect_req_params ap_config;
    struct in_addr addr;
    struct in_addr netmaskAddr;

   public:
    WiFiAP(const char *ssid = DEFAULT_WIFI_AP_SSID, const char *psk = DEFAULT_WIFI_AP_PSK, uint8_t hidden = 0);
    WiFiAP(uint8_t hidden): WiFiAP(DEFAULT_WIFI_AP_SSID, DEFAULT_WIFI_AP_PSK, hidden) {};
    ~WiFiAP() = default;
    void event_callback(uint64_t event, const void *info, size_t info_length) override;
    void set_config(const struct wifi_connect_req_params &config) {
        ap_config = config;
    }
    err enable();

    err disable();
};

#endif  // WIFI_AP_H