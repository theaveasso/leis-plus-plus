add_executable(deferred deferred_shared.h main.cpp)

target_link_libraries(deferred  PRIVATE leis::leis leis::platform glm::glm)
target_compile_definitions(deferred PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)

leis_add_shader(deferred gbuffer.slang)
leis_add_shader(deferred lighting.slang)

leis_target_options(deferred)
