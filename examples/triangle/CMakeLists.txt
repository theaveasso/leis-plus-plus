add_executable(triangle main.cpp)

target_link_libraries(triangle PRIVATE leis::leis leis::platform)
leis_add_shader(triangle triangle.slang)
leis_target_options(triangle)
