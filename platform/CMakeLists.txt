add_library(
    leis_platform
    STATIC
    include/leis/platform/window.h
    include/leis/platform/input.h
    include/leis/platform/file.h
    src/window.cpp
    src/file.cpp
)
add_library(leis::platform ALIAS leis_platform)

target_include_directories(
    leis_platform
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(leis_platform PUBLIC leis::base PRIVATE glfw glm::glm)
leis_target_options(leis_platform)
