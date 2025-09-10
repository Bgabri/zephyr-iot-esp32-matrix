#include <math.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "Assets.hpp"
#include "MatrixDisplay.hpp"
#include "utils.hpp"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main() {
    MatrixDisplay display;
    display.setPixel(0, 0, {0, 0, 255});
    display.draw();

    return 0;
}