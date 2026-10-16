set(HEADER_FILES src/shared.h src/world.h src/assets.h src/belt.h src/build.h src/building.h src/controls.h src/draw.h src/factory.h)
set(SOURCE_FILES src/main.cpp src/assets.cpp src/belt.cpp src/build.cpp src/building.cpp src/controls.cpp src/draw.cpp src/factory.cpp)
add_executable(game ${HEADER_FILES} ${SOURCE_FILES})

target_compile_definitions(
    game 
    PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/"
)
target_include_directories(game PRIVATE ${LUA_INCLUDE_DIR})
target_link_libraries(game PRIVATE
    ${LUA_LIBRARIES}
    leis::leis2d
    leis::leis
    glm::glm
)

leis2d_add_shaders(game)

set_target_properties(
    game 
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/game
)

add_custom_command(
    TARGET game
    POST_BUILD
    COMMAND
        ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:game>/assets
)
