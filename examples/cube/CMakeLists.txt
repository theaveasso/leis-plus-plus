add_executable(cube cube_shared.h main.cpp)

target_link_libraries(cube PRIVATE leis::leis leis::window glm::glm)
leis_add_shader(cube cube.slang)
leis_target_options(cube)
