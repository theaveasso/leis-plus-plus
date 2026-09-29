function(leis_target_options target)
  target_compile_features(${target} PUBLIC cxx_std_20)

  if(MSVC)
    target_compile_options(${target} PRIVATE
      /W4
      /EHs-c-
      /GR-)
    target_compile_definitions(${target} PRIVATE _HAS_EXCEPTIONS=0)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
      target_compile_options(${target} PRIVATE
        -Wno-missing-designated-field-initializers)
    endif()
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${target} PRIVATE
      -Wall
      -Wextra
      -Wno-missing-field-initializers
      -fno-exceptions
      -fno-rtti)
  endif()
endfunction()
