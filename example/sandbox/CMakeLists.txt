add_executable(leis_sandbox main.cpp)

target_link_libraries(leis_sandbox PRIVATE Leis::GPU Leis::Platform)
leis_target_options(leis_sandbox)
leis_add_shader(leis_sandbox quad.slang vertex fragment)
leis_add_shader(leis_sandbox move.slang compute)
