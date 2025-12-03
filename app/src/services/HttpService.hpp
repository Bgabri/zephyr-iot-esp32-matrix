#ifndef HTTP_SERVICE_HPP
#define HTTP_SERVICE_HPP
#include <zephyr/net/http/service.h>

#include "DisplayView.hpp"

#define MAX_HTTP_RESPONSE_HEADERS_LEN 8

#define DYNAMIC_HTTP_RESOURCE(resource_name, endpoint, http_methods)                                                                                                                                \
    int resource_name##_handler(struct http_client_ctx* client, enum http_data_status status, const struct http_request_ctx* request_ctx, struct http_response_ctx* response_ctx, void* user_data); \
    struct http_resource_detail_dynamic resource_name##_detail = {                                                                                                                                  \
        .common = {                                                                                                                                                                                 \
            .bitmask_of_supported_http_methods = http_methods,                                                                                                                                      \
            .type = HTTP_RESOURCE_TYPE_DYNAMIC,                                                                                                                                                     \
        },                                                                                                                                                                                          \
        .cb = resource_name##_handler,                                                                                                                                                              \
        .user_data = NULL,                                                                                                                                                                          \
    };                                                                                                                                                                                              \
    HTTP_RESOURCE_DEFINE(resource_name##_resource, http_service, endpoint, &resource_name##_detail);

#define DYNAMIC_HTTP_HANDLER(resource_name, endpoint, http_methods) \
    DYNAMIC_HTTP_RESOURCE(resource_name, endpoint, http_methods)    \
    int resource_name##_handler(struct http_client_ctx* client, enum http_data_status status, const struct http_request_ctx* request_ctx, struct http_response_ctx* response_ctx, void* user_data)

#define SET_HTTP_HEADER(ctx, key, value)                            \
    HttpService::headers[ctx->header_count * 2] = (char*)key;       \
    HttpService::headers[ctx->header_count * 2 + 1] = (char*)value; \
    ctx->headers = (http_header*)HttpService::headers;              \
    ctx->header_count++;

#define SET_HTTP_JSON_HEADER(ctx) \
    SET_HTTP_HEADER(ctx, "Content-Type", "application/json")

#define SET_HTTP_GZIP_HEADER(ctx) \
    SET_HTTP_HEADER(ctx, "Content-Encoding", "gzip")

namespace HttpService {
extern char* headers[16];
void init(DisplayView* display);
void start();
void stop();
};  // namespace HttpService

#define HTTP_SERVICE_HANDLE_ERROR(ret)               \
    if (ret < 0) {                                   \
        http_server_handle_error(ret, response_ctx); \
        return 0;                                    \
    }

void http_server_handle_error(err e, http_response_ctx* response_ctx);

#endif  // HTTP_SERVICE_HPP
