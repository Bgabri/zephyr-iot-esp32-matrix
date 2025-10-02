#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "wifi/wifi.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

int main() {
    LOG_INF("Hello World! %s", CONFIG_BOARD);
    if (wifi_init() == NULL) {
        LOG_ERR("Failed to initialize WiFi");
        return -1;
    }

    wifi_scan();

    k_sleep(K_FOREVER);
    return 0;
}
