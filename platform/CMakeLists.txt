add_library(leis_platform STATIC
  include/leis/events.hpp
  include/leis/window.hpp
  src/window_win32.cpp)

add_library(Leis::Platform ALIAS leis_platform)

target_include_directories(leis_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(leis_platform PRIVATE Leis::GPU)
leis_target_options(leis_platform)
