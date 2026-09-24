cmake_minimum_required(VERSION 3.24)

project(Leis VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LEIS_BUILD_EXAMPLES  "Build Leis examples" ON)
option(LEIS_BUILD_WINDOW    "Build SDL3 window module" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(LeisCompiler)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

find_package(volk CONFIG REQUIRED)

add_library(Leis STATIC
  include/leis/leis.hpp
  include/leis/span.hpp
  include/leis/traits.hpp
  include/leis/types.hpp
  src/leis.cpp)

add_library(Leis::Leis ALIAS Leis)

target_include_directories(Leis PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)

target_link_libraries(Leis PRIVATE volk::volk)

leis_disable_exceptions(Leis)
leis_warnings(Leis)

if(LEIS_BUILD_WINDOW)
  add_subdirectory(window)
endif()

if(LEIS_BUILD_EXAMPLES)
  if(NOT LEIS_BUILD_WINDOW)
    message(FATAL_ERROR "LEIS_BUILD_EXAMPLES requires LEIS_BUILD_WINDOW")
  endif()
  add_subdirectory(examples)
endif()
