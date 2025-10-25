#include "HttpService.hpp"

#include <zephyr/logging/log.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/socket.h>

#include "DisplayService.hpp"
#include "SensorService.hpp"
#include "WiFiAP.hpp"

LOG_MODULE_REGISTER(http_service);

const uint8_t response_404[] = {
#include "404.html.gz.inc"
};

const uint8_t main_page[] = {
#include "index.html.gz.inc"
};

struct http_resource_detail_static index_resource_detail = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .content_encoding = "gzip",
    },
    .static_data = (const uint8_t*)main_page,
    .static_data_len = sizeof(main_page) - 1,
};

HTTP_RESOURCE_DEFINE(index_resource, http_service, "/", &index_resource_detail);

int default_handler(struct http_client_ctx* client, enum http_data_status status,
                    const struct http_request_ctx* request_ctx,
                    struct http_response_ctx* response_ctx, void* user_data) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;

    response_ctx->status = HTTP_404_NOT_FOUND;
    response_ctx->body = response_404;
    response_ctx->body_len = sizeof(response_404);
    response_ctx->final_chunk = true;

    SET_HTTP_HEADER(response_ctx, 0, "Content-Encoding", "gzip");
    return 0;
}

struct http_resource_detail_dynamic default_resource = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),  // all methods
        .type = HTTP_RESOURCE_TYPE_DYNAMIC,
    },
    .cb = default_handler,
};

int socket_create(const struct http_service_desc* svc, int af, int proto) {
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
HTTP_SERVICE_DEFINE(http_service, NULL, &http_service_port, 3, 10, NULL, (http_resource_detail*)&default_resource, &http_service_config);

namespace HttpService {
char* headers[16] = {};
void start(MatrixDisplay* display) {
    DisplayService::start(display);
    SensorService::start();
    http_server_start();
}

void stop() {
    http_server_stop();
}

};  // namespace HttpService
