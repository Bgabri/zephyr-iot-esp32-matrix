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
const uint8_t style_css[] = {
#include "style.css.gz.inc"
};
const uint8_t script_js[] = {
#include "script.js.gz.inc"
};

struct http_resource_detail_static index_resource_detail = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .content_encoding = "gzip",
    },
    .static_data = (const uint8_t*)main_page,
    .static_data_len = sizeof(main_page),
};

HTTP_RESOURCE_DEFINE(index_resource, http_service, "/", &index_resource_detail);

struct http_resource_detail_static style_resource_detail = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .content_encoding = "gzip",
        .content_type = "text/css",
    },
    .static_data = (const uint8_t*)style_css,
    .static_data_len = sizeof(style_css),
};
HTTP_RESOURCE_DEFINE(style_resource, http_service, "/style.css", &style_resource_detail);

struct http_resource_detail_static script_resource_detail = {
    .common = {
        .bitmask_of_supported_http_methods = BIT(HTTP_GET),
        .content_encoding = "gzip",
        .content_type = "text/js",
    },
    .static_data = (const uint8_t*)script_js,
    .static_data_len = sizeof(script_js),
};
HTTP_RESOURCE_DEFINE(script_resource, http_service, "/script.js", &script_resource_detail);

int default_handler(struct http_client_ctx* client, enum http_data_status status,
                    const struct http_request_ctx* request_ctx,
                    struct http_response_ctx* response_ctx, void* user_data) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;

    response_ctx->status = HTTP_404_NOT_FOUND;
    response_ctx->body = response_404;
    response_ctx->body_len = sizeof(response_404);
    response_ctx->final_chunk = true;

    SET_HTTP_GZIP_HEADER(response_ctx);
    return 0;
}

struct http_resource_detail_dynamic default_resource = {
    .common = {
        .bitmask_of_supported_http_methods = -1U,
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
void init(DisplayView* display) {
    DisplayService::init(display);
    SensorService::init();
    start();
}

void start() {
    DisplayService::start();
    SensorService::start();

    http_server_start();
}

void stop() {
    http_server_stop();
}
};  // namespace HttpService

static char err_str[2048];
void http_server_handle_error(err e, http_response_ctx* response_ctx) {
    snprintk(err_str, 2048, "(%d), %s", e, get_error_msg(e));
    response_ctx->body = (uint8_t*)err_str;
    response_ctx->body_len = strlen((char*)response_ctx->body);

    if (e < 0) e = -e;
    switch (e) {
        case ENODEV:
        case ENXIO:
            response_ctx->status = HTTP_503_SERVICE_UNAVAILABLE;
            break;
        case EINVAL:
            response_ctx->status = HTTP_400_BAD_REQUEST;
            break;
        default:
            response_ctx->status = HTTP_500_INTERNAL_SERVER_ERROR;
    }
}

const char* data_status_str(enum http_data_status status) {
    switch (status) {
        case HTTP_SERVER_DATA_ABORTED:
            return "ABORTED";
        case HTTP_SERVER_DATA_MORE:
            return "MORE";
        case HTTP_SERVER_DATA_FINAL:
            return "FINAL";
    }
    return "UNKNOWN";
}

DYNAMIC_HTTP_HANDLER(test, "/test", -1U) {
    LOG_INF("/test client ctx: ");
    printk("\tMethod: (%d) %s\n", client->method, http_method_str(client->method));
    printk("\tURL: %s\n", client->url_buffer);
    if (client->content_len > 0) {
        printk("\tContent-Type: %s\n", client->content_type);
    }

    LOG_INF("/test request ctx: ");
    printk("\tStatus: (%d) %s\n", status, data_status_str(status));
    if (request_ctx->data_len > 0) {
        printk("\tData: %s\n", request_ctx->data);
    }
    if (request_ctx->header_count > 0) {
        printk("\tHeaders:\n");
    }
    for (size_t i = 0; i < request_ctx->header_count; i++) {
        printk("\t\t%s: %s\n", request_ctx->headers[i].name, request_ctx->headers[i].value);
    }

    if (status != HTTP_SERVER_DATA_FINAL) return 0;

    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    return 0;
}
