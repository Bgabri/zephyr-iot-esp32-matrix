
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define __PACKED __attribute__((__packed__))

typedef struct __PACKED {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} pixel_24;

int main() {
    const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(display_dev)) {
        LOG_ERR("Display is not ready");
        return -1;
    }
    struct display_capabilities capabilities;
    display_get_capabilities(display_dev, &capabilities);

    if (capabilities.current_pixel_format != PIXEL_FORMAT_RGB_888) {
        if (display_set_pixel_format(display_dev, PIXEL_FORMAT_RGB_888) != 0) {
            LOG_ERR("Unsupported display pixel format");
            return -1;
        }
    }

    pixel_24 buf[64] = {
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0},
        {0}, {0}, {8}, {8}, {8}, {8}, {0}, {0},
        {0}, {8}, {8}, {8}, {8}, {8}, {8}, {0},
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0},
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0},
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0},
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0},
        {0}, {0}, {0}, {8}, {8}, {0}, {0}, {0}, 
    };

    struct display_buffer_descriptor desc = {
        .buf_size = 8 * 8,
        .width = 8,
        .height = 8,
        .pitch = 8,
        .frame_incomplete = false,
    };

    display_write(display_dev, 0, 0, &desc, buf);
    return 0;
}