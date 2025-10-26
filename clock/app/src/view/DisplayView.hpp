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
    err get_size(uint32_t& width, uint32_t& height);
    err set_pixel(uint32_t x, uint32_t y, pixel_24 color);
    err get_pixel(uint32_t x, uint32_t y, pixel_24& color);

    err get_buffer(uint32_t* buf);
};

#endif  // DISPLAY_VIEW_HPP