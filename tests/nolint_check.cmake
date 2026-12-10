# Fails when a clang-tidy suppression in src/ or tests/ is not NOLINTNEXTLINE(<check>).
# The README allows only that form in the code, with explicit check names: NOLINT,
# NOLINTBEGIN, NOLINTEND, a suppression without names and a "*" in the names fail.
# Usage: cmake -DSOURCE_DIR=<repository root> -P nolint_check.cmake
if(NOT IS_DIRECTORY "${SOURCE_DIR}/src")
  message(FATAL_ERROR "SOURCE_DIR must be the repository root, got '${SOURCE_DIR}'")
endif()

file(GLOB_RECURSE sources LIST_DIRECTORIES false
  "${SOURCE_DIR}/src/*.c" "${SOURCE_DIR}/src/*.h"
  "${SOURCE_DIR}/tests/*.c" "${SOURCE_DIR}/tests/*.h")

foreach(source IN LISTS sources)
  file(RELATIVE_PATH name "${SOURCE_DIR}" "${source}")
  file(STRINGS "${source}" lines REGEX "NOLINT")
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "NOLINTNEXTLINE\\([^)*]+\\)" "" rest "${line}")
    if(rest MATCHES "NOLINT")
      message(SEND_ERROR "${name}: suppression not allowed: ${line}")
    endif()
  endforeach()
endforeach()
