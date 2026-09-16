cmake_minimum_required(VERSION 3.24)

project(Leis VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LEIS_BUILD_EXAMPLES "Build Leis examples" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(LeisCompiler)

set(LEIS_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${LEIS_OUTPUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${LEIS_OUTPUT_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

find_program(LEIS_SLANGC
  NAMES slangc
  HINTS
    "$ENV{VULKAN_SDK}/Bin"
    "$ENV{VULKAN_SDK}/bin"
  REQUIRED)

find_package(Vulkan REQUIRED)
find_package(SDL3   CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(volk   CONFIG REQUIRED)

add_library(Leis STATIC
  include/leis/leis.hpp
  src/core/log.cpp
  src/platform/window_sdl3.cpp
  src/leis.cpp)

add_library(Leis::Leis ALIAS Leis)

target_include_directories(Leis PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)

target_link_libraries(Leis
  PUBLIC
    spdlog::spdlog
  PRIVATE
    volk::volk
    SDL3::SDL3)

leis_disable_exceptions(Leis)

if(LEIS_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
