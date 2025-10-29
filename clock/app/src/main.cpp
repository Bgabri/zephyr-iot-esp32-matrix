#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "DisplayView.hpp"
#include "SensorView.hpp"
#include "HttpService.hpp"
#include "MatrixDisplay.hpp"
#include "WiFiAP.hpp"
#include "nvs.hpp"
#include "qmi.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main);

DisplayView displayView;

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

    HttpService::init(&displayView);
    k_sleep(K_FOREVER);
    return 0;
}

void temp_monitor() {
    const struct device* tempSensor = DEVICE_DT_GET(DT_ALIAS(die_temp0));

    if (!device_is_ready(tempSensor)) {
        LOG_ERR("Temperature sensor device is not ready");
        return;
    }

    bool overheating = false;
    while (1) {
        k_msleep(500);
        Null<float> temp = die_temp(tempSensor);
        if (!temp) {
            LOG_ERR("Die Temp unavailable");
            continue;
        }

        if (overheating && temp.get() < 60) {
            overheating = false;
            displayView.toggleBlank(false);
        } else if (!overheating && temp.get() >= 75) {
            overheating = true;
            displayView.toggleBlank(true);
        }
    }
}

K_THREAD_DEFINE(temp_thread, 1024, temp_monitor,
                nullptr, nullptr, nullptr,
                7, 0, 0);