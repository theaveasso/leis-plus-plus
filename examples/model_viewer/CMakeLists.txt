add_executable(model_viewer main.cpp stb_image_impl.cpp cgltf_impl.cpp)
target_link_libraries(model_viewer PRIVATE leis::leis leis::platform glm::glm)
leis_target_options(model_viewer)

set_target_properties(
    model_viewer
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/model_viewer
)
target_compile_definitions(
    model_viewer
    PRIVATE
        ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/"
        GLM_FORCE_DEPTH_ZERO_TO_ONE
)
target_include_directories(
    model_viewer
    SYSTEM
    PRIVATE ${Stb_INCLUDE_DIR} ${CGLTF_INCLUDE_DIR}
)
add_custom_command(
    TARGET model_viewer
    POST_BUILD
    COMMAND
        ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:model_viewer>/assets
)
leis_add_shader(model_viewer viewer.slang)
