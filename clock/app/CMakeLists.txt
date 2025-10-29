cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES CXX)

zephyr_include_directories(src)

zephyr_library_include_directories(
    src
    src/net
    src/services
    src/view
)

zephyr_library_sources(
    src/errors.c
    src/MatrixDisplay.cpp
    src/nvs.cpp
    src/utils.cpp
    src/qmi.cpp
)

zephyr_library_sources(
    src/view/DisplayView.cpp
    src/view/SensorView.cpp
)

zephyr_library_sources(
    src/net/wifi.cpp
    src/net/WiFiAP.cpp
)

zephyr_library_sources(
    src/services/HttpService.cpp
    src/services/DisplayService.cpp
    src/services/SensorService.cpp
)

include(embed_png.cmake)
include(embed_web.cmake)
embed_png(resources/assets Assets)
embed_web_resources(resources/web 404.html index.html style.css script.js)

zephyr_linker_sources(SECTIONS src/sections-rom.ld)
zephyr_linker_section(NAME http_resource_desc_http_service KVMA RAM_REGION GROUP RODATA_REGION)
target_sources(app PRIVATE src/main.cpp)
