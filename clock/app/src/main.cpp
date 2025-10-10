#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "error.h"
#include "net/WiFiAP.hpp"
#include "nvs.hpp"
#include "services/HttpService.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main);

MatrixDisplay display;

int main() {
    NVS nvs;

    int counter;
    int s = nvs.read(1, &counter, sizeof(counter));
    if (s < 0) {
        counter = 0;
    }
    counter++;
    nvs.write(1, &counter, sizeof(counter));
    LOG_INF("Counter: %d", counter);

    WiFiAP ap("free phone explosion service", "good job", 1);
    err ret = ap.enable();
    if (ret != ESUCCESS) {
        LOG_ERR("Failed to enable WiFi AP: (%d) (%s)", ret, get_error_msg(ret));
        return -1;
    }

    HttpService::start(&display);
    print_current_thread_info();

    k_sleep(K_FOREVER);
    return 0;
}
