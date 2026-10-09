cmake_minimum_required(VERSION 3.28)

project(leis VERSION 0.1.0 LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "/DWIN32 /D_WINDOWS")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(LeisShaders)
include(LeisCompiler)

option(LEIS_BUILD_EXAMPLES "Build LEIS examples" ON)

find_package(Vulkan REQUIRED COMPONENTS glslc)
find_package(vk-bootstrap CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_library(
    leis_window
    STATIC
    include/leis/platform/window.h
    include/leis/native_window.h
    src/platform/window.cpp
    src/platform/file.cpp
)
add_library(leis::window ALIAS leis_window)
target_include_directories(
    leis_window
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(leis_window PRIVATE glfw glm::glm)
leis_target_options(leis_window)

add_library(
    leis
    STATIC
    include/leis/native_window.h
    include/leis/leis.h
    src/leis.cpp
)
add_library(leis::leis ALIAS leis)
target_include_directories(leis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(leis PRIVATE vk-bootstrap::vk-bootstrap)
leis_target_options(leis)

if(LEIS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
