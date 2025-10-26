#include "DisplayService.hpp"

#include <zephyr/data/json.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"
#include "MatrixDisplay.hpp"
#include "error.h"

LOG_MODULE_REGISTER(display_service);
using namespace DisplayService;

char json_str[2048] = {0};
uint8_t data[2048] = {0};
size_t data_len = 0;

typedef struct {
    int32_t w;
    int32_t h;
    bool off;
    uint32_t buffer[MAX_MATRIX_DISPLAY_BUFFER_SIZE];
    size_t buffer_len;
} display_info_json;

struct json_obj_descr display_info_descr[] = {
    JSON_OBJ_DESCR_PRIM(display_info_json, w, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_PRIM(display_info_json, h, JSON_TOK_NUMBER),
    JSON_OBJ_DESCR_PRIM(display_info_json, off, JSON_TOK_TRUE),
    JSON_OBJ_DESCR_ARRAY(display_info_json, buffer, MAX_MATRIX_DISPLAY_BUFFER_SIZE, buffer_len, JSON_TOK_UINT)};

DYNAMIC_HTTP_HANDLER(display, "/display", BIT(HTTP_GET) | BIT(HTTP_PUT)) {
    memcpy(data + data_len, request_ctx->data, request_ctx->data_len);
    data_len += request_ctx->data_len;
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    data_len = 0;

    display_info_json info = {-1, -1, (bool)-1};
    err ret;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    if (client->method == HTTP_GET) goto display_http_get;
    if (client->method == HTTP_PUT) goto display_http_put;

display_http_get:
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_size(info.w, info.h));
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_buffer(info.buffer));
    HTTP_SERVICE_HANDLE_ERROR(displayView->isOff(info.off));
    info.buffer_len = info.w * info.h;

    ret = json_obj_encode_buf(display_info_descr, ARRAY_SIZE(display_info_descr), &info, json_str, sizeof(json_str));
    HTTP_SERVICE_HANDLE_ERROR(ret);

    response_ctx->body = (const uint8_t*)json_str;
    response_ctx->body_len = strlen(json_str);

    return 0;
display_http_put:

    ret = json_obj_parse((char*)data, strlen((char*)data), display_info_descr, ARRAY_SIZE(display_info_descr), &info);
    HTTP_SERVICE_HANDLE_ERROR(ret);

    HTTP_SERVICE_HANDLE_ERROR(displayView->toggleOff(info.off));
    HTTP_SERVICE_HANDLE_ERROR(displayView->set_buffer(info.buffer, info.buffer_len));

    return 0;
}

namespace DisplayService {
DisplayView* displayView;

void start(DisplayView* view) {
    displayView = view;
}
}  // namespace DisplayService