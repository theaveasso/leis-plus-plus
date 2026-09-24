add_executable(leis_sandbox main.cpp)

target_link_libraries(leis_sandbox PRIVATE Leis::GPU Leis::Platform)
leis_target_options(leis_sandbox)
