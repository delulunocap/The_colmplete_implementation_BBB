# CompilerWarnings.cmake - Set strict compiler warnings for all targets

function(set_project_warnings project_name)
  set(MSVC_WARNINGS
    /W4  # Level 4 warnings
    /WX  # Treat warnings as errors
  )

  set(CLANG_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Wunused
    -Woverloaded-virtual
    -Wconversion
    -Wsign-conversion
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
    -Werror  # Treat warnings as errors
  )

  set(GCC_WARNINGS ${CLANG_WARNINGS})

  if(MSVC)
    set(PROJECT_WARNINGS ${MSVC_WARNINGS})
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(PROJECT_WARNINGS ${GCC_WARNINGS})
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(PROJECT_WARNINGS ${CLANG_WARNINGS})
  else()
    message(WARNING "No compiler warnings set for ${CMAKE_CXX_COMPILER_ID}")
  endif()

  target_compile_options(${project_name} PRIVATE ${PROJECT_WARNINGS})
endfunction()
