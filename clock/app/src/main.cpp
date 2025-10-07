/*
 * Copyright (c) 2023, Emna Rekik
 * Copyright (c) 2024, Nordic Semiconductor
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <inttypes.h>
#include <stdio.h>
#include <zephyr/data/json.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4_server.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>
#include <zephyr/net/net_config.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/tls_credentials.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/sys/util_macro.h>

#include "zephyr/device.h"
#include "zephyr/sys/util.h"

LOG_MODULE_REGISTER(main);

#define MACSTR "%02X:%02X:%02X:%02X:%02X:%02X"

#define MY_PORT 8080

#define CONFIG_WIFI_SAMPLE_AP_SSID "Zephyr-AP"
#define CONFIG_WIFI_SAMPLE_AP_PSK "password123"
#define WIFI_SAMPLE_DHCPV4_START 1
#define CONFIG_WIFI_SAMPLE_AP_IP_ADDRESS "192.168.4.1"
#define CONFIG_WIFI_SAMPLE_AP_NETMASK "255.255.255.0"

#define NET_EVENT_WIFI_MASK                                               \
    (NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT |   \
     NET_EVENT_WIFI_AP_ENABLE_RESULT | NET_EVENT_WIFI_AP_DISABLE_RESULT | \
     NET_EVENT_WIFI_AP_STA_CONNECTED | NET_EVENT_WIFI_AP_STA_DISCONNECTED)

static struct net_if *ap_iface;
static struct wifi_connect_req_params ap_config;

static struct net_mgmt_event_callback cb;

static const char response_404[] = "Oops, page not found!";
static int default_handler(struct http_client_ctx *client, enum http_data_status status,
                           const struct http_request_ctx *request_ctx,
                           struct http_response_ctx *response_ctx, void *user_data) {
    if (status == HTTP_SERVER_DATA_FINAL) {
        response_ctx->status = (enum http_status)404;
        response_ctx->body = (const uint8_t *)response_404;
        response_ctx->body_len = sizeof(response_404) - 1;
        response_ctx->final_chunk = true;
    }

    return 0;
}

static int my_socket_create(const struct http_service_desc *svc, int af, int proto) {
    LOG_INF("Creating socket for af %d, proto %d", af, proto);
    int fd;
    int ret;

    fd = zsock_socket(af, SOCK_STREAM, proto);
    if (fd < 0) {
        return fd;
    }
    struct ifreq ifreq = {0};

    ret = net_if_get_name(ap_iface, ifreq.ifr_name, sizeof(ifreq.ifr_name));
    if (ret < 0) {
        LOG_ERR("Failed to get interface name (%d)", ret);
        zsock_close(fd);
        return ret;
    }
    ret = zsock_setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, &ifreq,
                           sizeof(ifreq));
    if (ret < 0) {
        LOG_ERR("Failed to bind socket to interface (%d)", ret);
        zsock_close(fd);
        return ret;
    }
    return fd;
}

static const struct http_service_config my_service_config = {
    .socket_create = my_socket_create,
};

static struct http_resource_detail_dynamic resource_detail = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .type = HTTP_RESOURCE_TYPE_DYNAMIC,
    },
    .cb = default_handler,
    .user_data = NULL,
};

static uint16_t http_service_port = 8080;
HTTP_SERVICE_DEFINE(my_service, NULL, &http_service_port, 3, 10, NULL, NULL, &my_service_config);
HTTP_RESOURCE_DEFINE(my_resource, my_service, "/", &resource_detail);

static void socket_http() {
    int ret;
    int srv_fd = my_socket_create(NULL, AF_INET, IPPROTO_TCP);

    struct sockaddr_in srv_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(MY_PORT),
        .sin_addr = {
            .s_addr = htonl(INADDR_ANY),
        },
    };

    ret = zsock_bind(srv_fd, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
    if (ret < 0) {
        LOG_ERR("zsock_bind failed: %d", ret);
        zsock_close(srv_fd);
        return;
    }

    ret = zsock_listen(srv_fd, 1);
    if (ret < 0) {
        LOG_ERR("zsock_listen failed: %d", ret);
        zsock_close(srv_fd);
        return;
    }

    LOG_INF("Listening for connections on port %d", MY_PORT);

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_addr_len = sizeof(cli_addr);
        int cli_fd = zsock_accept(srv_fd,
                                  (struct sockaddr *)&cli_addr,
                                  &cli_addr_len);
        if (cli_fd < 0) {
            LOG_ERR("zsock_accept failed: %d", cli_fd);
            continue;
        }

        LOG_INF("Client connected");

        /* Echo / log loop */
        while (1) {
            char buf[256];
            ssize_t recvd = zsock_recv(cli_fd, buf, sizeof(buf) - 1, 0);
            if (recvd <= 0) {
                if (recvd == 0) {
                    LOG_INF("Client closed connection");
                } else {
                    LOG_ERR("zsock_recv error: %d", (int)recvd);
                }
                break;
            }
            buf[recvd] = '\0';
            LOG_INF("Received %d bytes: %s", (int)recvd, buf);

            ssize_t sent = zsock_send(cli_fd, buf, recvd, 0);
            if (sent < 0) {
                LOG_ERR("zsock_send error: %d", (int)sent);
                break;
            }
            LOG_INF("Sent back %d bytes", (int)sent);
        }

        zsock_close(cli_fd);
    }

    /* Never reached */
    zsock_close(srv_fd);
}

