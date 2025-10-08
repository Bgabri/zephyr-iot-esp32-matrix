#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"

LOG_MODULE_REGISTER(sensor_service);

int temperature_handler(struct http_client_ctx *client, enum http_data_status status,
                        const struct http_request_ctx *request_ctx,
                        struct http_response_ctx *response_ctx, void *user_data) {
    if (status == HTTP_SERVER_DATA_FINAL) {
        float temperature = 23.5;  // Placeholder for actual sensor reading
        char temp_str[32] = "{\"t\":23.5}";

        response_ctx->status = HTTP_200_OK;
        response_ctx->body = (const uint8_t *)temp_str;
        response_ctx->body_len = strlen(temp_str);
        response_ctx->final_chunk = true;

        HttpService::headers[0] = "Content-Type";
        HttpService::headers[1] = "application/json";
        response_ctx->headers = (http_header *)HttpService::headers;
        response_ctx->header_count = 1;
    }
    return 0;
}
DYNAMIC_HTTP_RESOURCE(temperature, "/temperature", BIT(HTTP_GET));
