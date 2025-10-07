cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES C)
zephyr_include_directories(src)

zephyr_library_include_directories(
    src
    net
)

zephyr_library_sources(
    src/MatrixDisplay.cpp
    src/nvs.cpp
    src/utils.cpp
    src/error.c
    src/MatrixService.cpp
)

zephyr_library_sources(
    src/net/wifi.cpp
    src/net/WiFiAP.cpp
)

include(embed_png.cmake)
include(embed_web.cmake)
embed_png(resources/assets Assets)
embed_web_resources(resources/web 404.html)

zephyr_linker_sources(SECTIONS src/sections-rom.ld)
zephyr_linker_section(NAME http_resource_desc_matrix_service KVMA RAM_REGION GROUP RODATA_REGION)
target_sources(app PRIVATE src/main.cpp)
