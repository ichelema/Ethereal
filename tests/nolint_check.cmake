# Fails when a clang-tidy suppression in src/ or tests/ is not NOLINTNEXTLINE(<check>).
# The README allows only that form in the code, with explicit check names: NOLINT,
# NOLINTBEGIN, NOLINTEND, a suppression without names (empty, blanks or commas only)
# and a "*" in the names fail.
# Usage: cmake -DSOURCE_DIR=<repository root> -P nolint_check.cmake
if(NOT IS_DIRECTORY "${SOURCE_DIR}/src")
  message(FATAL_ERROR "SOURCE_DIR must be the repository root, got '${SOURCE_DIR}'")
endif()

file(GLOB_RECURSE sources LIST_DIRECTORIES false
  "${SOURCE_DIR}/src/*.c" "${SOURCE_DIR}/src/*.h"
  "${SOURCE_DIR}/tests/*.c" "${SOURCE_DIR}/tests/*.h")

foreach(source IN LISTS sources)
  file(RELATIVE_PATH name "${SOURCE_DIR}" "${source}")
  # Read the whole text, not a list of lines: CMake list parsing joins a line that
  # contains "[" or ends with "\" to the next one.
  file(READ "${source}" text)
  string(REGEX REPLACE "NOLINTNEXTLINE\\([ ]*[A-Za-z0-9_.-]+([ ]*,[ ]*[A-Za-z0-9_.-]+)*[ ]*\\)"
    "" rest "${text}")
  while(rest MATCHES "[^\n]*NOLINT[^\n]*")
    message(SEND_ERROR "${name}: suppression not allowed: ${CMAKE_MATCH_0}")
    string(FIND "${rest}" "${CMAKE_MATCH_0}" start)
    string(LENGTH "${CMAKE_MATCH_0}" length)
    math(EXPR start "${start} + ${length}")
    string(SUBSTRING "${rest}" ${start} -1 rest)
  endwhile()
endforeach()
