find_program(LEIS_SLANGC NAMES slangc HINTS $ENV{SLANG_ROOT}/bin REQUIRED)
find_program(LEIS_SPIRV_VAL NAMES spirv-val REQUIRED)

set(LEIS_SLANG_FLAGS
    -target spirv
    -profile spirv_1_5
    -emit-spirv-directly
    -fvk-use-entrypoint-name
    -fvk-use-c-layout
    -matrix-layout-row-major
    -I ${PROJECT_SOURCE_DIR}/leis/include
)

# Compiles vertexMain and fragmentMain of <source> into <stem>.vert.spv and <stem>.frag.spv next to the target's executable.
function(leis_add_shader target source)
    get_filename_component(source_path ${source} ABSOLUTE)
    get_filename_component(source_dir ${source_path} DIRECTORY)
    get_filename_component(stem ${source_path} NAME_WE)
    set(output_dir ${CMAKE_CURRENT_BINARY_DIR}/shaders)

    file(GLOB shaderHeaders ${source_dir}/*.h ${PROJECT_SOURCE_DIR}/leis/include/leis/shader_types.h)

    set(outputs)
    foreach(stage vertex fragment)
        if(stage STREQUAL "vertex")
            set(entry vertexMain)
            set(extension vert)
        else()
            set(entry fragmentMain)
            set(extension frag)
        endif()
        set(output ${output_dir}/${stem}.${extension}.spv)
        add_custom_command(
            OUTPUT ${output}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
            COMMAND ${LEIS_SLANGC} ${source_path} ${LEIS_SLANG_FLAGS} -I ${source_dir} -entry ${entry} -stage ${stage} -o ${output}
            COMMAND ${LEIS_SPIRV_VAL} --target-env vulkan1.4 --scalar-block-layout ${output}
            DEPENDS ${source_path} ${shaderHeaders}
            VERBATIM
            COMMENT "Compiling ${stem} ${stage} shader"
        )
        list(APPEND outputs ${output})
    endforeach()

    add_custom_target(${target}_${stem}_shaders
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${target}>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${outputs} $<TARGET_FILE_DIR:${target}>
        DEPENDS ${outputs}
        VERBATIM
    )
    add_dependencies(${target} ${target}_${stem}_shaders)
endfunction()
