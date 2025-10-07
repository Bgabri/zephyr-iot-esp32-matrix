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

#include "net/WiFiAP.hpp"
#include "net/wifi.hpp"
#include "zephyr/device.h"
#include "zephyr/sys/util.h"

LOG_MODULE_REGISTER(main);

static const char response_404[] = "Oops, page not found!\n";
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

    ret = net_if_get_name(WiFi::interface, ifreq.ifr_name, sizeof(ifreq.ifr_name));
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

static uint16_t http_service_port = 80;
HTTP_SERVICE_DEFINE(my_service, NULL, &http_service_port, 3, 10, NULL, NULL, &my_service_config);
HTTP_RESOURCE_DEFINE(my_resource, my_service, "/", &resource_detail);

int main() {
    WiFiAP ap;
    ap.enable();

    net_config_init_app(NULL, "Initializing network");
    http_server_start();
    return 0;
}