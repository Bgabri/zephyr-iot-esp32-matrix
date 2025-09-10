
function(embed_png INPUT_DIR OUT_BASE)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    get_filename_component(INPUT_ABS ${INPUT_DIR} ABSOLUTE)
    set(OUT_CPP ${CMAKE_CURRENT_BINARY_DIR}/${OUT_BASE}.cpp)
    set(OUT_HPP ${CMAKE_CURRENT_BINARY_DIR}/${OUT_BASE}.hpp)
    
    add_custom_command(
        OUTPUT ${OUT_CPP} ${OUT_HPP}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_png.py ${INPUT_ABS} ${OUT_BASE}
        DEPENDS ${INPUT_ABS} ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_png.py
        COMMENT "Embedding PNGs at ${INPUT_DIR} into ${OUT_CPP}"
        VERBATIM
    )

    add_custom_target(embed_${OUT_BASE}_files DEPENDS ${OUT_CPP} ${OUT_HPP})
    zephyr_library_sources(${OUT_CPP})
    zephyr_library_include_directories(${CMAKE_CURRENT_BINARY_DIR})

    set_property(SOURCE OUT_CPP PROPERTY GENERATED 1)
    set_property(SOURCE OUT_HPP PROPERTY GENERATED 1)    
endfunction()
