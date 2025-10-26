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

    bool available();
    err get_size(uint16_t& width, uint16_t& height);
    err set_pixel(uint16_t x, uint16_t y, pixel_24 color);
    err get_pixel(uint16_t x, uint16_t y, pixel_24& color);

    err get_buffer(pixel_24* buf);
};

#endif  // DISPLAY_VIEW_HPP