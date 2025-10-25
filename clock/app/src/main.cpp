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

void qmi_task() {
    QMI8658 qmi;

    qmi.config_accel(ACC_RANGE_2G, ACC_ODR_1000Hz, LPF_MODE_0);
    qmi.config_gyro(GYR_RANGE_256DPS, GYR_ODR_896_8Hz, LPF_MODE_3);

    // qmi.config_ae(AE_ODR_4HZ, true);


    float ax, ay, az = -2;
    float gx, gy, gz = -2;

    float qw, qx, qy, qz = -2;
    float vx, vy, vz = -2;
    while (1) {
        if (qmi.read_acc(ax, ay, az)) {
            LOG_INF("Accel: X=%.3f g, Y=%.3f g, Z=%.3f g", ax, ay, az);
        }

        if (qmi.read_gyro(gx, gy, gz)) {
            LOG_INF("Gyro: X=%.3f dps, Y=%.3f dps, Z=%.3f dps", gx, gy, gz);
        }
        // if (qmi.read_quaternion(qw, qx, qy, qz)) {
        //     LOG_INF("Quaternion: qw=%.3f, qx=%.3f, qy=%.3f, qz=%.3f", qw, qx, qy, qz);
        // }
        // if (qmi.read_velocity(vx, vy, vz)) {
        //     LOG_INF("Velocity: vx=%.3f m/s, vy=%.3f m/s, vz=%.3f m/s", vx, vy, vz);
        // }

        
        float temp;
        if (qmi.read_temp(temp)) {
            LOG_INF("Temperature: %.2f °C", temp);
        }
        k_msleep(100);
    }
}

int main() {
    NVS nvs;

    int counter;
    int s = nvs.read(1, &counter, sizeof(counter));
    if (s < 0) counter = 0;
    counter++;
    nvs.write(1, &counter, sizeof(counter));
    LOG_INF("Counter: %d", counter);

    qmi_task();

    k_sleep(K_FOREVER);
    return 0;
}
