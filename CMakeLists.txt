cmake_minimum_required(VERSION 3.28)

project(leis VERSION 0.1.0 LANGUAGES CXX C)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(LeisShaders)

option(LEIS_BUILD_EXAMPLES "Build LEIS examples" ON)

find_package(Vulkan REQUIRED COMPONENTS glslc)
find_package(vk-bootstrap CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

add_library(
    leis
    STATIC
    include/leis/platform/window.h
    include/leis/native_window.h
    include/leis/leis.h
    src/platform/window.cpp
    src/leis.cpp
)

add_library(leis::leis ALIAS leis)

target_include_directories(leis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(leis PRIVATE vk-bootstrap::vk-bootstrap glfw)

if(LEIS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
