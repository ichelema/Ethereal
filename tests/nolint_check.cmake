# Fails when a clang-tidy suppression in src/ or tests/ is not NOLINTNEXTLINE(<check>).
# The README allows only that form in the code, with explicit check names: NOLINT,
# NOLINTBEGIN, NOLINTEND, a suppression without names or with a token that is not a
# check name, and a "*" in the names fail.
# Usage: cmake -DSOURCE_DIR=<repository root> -P nolint_check.cmake
if(NOT IS_DIRECTORY "${SOURCE_DIR}/src")
  message(FATAL_ERROR "SOURCE_DIR must be the repository root, got '${SOURCE_DIR}'")
endif()

file(GLOB_RECURSE sources LIST_DIRECTORIES false
  "${SOURCE_DIR}/src/*.c" "${SOURCE_DIR}/src/*.h"
  "${SOURCE_DIR}/tests/*.c" "${SOURCE_DIR}/tests/*.h")

# A check name is words of letters, digits and "_" joined by "-" or "."; spaces and
# tabs may surround the names and their commas.
set(check "[A-Za-z0-9_]+([.-][A-Za-z0-9_]+)*")
set(named "NOLINTNEXTLINE\\([ \t]*${check}([ \t]*,[ \t]*${check})*[ \t]*\\)")

foreach(source IN LISTS sources)
  file(RELATIVE_PATH name "${SOURCE_DIR}" "${source}")
  # Read the whole text, not a list of lines: CMake list parsing joins a line that
  # contains "[" or ends with "\" to the next one.
  file(READ "${source}" text)
  while(text MATCHES "[^\n]*NOLINT[^\n]*")
    set(line "${CMAKE_MATCH_0}")
    string(REGEX REPLACE "${named}" "" rest "${line}")
    if(rest MATCHES "NOLINT")
      message(SEND_ERROR "${name}: suppression not allowed: ${line}")
    endif()
    string(FIND "${text}" "${line}" start)
    string(LENGTH "${line}" length)
    math(EXPR start "${start} + ${length}")
    string(SUBSTRING "${text}" ${start} -1 text)
  endwhile()
endforeach()
