#ifndef DISPLAY_SERVICE_HPP
#define DISPLAY_SERVICE_HPP
#include "DisplayView.hpp"

namespace DisplayService {
extern DisplayView* displayView;
void init(DisplayView* display);
void start();
void stop();
}  // namespace DisplayService

#endif
