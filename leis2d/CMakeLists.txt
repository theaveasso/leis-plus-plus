add_library(leis2d STATIC include/leis/leis2d.h src/leis2d.cpp)

add_subdirectory(third_party/stb)
add_subdirectory(third_party/lua)

add_library(leis::leis2d ALIAS leis2d)
target_include_directories(leis2d PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(leis2d PUBLIC leis::leis leis::platform glm::glm)
target_link_libraries(leis2d PRIVATE stb_image)
leis_target_options(leis2d)

set(LEIS2D_SHADER_BASE ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")
function(leis2d_add_shaders target)
    leis_add_shader(${target}
      ${LEIS2D_SHADER_BASE}/shaders/quad.slang
      INCLUDE_DIRS ${LEIS2D_SHADER_BASE}/include/leis
    )
endfunction()

add_subdirectory(sandbox)
