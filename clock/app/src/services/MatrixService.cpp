#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"

LOG_MODULE_REGISTER(matrix_service);


const char main_page[] = {
#include "index.html.gz.inc"
};

int test_handler(struct http_client_ctx *client, enum http_data_status status,
                 const struct http_request_ctx *request_ctx,
                 struct http_response_ctx *response_ctx, void *user_data) {
    LOG_HEXDUMP_INF(request_ctx->data, request_ctx->data_len, "http request data");

    for (size_t i = 0; i < request_ctx->header_count; i++) {
        struct http_header header = request_ctx->headers[i];
        printk("http request header: %u %s %s\n", i, header.name, header.value);
    }
    if (status == HTTP_SERVER_DATA_FINAL) {
        HttpService::headers[0] = "Content-Encoding";
        HttpService::headers[1] = "gzip";
        response_ctx->headers = (http_header *) HttpService::headers;
        response_ctx->header_count = 1;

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
        .content_encoding = "gzip",
    },
    .cb = test_handler,
    .user_data = NULL,
};
HTTP_RESOURCE_DEFINE(test_resource_, http_service, "/", &test_resource);
