#include <math.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "Assets.hpp"
#include "MatrixDisplay.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);
#define TWO_PI 6.283185307179586f

/**
 * @var hue Hue in radians [0, 2*PI)
 * @var s Saturation [0.0, 1.0]
 * @var v Value [0.0, 1.0]
 * @return pixel_24 RGB color
 */
static pixel_24 hsv_to_rgb(float hue, float sat, float val) {
    /* normalize inputs */
    hue = fmodf(hue, TWO_PI);
    if (hue < 0.0f) {
        hue += TWO_PI;
    }
    sat = sat < 0.0f ? 0.0f : (sat > 1.0f ? 1.0f : sat);
    val = val < 0.0f ? 0.0f : (val > 1.0f ? 1.0f : val);

    /* HSV -> RGB using chroma method */
    float c = val * sat;
    float h_prime = hue / (TWO_PI / 6.0f); /* in [0,6) */
    float x = c * (1.0f - fabsf(fmodf(h_prime, 2.0f) - 1.0f));

    float r1 = 0.0f, g1 = 0.0f, b1 = 0.0f;
    if (h_prime < 1.0f) {
        r1 = c;
        g1 = x;
        b1 = 0.0f;
    } else if (h_prime < 2.0f) {
        r1 = x;
        g1 = c;
        b1 = 0.0f;
    } else if (h_prime < 3.0f) {
        r1 = 0.0f;
        g1 = c;
        b1 = x;
    } else if (h_prime < 4.0f) {
        r1 = 0.0f;
        g1 = x;
        b1 = c;
    } else if (h_prime < 5.0f) {
        r1 = x;
        g1 = 0.0f;
        b1 = c;
    } else {
        r1 = c;
        g1 = 0.0f;
        b1 = x;
    }

    float m = val - c;
    uint8_t r = static_cast<uint8_t>(fmaxf(0.0f, fminf((r1 + m) * 255.0f, 255.0f)));
    uint8_t g = static_cast<uint8_t>(fmaxf(0.0f, fminf((g1 + m) * 255.0f, 255.0f)));
    uint8_t b = static_cast<uint8_t>(fmaxf(0.0f, fminf((b1 + m) * 255.0f, 255.0f)));

    return pixel_24{r, g, b};
}

void print_float(float v) {
    int iv = static_cast<int>(v);
    int dv = static_cast<int>((v - iv) * 100);
    if (dv < 0) dv = -dv;
    printk("%d.%02d", iv, dv);
}

void color_wheel(MatrixDisplay &display) {
    float phase = 0.0f;
    float t = 0.0f;
    const float phase_step = 0.1f;
    const float radius = 6.0f;

    const float hw = (display.width - 1.0f) / 2.0f;
    const float hh = (display.height - 1.0f) / 2.0f;

    while (1) {
        for (int y = 0; y < display.height; ++y) {
            for (int x = 0; x < display.width; ++x) {
                float d = ((x - hw) * (x - hw) + (y - hh) * (y - hh));
                d = sqrtf(d);
                float r = atan2(y - hh, x - hw);

                float hue = r + 3.1415926f + phase;
                float sat = sinf(t * 0.2f) * 0.5f + 0.5f;
                float val = 1.0f - (d / radius);
                pixel_24 c = hsv_to_rgb(hue, sat, val);
                display.setPixel(x, y, c);
            }
        }

        display.draw();

        phase += phase_step;
        if (phase >= TWO_PI) phase = 0;
        k_msleep(50);
        t += 0.05f;
    }
}

void draw_image(MatrixDisplay &display, const Assets::Image &img) {
    display.drawBuffer((pixel_32 *)img.data, img.width, img.height);
}

Null<float> die_temp(const struct device *sensor) {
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

int main() {
    
    return 0;
}

void temp_monitor() {
    const struct device *tempSensor = DEVICE_DT_GET(DT_ALIAS(die_temp0));

    if (!device_is_ready(tempSensor)) {
        LOG_ERR("Temperature sensor device is not ready");
        return;
    }

    while (1) {
        k_msleep(500);
        Null<float> temp = die_temp(tempSensor);
        if (!temp) {
            LOG_ERR("Die Temp unavailable");
            continue;
        }

        printk("Die Temp: %f\n", temp.get());

        if (temp.get() < 60) continue;

        MatrixDisplay display;
        display.blank();
        k_oops();
    }
}

K_THREAD_DEFINE(
    die_temp_monitor, 1024, temp_monitor,
    NULL, NULL, NULL,
    7, 0, 0  //
);
