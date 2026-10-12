add_executable(sandbox main.cpp)

target_link_libraries(sandbox PRIVATE leis::leis2d)
leis_target_options(sandbox)
target_compile_definitions(
    sandbox
    PRIVATE ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/"
)

leis2d_add_shaders(sandbox)

set_target_properties(
    sandbox
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/sandbox
)

add_custom_command(
    TARGET sandbox
    POST_BUILD
    COMMAND
        ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:sandbox>/assets
)
