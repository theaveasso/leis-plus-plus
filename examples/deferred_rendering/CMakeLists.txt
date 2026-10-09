add_executable(deferred main.cpp)

target_link_libraries(deferred  PRIVATE leis::leis leis::window glm::glm)
target_compile_definitions(deferred PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)
# leis_add_shader(cube cube.slang)
leis_target_options(deferred)
