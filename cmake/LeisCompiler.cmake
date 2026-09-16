function(Leis_disable_exceptions target)
    if(CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
        target_compile_options(${target} PUBLIC
            /EHs-c-
            /GR-)
        target_compile_definitions(${target} PUBLIC
            _HAS_EXCEPTIONS=0)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target} PUBLIC
            -fno-exceptions
            -fno-rtti)
    endif()
endfunction()
