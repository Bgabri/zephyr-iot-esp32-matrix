
#include "DisplayView.hpp"

#include <math.h>

#include "Assets.hpp"
#include "MatrixDisplay.hpp"
#include "errors.h"
#include "nvs.hpp"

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

void color_wheel(MatrixDisplay& display) {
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

void draw_image(MatrixDisplay& display, const Assets::Image& img) {
    display.setBuffer((pixel_32*)img.data);
}

#define NVS_ID_MATRIX_BRIGHTNESS 0x00A1
#define NVS_ID_MATRIX_BUFFER 0x00A2
#define NVS_ID_MATRIX_BLANK 0x00A3

DisplayView::DisplayView() : display(), nvs() {
    // TODO: OPTIMISE:
    pixel_32 temp_buf[MAX_MATRIX_DISPLAY_BUFFER_SIZE] = {0};

    display.getBuffer(temp_buf);
    nvs.init(NVS_ID_MATRIX_BUFFER, temp_buf, temp_buf, sizeof(temp_buf));
    display.setBuffer(temp_buf);

    nvs.init(NVS_ID_MATRIX_BRIGHTNESS, &display.brightness, &display.brightness, 1);

    bool blanked = display.isBlanked();
    nvs.init(NVS_ID_MATRIX_BLANK, &blanked, &blanked, 1);

    if (blanked) display.blank();
    else display.unblank();
}

err DisplayView::isBlanked(bool& blank) {
    if (!display.available()) return -ENODEV;
    blank = display.isBlanked();
    return ESUCCESS;
}
err DisplayView::toggleBlank(bool blank) {
    if (!display.available()) return -ENODEV;
    if (blank == 1) display.blank();
    if (blank == 0) display.unblank();
    blank = display.isBlanked();
    nvs.write(NVS_ID_MATRIX_BLANK, &blank, 1);
    return ESUCCESS;
}

err DisplayView::get_brightness(int32_t& brightness) {
    if (!display.available()) return -ENODEV;
    brightness = display.brightness;
    return ESUCCESS;
}

err DisplayView::set_brightness(int32_t brightness) {
    if (!display.available()) return -ENODEV;
    if (brightness < 0 || brightness > 255) return -EINVAL;
    display.brightness = brightness;
    display.draw();
    nvs.write(NVS_ID_MATRIX_BRIGHTNESS, &display.brightness, 1);
    return ESUCCESS;
}

err DisplayView::get_size(int32_t& width, int32_t& height) {
    if (!display.available()) return -ENODEV;
    width = display.width;
    height = display.height;
    return ESUCCESS;
}

err DisplayView::set_pixel(int32_t x, int32_t y, pixel_24 color) {
    if (!display.available()) return -ENODEV;
    if (x < 0 || y < 0) return -EINVAL;
    if (x >= display.width || y >= display.height) return -EINVAL;
    display.setPixel(x, y, color);
    display.draw();

    pixel_32 temp_buf[MAX_MATRIX_DISPLAY_BUFFER_SIZE] = {0};

    display.getBuffer(temp_buf);
    nvs.write(NVS_ID_MATRIX_BUFFER, temp_buf, sizeof(temp_buf));
    display.setBuffer(temp_buf);

    return ESUCCESS;
}

err DisplayView::get_pixel(int32_t x, int32_t y, pixel_24& color) {
    if (!display.available()) return -ENODEV;
    if (x < 0 || y < 0) return -EINVAL;
    if (x >= display.width || y >= display.height) return -EINVAL;
    color = display.getPixel(x, y);
    return ESUCCESS;
}

err DisplayView::get_buffer(uint32_t* buf) {
    if (!display.available()) return -ENODEV;
    display.getBuffer((pixel_32*)buf);
    return ESUCCESS;
}

err DisplayView::set_buffer(uint32_t* buf, size_t buf_len) {
    if (!display.available()) return -ENODEV;
    if (buf_len != display.height * display.width) return -EINVAL;
    display.setBuffer((pixel_32*)buf);
    display.draw();

    nvs.write(NVS_ID_MATRIX_BUFFER, buf, buf_len);
    return ESUCCESS;
}

err DisplayView::reset() {
    if (!display.available()) return -ENODEV;
    display.clearBuffer();
    display.brightness = 255;
    display.blank();

    nvs.write(NVS_ID_MATRIX_BRIGHTNESS, &display.brightness, 1);
    bool blank = display.isBlanked();
    nvs.write(NVS_ID_MATRIX_BLANK, &blank, 1);

    pixel_32 temp_buf[MAX_MATRIX_DISPLAY_BUFFER_SIZE] = {0};
    display.getBuffer(temp_buf);
    nvs.write(NVS_ID_MATRIX_BUFFER, temp_buf, sizeof(temp_buf));

    return ESUCCESS;
}