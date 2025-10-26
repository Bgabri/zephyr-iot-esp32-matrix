#include "DisplayService.hpp"

#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

#include "HttpService.hpp"
#include "MatrixDisplay.hpp"

LOG_MODULE_REGISTER(matrix_service);
using namespace DisplayService;

DYNAMIC_HTTP_HANDLER(display, "/display", BIT(HTTP_GET)) {
    if (status != HTTP_SERVER_DATA_FINAL) return 0;
    response_ctx->status = HTTP_200_OK;
    response_ctx->final_chunk = true;

    // displayView
    // DisplayService::display->brightness();
    // LOG_INF("Display w: %d h: %d", display->width, display->height);
    return 0;
}

namespace DisplayService {
DisplayView* displayView;

void start(DisplayView* view) {
    displayView = view;
}
}  // namespace DisplayService