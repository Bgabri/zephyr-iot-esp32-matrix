#include "MatrixService.hpp"

#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "net/wifi.hpp"

LOG_MODULE_REGISTER(matrix_service);

const char response_404[] = {
#include "404.html.gz.inc"
};
const char main_page[] = "Hello, world!\n";
int default_handler(struct http_client_ctx *client, enum http_data_status status,
                    const struct http_request_ctx *request_ctx,
                    struct http_response_ctx *response_ctx, void *user_data) {
    if (status == HTTP_SERVER_DATA_FINAL) {
        response_ctx->status = HTTP_404_NOT_FOUND;
        response_ctx->body = (const uint8_t *)response_404;
        response_ctx->body_len = sizeof(response_404) - 1;
        response_ctx->final_chunk = true;
    }
    return 0;
}

int test_handler(struct http_client_ctx *client, enum http_data_status status,
                 const struct http_request_ctx *request_ctx,
                 struct http_response_ctx *response_ctx, void *user_data) {
    LOG_HEXDUMP_INF(request_ctx->data, request_ctx->data_len, "http request data");

    for (size_t i = 0; i < request_ctx->header_count; i++) {
        struct http_header header = request_ctx->headers[i];
        printk("http request header: %u %s %s\n", i, header.name, header.value);
    }

    for (size_t i = 0; i < response_ctx->header_count; i++) {
        struct http_header header = response_ctx->headers[i];
        printk("http response header: %u %s %s\n", i, header.name, header.value);
    }

    if (status == HTTP_SERVER_DATA_FINAL) {
        response_ctx->status = HTTP_200_OK;
        response_ctx->body = (const uint8_t *)main_page;
        response_ctx->body_len = sizeof(main_page) - 1;
        response_ctx->final_chunk = true;
    }
    return 0;
}

struct http_resource_detail_dynamic test_resource = {
    .common = {
        .bitmask_of_supported_http_methods = -1U,
        .type = HTTP_RESOURCE_TYPE_DYNAMIC,
    },
    .cb = test_handler,
    .user_data = NULL,
};

struct http_resource_detail_static static_resource = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .type = HTTP_RESOURCE_TYPE_STATIC,
        .content_encoding = "gzip",
    },
    .static_data = response_404,
    .static_data_len = sizeof(response_404),

};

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

struct http_service_config matrix_service_config = {
    .socket_create = socket_create,
};

uint16_t http_service_port = 80;
HTTP_SERVICE_DEFINE(matrix_service, NULL, &http_service_port, 3, 10, NULL, (http_resource_detail *)&default_resource, &matrix_service_config);

HTTP_RESOURCE_DEFINE(test_resource_, matrix_service, "/", &test_resource);
HTTP_RESOURCE_DEFINE(static_resource_, matrix_service, "/static", &static_resource);

namespace MatrixService {

void start() {
    http_server_start();
}
};  // namespace MatrixService
