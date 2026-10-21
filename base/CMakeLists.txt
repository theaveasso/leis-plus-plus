add_library(leis_base INTERFACE)
add_library(leis::base ALIAS leis_base)

target_include_directories(
    leis_base
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(leis_base INTERFACE cxx_std_20)
target_link_libraries(leis_base INTERFACE glm::glm)
