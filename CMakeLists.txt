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

add_subdirectory(base)
add_subdirectory(platform)
add_subdirectory(leis)
add_subdirectory(leis2d)

if(LEIS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