static void set_ap_static_ip(struct net_if *ap_iface) {
    struct in_addr addr, netmaskAddr;

    if (net_addr_pton(AF_INET, CONFIG_WIFI_SAMPLE_AP_IP_ADDRESS, &addr)) {
        LOG_ERR("Invalid address: %s", CONFIG_WIFI_SAMPLE_AP_IP_ADDRESS);
        return;
    }

    if (net_addr_pton(AF_INET, CONFIG_WIFI_SAMPLE_AP_NETMASK, &netmaskAddr)) {
        LOG_ERR("Invalid netmask: %s", CONFIG_WIFI_SAMPLE_AP_NETMASK);
        return;
    }

    net_if_ipv4_set_gw(ap_iface, &addr);

    if (net_if_ipv4_addr_add(ap_iface, &addr, NET_ADDR_MANUAL, 0) == NULL) {
        LOG_ERR("Unable to set IP address for AP interface");
    }

    if (!net_if_ipv4_set_netmask_by_addr(ap_iface, &addr, &netmaskAddr)) {
        LOG_ERR("Unable to set netmask for AP interface: %s",CONFIG_ZVFS_EVENTFD_MAX
                CONFIG_WIFI_SAMPLE_AP_NETMASK);
    }

    LOG_INF("Static IP and netmask set for AP interface");
}

static void enable_dhcpv4_server(struct net_if *ap_iface) {
    static struct in_addr addr;
    static struct in_addr netmaskAddr;

    if (net_addr_pton(AF_INET, CONFIG_WIFI_SAMPLE_AP_IP_ADDRESS, &addr)) {
        LOG_ERR("Invalid address: %s", CONFIG_WIFI_SAMPLE_AP_IP_ADDRESS);
        return;
    }

    if (net_addr_pton(AF_INET, CONFIG_WIFI_SAMPLE_AP_NETMASK, &netmaskAddr)) {
        LOG_ERR("Invalid netmask: %s", CONFIG_WIFI_SAMPLE_AP_NETMASK);
        return;
    }

    net_if_ipv4_set_gw(ap_iface, &addr);

    if (net_if_ipv4_addr_add(ap_iface, &addr, NET_ADDR_MANUAL, 0) == NULL) {
        LOG_ERR("unable to set IP address for AP interface");
    }

    if (!net_if_ipv4_set_netmask_by_addr(ap_iface, &addr, &netmaskAddr)) {
        LOG_ERR("Unable to set netmask for AP interface: %s",
                CONFIG_WIFI_SAMPLE_AP_NETMASK);
    }

    addr.s4_addr[3] += 10; /* Starting IPv4 address for DHCPv4 address pool. */

    if (net_dhcpv4_server_start(ap_iface, &addr) != 0) {
        LOG_ERR("DHCP server is not started for desired IP");
        return;
    }

    LOG_INF("DHCPv4 server started...\n");
}

static void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
                               struct net_if *iface) {
    LOG_INF("event");
    switch (mgmt_event) {
        case NET_EVENT_WIFI_AP_ENABLE_RESULT: {
            LOG_INF("AP Mode is enabled. Waiting for station to connect");
            enable_dhcpv4_server(ap_iface);
            // set_ap_static_ip(ap_iface);
            break;
        }
        case NET_EVENT_WIFI_AP_DISABLE_RESULT: {
            LOG_INF("AP Mode is disabled.");
            break;
        }
        case NET_EVENT_WIFI_AP_STA_CONNECTED: {
            struct wifi_ap_sta_info *sta_info = (struct wifi_ap_sta_info *)cb->info;

            LOG_INF("station: " MACSTR " joined ", sta_info->mac[0], sta_info->mac[1],
                    sta_info->mac[2], sta_info->mac[3], sta_info->mac[4], sta_info->mac[5]);
            net_config_init_app(NULL, "Initializing network");
            http_server_start();
            // socket_http();
            break;
        }
        case NET_EVENT_WIFI_AP_STA_DISCONNECTED: {
            struct wifi_ap_sta_info *sta_info = (struct wifi_ap_sta_info *)cb->info;

            LOG_INF("station: " MACSTR " leave ", sta_info->mac[0], sta_info->mac[1],
                    sta_info->mac[2], sta_info->mac[3], sta_info->mac[4], sta_info->mac[5]);
            break;
        }
        default:
            break;
    }
}

static int enable_ap_mode(struct net_if *ap_iface) {
    if (!ap_iface) {
        LOG_INF("AP: is not initialized");
        return -EIO;
    }

    LOG_INF("Turning on AP Mode");
    ap_config.ssid = (const uint8_t *)CONFIG_WIFI_SAMPLE_AP_SSID;
    ap_config.ssid_length = sizeof(CONFIG_WIFI_SAMPLE_AP_SSID) - 1;
    ap_config.psk = (const uint8_t *)CONFIG_WIFI_SAMPLE_AP_PSK;
    ap_config.psk_length = sizeof(CONFIG_WIFI_SAMPLE_AP_PSK) - 1;
    ap_config.channel = WIFI_CHANNEL_ANY;
    ap_config.band = WIFI_FREQ_BAND_2_4_GHZ;

    if (ap_config.psk_length == 0) {
        ap_config.security = WIFI_SECURITY_TYPE_NONE;
    } else {
        ap_config.security = WIFI_SECURITY_TYPE_PSK;
    }

    int ret = net_mgmt(NET_REQUEST_WIFI_AP_ENABLE, ap_iface, &ap_config,
                       sizeof(struct wifi_connect_req_params));
    if (ret) {
        LOG_ERR("NET_REQUEST_WIFI_AP_ENABLE failed, err: %d", ret);
    }

    return ret;
}

int main() {
    net_mgmt_init_event_callback(&cb, wifi_event_handler, NET_EVENT_WIFI_MASK);
    net_mgmt_add_event_callback(&cb);

    ap_iface = net_if_get_wifi_sap();

    enable_ap_mode(ap_iface);
    return 0;
}