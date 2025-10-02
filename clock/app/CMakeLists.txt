cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES C)

zephyr_include_directories(src)

zephyr_library_include_directories(
    src
    wifi
)

zephyr_library_sources(
    src/MatrixDisplay.cpp
    src/utils.cpp
    src/wifi/wifi.c
)

include(embed_png.cmake)
embed_png(assets Assets)

target_sources(app PRIVATE src/main.cpp)
