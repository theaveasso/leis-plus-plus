add_executable(cube main.cpp)

target_link_libraries(cube PRIVATE leis::leis leis::window)
leis_add_shader(cube cube.slang)
leis_target_options(cube)
