add_executable(sandbox main.cpp)

target_link_libraries(sandbox PRIVATE leis::leis2d)
leis_target_options(sandbox)

leis2d_add_shaders(sandbox)

set_target_properties(
    sandbox
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/sandbox
)
