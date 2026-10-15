add_executable(game src/main.cpp)

target_include_directories(game PRIVATE ${LUA_INCLUDE_DIR})
target_link_libraries(game PRIVATE ${LUA_LIBRARIES})
