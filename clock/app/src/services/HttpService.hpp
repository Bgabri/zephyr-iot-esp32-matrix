#ifndef HTTP_SERVICE_HPP
#define HTTP_SERVICE_HPP

#define DYNAMIC_HTTP_RESOURCE(resource_name, endpoint, http_methods) \
    struct http_resource_detail_dynamic resource_name##_detail = {   \
        .common = {                                                  \
            .bitmask_of_supported_http_methods = http_methods,       \
            .type = HTTP_RESOURCE_TYPE_DYNAMIC,                      \
        },                                                           \
        .cb = resource_name##_handler,                               \
        .user_data = NULL,                                           \
    };                                                               \
    HTTP_RESOURCE_DEFINE(resource_name, http_service, endpoint, &resource_name##_detail);

namespace HttpService {
extern char *headers[16];
void start();
};

#endif