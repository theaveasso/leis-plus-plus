add_executable(leis_triangle
  main.cpp)

target_link_libraries(leis_triangle PRIVATE Leis::Leis Leis::Window)

leis_disable_exceptions(leis_triangle)
leis_warnings(leis_triangle)
