#include "DisplayService.hpp"

#include <stdio.h>
#include <zephyr/data/json.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"
#include "MatrixDisplay.hpp"
#include "errors.h"

LOG_MODULE_REGISTER(display_service);
using namespace DisplayService;

char json_str[2048] = {0};
uint8_t data[2048] = {0};
size_t data_len = 0;

typedef struct {
    int32_t w;
    int32_t h;
    bool blank;
    int32_t brightness;

    uint32_t buffer[MAX_MATRIX_DISPLAY_BUFFER_SIZE];
    size_t buffer_len;
} display_info_json;

struct json_obj_descr display_info_descr[] = {
    JSON_OBJ_DESCR_PRIM(display_info_json, w, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_PRIM(display_info_json, h, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_PRIM(display_info_json, blank, JSON_TOK_TRUE),
    JSON_OBJ_DESCR_PRIM(display_info_json, brightness, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_ARRAY(display_info_json, buffer, MAX_MATRIX_DISPLAY_BUFFER_SIZE, buffer_len, JSON_TOK_UINT),
};

DYNAMIC_HTTP_HANDLER(display, "/display", BIT(HTTP_GET) | BIT(HTTP_PUT)) {
    memcpy(data + data_len, request_ctx->data, request_ctx->data_len);
    data_len += request_ctx->data_len;
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    data_len = 0;

    display_info_json info = {};
    err ret;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    if (client->method == HTTP_GET) goto http_get;
    if (client->method == HTTP_PUT) goto http_put;

http_get:
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_size(info.w, info.h));
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_buffer(info.buffer));
    HTTP_SERVICE_HANDLE_ERROR(displayView->isBlanked(info.blank));
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_brightness(info.brightness));
    info.buffer_len = info.w * info.h;

    ret = json_obj_encode_buf(display_info_descr, ARRAY_SIZE(display_info_descr), &info, json_str, sizeof(json_str));
    HTTP_SERVICE_HANDLE_ERROR(ret);

    response_ctx->body = (const uint8_t*)json_str;
    response_ctx->body_len = strlen(json_str);

    return 0;
http_put:

    int64_t mask = json_obj_parse((char*)data, strlen((char*)data), display_info_descr, ARRAY_SIZE(display_info_descr), &info);
    HTTP_SERVICE_HANDLE_ERROR(mask);

    if ((mask & BIT(2))) {
        HTTP_SERVICE_HANDLE_ERROR(displayView->toggleBlank(info.blank));
    }
    if ((mask & BIT(3))) {
        HTTP_SERVICE_HANDLE_ERROR(displayView->set_brightness(info.brightness));
    }
    if ((mask & BIT(4)) && info.buffer_len > 0) {
        HTTP_SERVICE_HANDLE_ERROR(displayView->set_buffer(info.buffer, info.buffer_len));
    }
    return 0;
}

typedef struct {
    int32_t x;
    int32_t y;
    pixel_24 c;
} pixel_info_json;

struct json_obj_descr pixel_24_descr[] = {
    JSON_OBJ_DESCR_PRIM(pixel_24, r, JSON_TOK_UINT),
    JSON_OBJ_DESCR_PRIM(pixel_24, g, JSON_TOK_UINT),
    JSON_OBJ_DESCR_PRIM(pixel_24, b, JSON_TOK_UINT),
};

struct json_obj_descr pixel_info_descr[] = {
    JSON_OBJ_DESCR_PRIM(pixel_info_json, x, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_PRIM(pixel_info_json, y, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_OBJECT(pixel_info_json, c, pixel_24_descr),
};

DYNAMIC_HTTP_HANDLER(display_pixel, "/display/pixel", BIT(HTTP_GET) | BIT(HTTP_PUT)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;

    pixel_24 pxl = {0};
    err ret;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    size_t len = 0;
    const char* x_str =
        get_query_param((char*)client->url_buffer, "x", &len);
    const char* y_str =
        get_query_param((char*)client->url_buffer, "y", &len);

    if (!x_str || !y_str) {
        http_server_handle_error(EINVAL, response_ctx);
        return 0;
    }

    int x = atoi(x_str);
    int y = atoi(y_str);

    if (client->method == HTTP_GET) goto http_get;
    if (client->method == HTTP_PUT) goto http_put;

http_get:

    HTTP_SERVICE_HANDLE_ERROR(displayView->get_pixel(x, y, pxl));

    ret = json_obj_encode_buf(pixel_24_descr, ARRAY_SIZE(pixel_24_descr), &pxl, json_str, sizeof(json_str));
    HTTP_SERVICE_HANDLE_ERROR(ret);

    response_ctx->body = (const uint8_t*)json_str;
    response_ctx->body_len = strlen(json_str);
    return 0;
http_put:
    int64_t mask = json_obj_parse((char*)request_ctx->data, request_ctx->data_len, pixel_24_descr, ARRAY_SIZE(pixel_24_descr), &pxl);
    HTTP_SERVICE_HANDLE_ERROR(mask);
    if (mask != 0x07) {
        http_server_handle_error(EINVAL, response_ctx);
        return 0;
    }
    HTTP_SERVICE_HANDLE_ERROR(displayView->set_pixel(x, y, pxl));
    return 0;
}

DYNAMIC_HTTP_HANDLER(display_blank, "/display/blank", BIT(HTTP_PUT)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    HTTP_SERVICE_HANDLE_ERROR(displayView->toggleBlank(true));
    return 0;
}

DYNAMIC_HTTP_HANDLER(display_unblank, "/display/unblank", BIT(HTTP_PUT)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    HTTP_SERVICE_HANDLE_ERROR(displayView->toggleBlank(false));
    return 0;
}

DYNAMIC_HTTP_HANDLER(display_reset, "/display/reset", BIT(HTTP_PUT)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    HTTP_SERVICE_HANDLE_ERROR(displayView->reset());
    return 0;
}

namespace DisplayService {
DisplayView* displayView;

void init(DisplayView* view) {
    displayView = view;
}
void start() {}
void stop() {}
}  // namespace DisplayService