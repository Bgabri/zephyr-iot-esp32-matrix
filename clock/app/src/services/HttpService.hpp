#ifndef HTTP_SERVICE_HPP
#define HTTP_SERVICE_HPP
#include "MatrixDisplay.hpp"

#define MAX_HTTP_RESPONSE_HEADERS_LEN 8

#define DYNAMIC_HTTP_RESOURCE(resource_name, endpoint, http_methods)                                                                                                                                \
    int resource_name##_handler(struct http_client_ctx *client, enum http_data_status status, const struct http_request_ctx *request_ctx, struct http_response_ctx *response_ctx, void *user_data); \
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
    int resource_name##_handler(struct http_client_ctx *client, enum http_data_status status, const struct http_request_ctx *request_ctx, struct http_response_ctx *response_ctx, void *user_data)

#define SET_HTTP_HEADER(ctx, i, key, value)             \
    HttpService::headers[i * 2] = (char *)key;          \
    HttpService::headers[i * 2 + 1] = (char *)value;    \
    ctx->headers = (http_header *)HttpService::headers; \
    ctx->header_count = i * 2 + 1;

namespace HttpService {
extern char *headers[16];
void start(MatrixDisplay *display);
void stop();
};  // namespace HttpService

#endif  // HTTP_SERVICE_HPP
