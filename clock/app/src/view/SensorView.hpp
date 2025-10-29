#ifndef SENSOR_VIEW_HPP
#define SENSOR_VIEW_HPP

#include "errors.h"
#include "utils.hpp"

Null<float> die_temp(const struct device* sensor);

class SensorView {
   private:
    const struct device* cpuTempSensor;

   public:
    SensorView();

    err get_cpu_temp(float& temp);
    //    static ret get_accel()
};

#endif  // SENSOR_VIEW_HPP
