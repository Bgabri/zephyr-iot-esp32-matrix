#ifndef DISPLAY_VIEW_HPP
#define DISPLAY_VIEW_HPP

#include "MatrixDisplay.hpp"
#include "error.h"
#include "nvs.hpp"

class DisplayView {
   private:
    MatrixDisplay display;
    NVS nvs;

   public:
    DisplayView() : display(), nvs() {};

    err isOff(bool &off);
    err toggleOff(bool off);

    err get_size(int32_t& width, int32_t& height);
    err set_pixel(int32_t x, int32_t y, pixel_24 color);
    err get_pixel(int32_t x, int32_t y, pixel_24& color);

    err get_buffer(uint32_t* buf);
    err set_buffer(uint32_t* buf, size_t buf_len);
};

#endif  // DISPLAY_VIEW_HPP