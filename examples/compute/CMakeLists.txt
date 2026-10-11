add_executable(compute compute_shared.h main.cpp)

target_link_libraries(compute PRIVATE leis::leis leis::platform glm::glm)
target_compile_definitions(compute PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)
leis_add_shader(compute build_args.slang compute)
leis_add_shader(compute compact.slang compute)
leis_add_shader(compute compute.slang compute vertex fragment)
leis_add_shader(compute spawn.slang compute)
leis_target_options(compute)
