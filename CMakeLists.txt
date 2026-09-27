cmake_minimum_required(VERSION 3.24)

project(Leis VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(LeisCompiler)
include(LeisShaders)

option(LEIS_BUILD_EXAMPLES "Build Leis examples"  ON)
option(LEIS_BUILD_WINDOW   "Build Leis window"    ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

find_package(Vulkan REQUIRED)

add_subdirectory(leis)

if(LEIS_BUILD_EXAMPLES)
  add_subdirectory(example/sandbox)
endif()
if (LEIS_BUILD_WINDOW)
  add_subdirectory(platform)
endif()
