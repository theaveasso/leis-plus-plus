add_executable(compute main.cpp)

target_link_libraries(compute PRIVATE leis::leis leis::window)
leis_add_shader(compute compute.slang compute)
leis_target_options(compute)
