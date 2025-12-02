#include "SensorView.hpp"

#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "errors.h"
#include "utils.hpp"
LOG_MODULE_REGISTER(sensor_view);

SensorView::SensorView() {
    cpuTempSensor = DEVICE_DT_GET(DT_ALIAS(die_temp0));
    if (!device_is_ready(cpuTempSensor)) {
        LOG_ERR("CPU Temperature sensor device is not ready");
        cpuTempSensor = nullptr;
    }
}

Null<float> die_temp(const struct device* sensor) {
    struct sensor_value value;
    if (sensor_sample_fetch(sensor) < 0) {
        LOG_ERR("Failed to fetch sample from temperature sensor");
        return {};
    }
    if (sensor_channel_get(sensor, SENSOR_CHAN_DIE_TEMP, &value) < 0) {
        LOG_ERR("Failed to get temperature value");
        return {};
    }
    float temp_c = sensor_value_to_double(&value);
    return temp_c;
}

err SensorView::get_cpu_temp(float& temp) {
    if (cpuTempSensor == nullptr) return ENODEV;
    Null<float> t = die_temp(cpuTempSensor);
    if (t.isEmpty()) return ENODATA;
    temp = t.get();
    return ESUCCESS;
}