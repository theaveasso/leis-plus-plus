find_package(SDL3 CONFIG REQUIRED)

add_library(LeisWindow STATIC
  include/leis_window/window.hpp
  src/window_sdl3.cpp)

add_library(Leis::Window ALIAS LeisWindow)

target_include_directories(LeisWindow PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

target_link_libraries(LeisWindow
  PUBLIC Leis::Leis
  PRIVATE SDL3::SDL3)

leis_disable_exceptions(LeisWindow)
leis_warnings(LeisWindow)
