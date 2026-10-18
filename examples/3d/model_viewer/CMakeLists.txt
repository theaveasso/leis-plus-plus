add_executable(mv main.cpp)

set_target_properties(
    mv
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/3d/model_viewer
)
