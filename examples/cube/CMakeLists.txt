add_executable(cube cube_shared.h main.cpp)

target_link_libraries(cube PRIVATE leis::leis leis::platform glm::glm)
target_compile_definitions(cube PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)
leis_add_shader(cube cube.slang)
leis_target_options(cube)
