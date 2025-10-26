#include "SensorView.hpp"

#include "error.h"


// Null<float> die_temp(const struct device* sensor) {
//     struct sensor_value value;
//     if (sensor_sample_fetch(sensor) < 0) {
//         LOG_ERR("Failed to fetch sample from temperature sensor");
//         return {};
//     }
//     if (sensor_channel_get(sensor, SENSOR_CHAN_DIE_TEMP, &value) < 0) {
//         LOG_ERR("Failed to get temperature value");
//         return {};
//     }
//     float temp_c = sensor_value_to_double(&value);
//     return temp_c;
// }

err SensorView::get_cpu_temp(float& temp) {
    return ESUCCESS;
}