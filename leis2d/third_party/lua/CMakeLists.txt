file(GLOB LUA_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)

add_library(lua STATIC ${LUA_SOURCES})
target_include_directories(lua SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
  target_compile_definitions(lua PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
