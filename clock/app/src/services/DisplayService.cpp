#include "DisplayService.hpp"

#include <zephyr/data/json.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"
#include "MatrixDisplay.hpp"
#include "error.h"

LOG_MODULE_REGISTER(matrix_service);
using namespace DisplayService;

char json_str[2048] = {0};

typedef struct {
    uint32_t w;
    uint32_t h;
    bool off;
    uint32_t buffer[MAX_MATRIX_DISPLAY_BUFFER_SIZE];
    size_t buffer_len;
} display_info_json;

struct json_obj_descr display_info_descr[] = {
    JSON_OBJ_DESCR_PRIM(display_info_json, w, JSON_TOK_UINT),
    JSON_OBJ_DESCR_PRIM(display_info_json, h, JSON_TOK_UINT),
    JSON_OBJ_DESCR_PRIM(display_info_json, off, JSON_TOK_TRUE),
    JSON_OBJ_DESCR_ARRAY(display_info_json, buffer, MAX_MATRIX_DISPLAY_BUFFER_SIZE, buffer_len, JSON_TOK_UINT)};

DYNAMIC_HTTP_HANDLER(display, "/display", BIT(HTTP_GET)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;
    // LOG_INF("Display w: %d h: %d", display->width, display->height);
    display_info_json info = {};

    HTTP_SERVICE_HANDLE_ERROR(displayView->get_size(info.w, info.h));
    HTTP_SERVICE_HANDLE_ERROR(displayView->get_buffer(info.buffer));
    HTTP_SERVICE_HANDLE_ERROR(displayView->isOff(info.off));
    info.buffer_len = info.w * info.h;

    int ret = json_obj_encode_buf(display_info_descr, ARRAY_SIZE(display_info_descr), &info, json_str, sizeof(json_str));
    HTTP_SERVICE_HANDLE_ERROR(ret);

    response_ctx->body = (const uint8_t*)json_str;
    response_ctx->body_len = strlen(json_str);

    return 0;
}

namespace DisplayService {
DisplayView* displayView;

void start(DisplayView* view) {
    displayView = view;
}
}  // namespace DisplayService