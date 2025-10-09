#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"

LOG_MODULE_REGISTER(sensor_service);

char json_str[32] = "{\"t\":23.5}";

int temperature_handler(struct http_client_ctx *client, enum http_data_status status,
                        const struct http_request_ctx *request_ctx,
                        struct http_response_ctx *response_ctx, void *user_data) {
    if (status == HTTP_SERVER_DATA_FINAL) return 0;

    response_ctx->status = HTTP_200_OK;
    response_ctx->body = (const uint8_t *)json_str;
    response_ctx->body_len = strlen(json_str);
    response_ctx->final_chunk = true;

    SET_HTTP_HEADER(response_ctx, 0, "Content-Type", "application/json");
    return 0;
}
DYNAMIC_HTTP_RESOURCE(temperature, "/temperature", BIT(HTTP_GET));
