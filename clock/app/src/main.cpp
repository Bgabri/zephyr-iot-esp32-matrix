#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "Assets.hpp"
#include "MatrixDisplay.hpp"
#include "nvs.hpp"
#include "qmi.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main);

int aa(const struct device* dev) {
    struct sensor_value val;
    int rc;

    /* fetch sensor samples */
    rc = sensor_sample_fetch(dev);
    if (rc) {
        printk("Failed to fetch sample (%d)\n", rc);
        return rc;
    }

    rc = sensor_channel_get(dev, SENSOR_CHAN_ALL, &val);
    if (rc) {
        printk("Failed to get data (%d)\n", rc);
        return rc;
    }
    float temp_c = sensor_value_to_double(&val);
    return temp_c;
}

int main() {
    NVS nvs;

    int counter;
    int s = nvs.read(1, &counter, sizeof(counter));
    if (s < 0) counter = 0;
    counter++;
    nvs.write(1, &counter, sizeof(counter));
    LOG_INF("Counter: %d", counter);

    float gx = 0, gy = 0, gz = 0;

    qmi_task();

    // if (!qmi_init()) {
    //     LOG_ERR("QMI init failed");
    //     return 0;
    // }

    // while (1) {
    //     if (!read_gyro_xyz(gx, gy, gz)) {
    //         LOG_ERR("Failed to read gyro");
    //         return -1;
    //     }
    //     LOG_INF("Gyro X: %f, Y: %f, Z: %f", (double)gx, (double)gy, (double)gz);
    //     k_msleep(200);
    // }
    // // LOG_ERR("Failed to read gyro");

    k_sleep(K_FOREVER);
    return 0;
}
