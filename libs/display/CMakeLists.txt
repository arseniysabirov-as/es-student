add_library(display STATIC
    src/display.c
    src/display-geometry.c
    src/display-text.c
)
target_link_libraries(display PUBLIC mif)
target_include_directories(display PUBLIC include)