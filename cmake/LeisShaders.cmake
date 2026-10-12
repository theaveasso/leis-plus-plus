find_program(LEIS_SLANGC NAMES slangc HINTS $ENV{SLANG_ROOT}/bin REQUIRED)
find_program(LEIS_SPIRV_VAL NAMES spirv-val REQUIRED)

set(LEIS_SLANG_FLAGS
    -target
    spirv
    -profile
    spirv_1_5
    -emit-spirv-directly
    -fvk-use-entrypoint-name
    -fvk-use-c-layout
    -matrix-layout-column-major
)

function(leis_add_shader target source)
    cmake_parse_arguments(PARSE_ARGV 2 ARG "" "" "INCLUDE_DIRS")
    get_filename_component(source_path ${source} ABSOLUTE)
    get_filename_component(stem ${source_path} NAME_WE)
    set(output_dir ${CMAKE_CURRENT_BINARY_DIR}/shaders)

    set(include_flags)
    foreach(dir ${ARG_INCLUDE_DIRS})
        list(APPEND include_flags -I ${dir})
    endforeach()

    set(stages ${ARG_UNPARSED_ARGUMENTS})
    if(NOT stages)
        set(stages vertex fragment)
    endif()

    set(outputs)
    foreach(stage ${stages})
        if(stage STREQUAL "vertex")
            set(entry VertMain)
            set(extension vert)
        elseif(stage STREQUAL "fragment")
            set(entry FragMain)
            set(extension frag)
        elseif(stage STREQUAL "compute")
            set(entry CompMain)
            set(extension comp)
        else()
            message(FATAL_ERROR "Unknown shader stage: ${stage}")
        endif()

        set(output ${output_dir}/${stem}.${extension}.spv)
        set(depfile ${output_dir}/${stem}.${extension}.d)
        add_custom_command(
            OUTPUT ${output}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
            COMMAND
                ${LEIS_SLANGC} ${source_path} ${LEIS_SLANG_FLAGS}
                ${include_flags} -entry ${entry} -stage ${stage} -o ${output}
                -depfile ${depfile}
            DEPENDS ${source_path}
            DEPFILE ${depfile}
            VERBATIM
        )
        list(APPEND outputs ${output})
    endforeach()

    add_custom_target(
        ${target}_${stem}_shaders
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${target}>
        COMMAND
            ${CMAKE_COMMAND} -E copy_if_different ${outputs}
            $<TARGET_FILE_DIR:${target}>
        DEPENDS ${outputs}
        VERBATIM
    )

    add_dependencies(${target} ${target}_${stem}_shaders)
endfunction()
