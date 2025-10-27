#ifndef MATRIX_DISPLAY_H
#define MATRIX_DISPLAY_H
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>

#include "utils.hpp"

#define MAX_MATRIX_DISPLAY_BUFFER_SIZE (8 * 8)

typedef struct __PACKED {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} pixel_24;

typedef struct __PACKED {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} pixel_32;

#define PIXEL_24_BLACK (pixel_24){0, 0, 0}

class MatrixDisplay {
   private:
    const struct device* device;
    struct display_capabilities capabilities;
    pixel_24 buffer[MAX_MATRIX_DISPLAY_BUFFER_SIZE] = {0};
    pixel_24 draw_buffer[MAX_MATRIX_DISPLAY_BUFFER_SIZE] = {0};
    struct display_buffer_descriptor bufferDescriptor;

    bool blanked = true;

   public:
    uint8_t brightness = 255;
    uint16_t width;
    uint16_t height;
    MatrixDisplay(const struct device* dev = nullptr);
    ~MatrixDisplay() = default;
    void setPixel(uint16_t x, uint16_t y, pixel_24 color);
    pixel_24 getPixel(uint16_t x, uint16_t y);

    void setBuffer(const pixel_32* buf, uint16_t width, uint16_t height);

    void getBuffer(pixel_32* buf);
    void clearBuffer();

    void draw();

    /**
     * @brief Temporarily blanks the screen
     */
    void blank();
    void unblank();
    void printInfo();

    bool available();
    bool isBlanked();
};

#endif  // MATRIX_DISPLAY_H