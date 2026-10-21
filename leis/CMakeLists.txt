add_library(leis STATIC include/leis/leis.h src/config.h src/leis.cpp)
add_library(leis::leis ALIAS leis)

target_include_directories(leis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(leis PUBLIC leis::base PRIVATE vk-bootstrap::vk-bootstrap glm::glm)
leis_target_options(leis)
