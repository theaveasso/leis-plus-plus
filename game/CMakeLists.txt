
set(HEADER_FILES src/world.h)
set(SOURCE_FILES src/main.cpp)
add_executable(game ${HEADER_FILES} ${SOURCE_FILES})

target_include_directories(game PRIVATE ${LUA_INCLUDE_DIR})
target_link_libraries(game PRIVATE 
  ${LUA_LIBRARIES}
  leis::leis2d
  leis::leis
  glm::glm
)
