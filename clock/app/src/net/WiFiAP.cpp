#include "WiFiAP.hpp"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4_server.h>

#include "errors.h"

LOG_MODULE_REGISTER(wifi_ap);

void enable_dhcpv4_server(struct net_if* ap_iface, struct in_addr addr, struct in_addr netmaskAddr) {
    net_if_ipv4_set_gw(ap_iface, &addr);

    if (net_if_ipv4_addr_add(ap_iface, &addr, NET_ADDR_MANUAL, 0) == NULL) {
        LOG_ERR("unable to set IP address for AP interface");
    }

    if (!net_if_ipv4_set_netmask_by_addr(ap_iface, &addr, &netmaskAddr)) {
        LOG_ERR("Unable to set netmask for AP interface");
    }

    addr.s4_addr[3] += 10; /* Starting IPv4 address for DHCPv4 address pool. */

    if (net_dhcpv4_server_start(ap_iface, &addr) != 0) {
        LOG_ERR("DHCP server did not start for desired IP");
        return;
    }
}

WiFiAP::WiFiAP(const char* ssid, const char* psk, uint8_t hidden) : WiFiHandler(DEFAULT_NET_EVENT_WIFI_AP_MASK) {
    int ret;
    ret = net_addr_pton(AF_INET, DEFAULT_WIFI_AP_IP_ADDRESS, &addr);
    __ASSERT(ret == 0, "Invalid IP address: %s", DEFAULT_WIFI_AP_IP_ADDRESS);
    ret = net_addr_pton(AF_INET, DEFAULT_WIFI_AP_NETMASK, &netmaskAddr);
    __ASSERT(ret == 0, "Invalid netmask: %s", DEFAULT_WIFI_AP_NETMASK);

    ap_config = {};
    ap_config.ssid = (const uint8_t*)ssid;
    ap_config.ssid_length = strlen(ssid);
    ap_config.psk = (const uint8_t*)psk;
    ap_config.psk_length = strlen(psk);
    ap_config.ignore_broadcast_ssid = hidden;

    if (ap_config.psk_length == 0) {
        ap_config.security = WIFI_SECURITY_TYPE_NONE;
    } else {
        ap_config.security = WIFI_SECURITY_TYPE_PSK;
    }

    WiFi::add_handler(this);
}

err WiFiAP::enable() {
    WiFi::init();

    LOG_INF("Turning on AP Mode");

    enable_dhcpv4_server(WiFi::interface, addr, netmaskAddr);

    int ret = net_mgmt(NET_REQUEST_WIFI_AP_ENABLE, WiFi::interface, &ap_config,
                       sizeof(struct wifi_connect_req_params));

    return ret;
}

err WiFiAP::disable() {
    int ret;
    ret = net_dhcpv4_server_stop(WiFi::interface);
    ERR_CHECK(ret, "Failed to stop DHCPv4 server");
    
    ret = net_if_ipv4_addr_rm(WiFi::interface, &addr);
    ERR_CHECK(ret, "Failed to remove IP address from interface");
    return net_mgmt(NET_REQUEST_WIFI_AP_DISABLE, WiFi::interface, NULL, 0);
}

void WiFiAP::event_callback(uint64_t event, const void* info, size_t info_length) {
    switch (event) {
        case NET_EVENT_WIFI_AP_ENABLE_RESULT:

            char ip_addr_str[NET_IPV4_ADDR_LEN];
            net_addr_ntop(AF_INET, &addr, ip_addr_str, sizeof(ip_addr_str));
            LOG_INF("AP Mode enabled on %s (%s)", ap_config.ssid, ip_addr_str);
            break;
        case NET_EVENT_WIFI_AP_DISABLE_RESULT:
            LOG_INF("AP Mode is disabled.");
            break;
        case NET_EVENT_WIFI_AP_STA_CONNECTED: {
            struct wifi_ap_sta_info* sta_info = (struct wifi_ap_sta_info*)info;
            LOG_INF("Station: " MAC_STR " joined", MAC_STR_ARGS(sta_info->mac));
            break;
        }
        case NET_EVENT_WIFI_AP_STA_DISCONNECTED: {
            struct wifi_ap_sta_info* sta_info = (struct wifi_ap_sta_info*)info;
            LOG_INF("Station: " MAC_STR " left", MAC_STR_ARGS(sta_info->mac));
            break;
        }
    }
}
