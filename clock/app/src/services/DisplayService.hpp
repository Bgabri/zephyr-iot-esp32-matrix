#ifndef DISPLAY_SERVICE_HPP
#define DISPLAY_SERVICE_HPP
#include "MatrixDisplay.hpp"

namespace DisplayService {
extern MatrixDisplay *display;
void start(MatrixDisplay *display);
}  // namespace DisplayService

#endif
