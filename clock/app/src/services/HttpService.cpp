#include "HttpService.hpp"

#include <zephyr/logging/log.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/socket.h>

#include "WiFiAP.hpp"

LOG_MODULE_REGISTER(http_service);

const char response_404[] = {
#include "404.html.gz.inc"
};
int default_handler(struct http_client_ctx *client, enum http_data_status status,
                    const struct http_request_ctx *request_ctx,
                    struct http_response_ctx *response_ctx, void *user_data) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;

    response_ctx->status = HTTP_404_NOT_FOUND;
    response_ctx->body = (const uint8_t *)response_404;
    response_ctx->body_len = sizeof(response_404) - 1;
    response_ctx->final_chunk = true;

    HttpService::headers[0] = "Content-Encoding";
    HttpService::headers[1] = "gzip";
    response_ctx->headers = (http_header *)HttpService::headers;
    response_ctx->header_count = 1;
    return 0;
}

struct http_resource_detail_dynamic default_resource = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .type = HTTP_RESOURCE_TYPE_DYNAMIC,
        .content_encoding = "gzip",
    },
    .cb = default_handler,
    .user_data = NULL,
};

int socket_create(const struct http_service_desc *svc, int af, int proto) {
    LOG_DBG("Creating socket for af %d, proto %d", af, proto);
    int fd;
    int ret;

    fd = zsock_socket(af, SOCK_STREAM, proto);
    if (fd < 0) return fd;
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

struct http_service_config http_service_config = {
    .socket_create = socket_create,
};

uint16_t http_service_port = 80;
HTTP_SERVICE_DEFINE(http_service, NULL, &http_service_port, 3, 10, "NULL", (http_resource_detail *)&default_resource, &http_service_config);

namespace HttpService {
char *headers[16] = {};
void start() {
    http_server_start();
}
};  // namespace HttpService