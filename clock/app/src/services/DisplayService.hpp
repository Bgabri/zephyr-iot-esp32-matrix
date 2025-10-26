#ifndef DISPLAY_SERVICE_HPP
#define DISPLAY_SERVICE_HPP
#include "DisplayView.hpp"

namespace DisplayService {
extern DisplayView* displayView;
void start(DisplayView* display);
}  // namespace DisplayService

#endif
