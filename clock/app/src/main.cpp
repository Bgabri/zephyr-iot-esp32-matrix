#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "DisplayView.hpp"
#include "HttpService.hpp"
#include "MatrixDisplay.hpp"
#include "WiFiAP.hpp"
#include "nvs.hpp"
#include "qmi.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main);

int main() {
    NVS nvs;
    int counter;
    int s = nvs.read(1, &counter, sizeof(counter));
    if (s < 0) counter = 0;
    counter++;
    nvs.write(1, &counter, sizeof(counter));
    LOG_INF("Counter: %d", counter);

    WiFiAP ap("free phone explosion service", "good job");
    ap.enable();

    // DisplayView* display = DisplayView::getInstance();
    // HttpService::start(display);
    DisplayView display;
    HttpService::start(&display);
    while (1) k_sleep(K_FOREVER);
    return 0;
}
