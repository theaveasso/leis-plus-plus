add_executable(triangle main.cpp)

target_link_libraries(triangle PRIVATE leis::leis)
leis_add_shader(triangle triangle.slang)
