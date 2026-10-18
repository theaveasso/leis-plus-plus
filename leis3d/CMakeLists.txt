add_library(leis3d STATIC include/leis/leis3d.h src/leis3d.cpp)

add_library(leis::leis3d ALIAS leis3d)
target_include_directories(leis3d PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(leis3d PUBLIC leis::leis leis::platform glm::glm)
leis_target_options(leis3d)

set(LEIS3D_SHADER_BASE ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")
# function(leis3d_add_shaders target)
#     leis_add_shader(${target}
#       ${LEIS3D_SHADER_BASE}/shaders/quad.slang
#       INCLUDE_DIRS ${LEIS3D_SHADER_BASE}/include/leis
#     )
# endfunction()
