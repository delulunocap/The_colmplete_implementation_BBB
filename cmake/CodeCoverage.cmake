# CodeCoverage.cmake - Code coverage configuration for GCC/Clang

function(setup_target_for_coverage_gcovr_html)
  set(options)
  set(oneValueArgs NAME EXECUTABLE)
  set(multiValueArgs DEPENDENCIES)

  cmake_parse_arguments(Coverage "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU" AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(WARNING "Code coverage only available for GCC or Clang")
    return()
  endif()

  find_program(GCOVR_PATH gcovr REQUIRED)

  add_custom_target(${Coverage_NAME}
    COMMAND ${Coverage_EXECUTABLE}
    COMMAND ${GCOVR_PATH} -r ${CMAKE_SOURCE_DIR} --html --html-details -o ${CMAKE_BINARY_DIR}/coverage/index.html
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DEPENDS ${Coverage_DEPENDENCIES}
  )
endfunction()

# Enable coverage instrumentation for targets
function(enable_coverage_for_target target_name)
  if(ENABLE_COVERAGE)
    target_compile_options(${target_name} PRIVATE --coverage)
    target_link_libraries(${target_name} PRIVATE --coverage)
  endif()
endfunction()
