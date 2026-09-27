add_library(leis_gpu STATIC
  include/leis/leis.hpp
  include/leis/shader_types.h
  include/leis/span.hpp
  include/leis/traits.hpp
  include/leis/types.hpp
  src/leis.cpp)

add_library(Leis::GPU ALIAS leis_gpu)

target_include_directories(leis_gpu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(leis_gpu PRIVATE Vulkan::Vulkan)
leis_target_options(leis_gpu)
