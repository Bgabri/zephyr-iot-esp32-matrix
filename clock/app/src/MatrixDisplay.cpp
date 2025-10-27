#include "MatrixDisplay.hpp"

#include <math.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include "utils.hpp"

LOG_MODULE_REGISTER(MatrixDisplay);

MatrixDisplay::MatrixDisplay(const struct device* dev) {
    if (dev == NULL) dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(dev)) {
        LOG_ERR("Display is not ready");
        device = nullptr;
        return;
    }
    device = dev;

    display_get_capabilities(device, &capabilities);

    if (capabilities.current_pixel_format != PIXEL_FORMAT_RGB_888) {
        if (display_set_pixel_format(device, PIXEL_FORMAT_RGB_888) != 0) {
            LOG_WRN("Unsupported display pixel format (RGB_888)");
        }
    }

    width = capabilities.x_resolution;
    height = capabilities.y_resolution;

    bufferDescriptor = {
        .buf_size = (uint32_t)width * height,
        .width = width,
        .height = height,
        .pitch = width,
        .frame_incomplete = false,
    };
}

void MatrixDisplay::setPixel(uint16_t x, uint16_t y, pixel_24 color) {
    if (x >= width) return;
    if (y >= height) return;

    buffer[y * width + x] = color;
}

pixel_24 MatrixDisplay::getPixel(uint16_t x, uint16_t y) {
    if (x >= width) return PIXEL_24_BLACK;
    if (y >= height) return PIXEL_24_BLACK;

    return buffer[y * width + x];
}

void MatrixDisplay::setBuffer(const pixel_32* buf, uint16_t width, uint16_t height) {
    if (width < this->width) width = this->width;
    if (height < this->height) height = height;

    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            buffer[y * width + x].r = buf[y * width + x].r;
            buffer[y * width + x].g = buf[y * width + x].g;
            buffer[y * width + x].b = buf[y * width + x].b;
        }
    }
}

void MatrixDisplay::getBuffer(pixel_32* buf) {
    for (uint16_t y = 0; y < height; y++) {
        for (uint16_t x = 0; x < width; x++) {
            buf[y * width + x].r = buffer[y * width + x].r;
            buf[y * width + x].g = buffer[y * width + x].g;
            buf[y * width + x].b = buffer[y * width + x].b;
        }
    }
}

void MatrixDisplay::clearBuffer() {
    for (uint16_t i = 0; i < width * height; i++) {
        buffer[i] = {0};
    }
}

/**
 * @brief Divide two uint8_t values, rounding to nearest integer
 * @param v Value to be divided
 * @param d Divisor
 * @return Result of division, rounded to nearest integer
 */
uint8_t div_u8(uint8_t v, uint8_t d) {
    if (d == 0) return 0;
    return (uint8_t)((float)v / (float)d + 0.5f);
}
void MatrixDisplay::draw() {
    if (blanked) return;
    for (uint16_t i = 0; i < width * height; i++) {
        draw_buffer[i].r = div_u8(buffer[i].r, 256 - brightness);
        draw_buffer[i].g = div_u8(buffer[i].g, 256 - brightness);
        draw_buffer[i].b = div_u8(buffer[i].b, 256 - brightness);
    }

    display_write(device, 0, 0, &bufferDescriptor, draw_buffer);
}

void MatrixDisplay::blank() {
    blanked = true;
    for (uint16_t i = 0; i < width * height; i++) {
        draw_buffer[i] = {0};
    }
    display_write(device, 0, 0, &bufferDescriptor, draw_buffer);
}

void MatrixDisplay::unblank() {
    blanked = false;
    draw();
}

bool MatrixDisplay::available() {
    return device != nullptr;
}

bool MatrixDisplay::isBlanked() {
    return blanked;
}

void MatrixDisplay::printInfo() {
    printk("%s display info:\n", device->name);
    printk("\twidth: %d\n", width);
    printk("\theight: %d\n", height);
    printk("\tpixel format: %08x\n", capabilities.current_pixel_format);
    printk("\tscreen info: %08x\n", capabilities.screen_info);
}
