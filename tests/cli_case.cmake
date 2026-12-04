# Runs one command-line case against one executable and checks the exit code,
# stdout and stderr. CTest calls it in script mode:
#
#   cmake -DCLI_EXECUTABLE=<path> -DCLI_NAME=<name> -DCLI_VERSION=<version>
#         -DCLI_CASE=<version|no-args|unknown-arg|stdout-full> -P cli_case.cmake
#
# CTest's own WILL_FAIL only tells zero from non-zero, so it cannot check that a
# usage error exits with exactly 2.

cmake_minimum_required(VERSION 4.5)

foreach(variable IN ITEMS CLI_EXECUTABLE CLI_NAME CLI_VERSION CLI_CASE)
  if(NOT DEFINED ${variable})
    message(FATAL_ERROR "cli_case.cmake: -D${variable}=<value> is required")
  endif()
endforeach()

set(failures "")

function(expect_equal what actual expected)
  if(NOT "${actual}" STREQUAL "${expected}")
    string(APPEND failures "  ${what}: expected [${expected}], got [${actual}]\n")
    set(failures "${failures}" PARENT_SCOPE)
  endif()
endfunction()

# A usage error writes nothing to stdout and one line that names --version to stderr.
function(expect_usage_error exit_code out err)
  expect_equal("exit code" "${exit_code}" "2")
  expect_equal("stdout" "${out}" "")
  if(NOT "${err}" MATCHES "^[^\n]*--version[^\n]*\n$")
    string(APPEND failures "  stderr: expected one usage line that names --version, got [${err}]\n")
  endif()
  set(failures "${failures}" PARENT_SCOPE)
endfunction()

if(CLI_CASE STREQUAL "version")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --version
    RESULT_VARIABLE exit_code OUTPUT_VARIABLE out ERROR_VARIABLE err
  )
  expect_equal("exit code" "${exit_code}" "0")
  expect_equal("stdout" "${out}" "${CLI_NAME} ${CLI_VERSION}\n")
  expect_equal("stderr" "${err}" "")
elseif(CLI_CASE STREQUAL "no-args")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}"
    RESULT_VARIABLE exit_code OUTPUT_VARIABLE out ERROR_VARIABLE err
  )
  expect_usage_error("${exit_code}" "${out}" "${err}")
elseif(CLI_CASE STREQUAL "unknown-arg")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --foo
    RESULT_VARIABLE exit_code OUTPUT_VARIABLE out ERROR_VARIABLE err
  )
  expect_usage_error("${exit_code}" "${out}" "${err}")
elseif(CLI_CASE STREQUAL "stdout-full")
  # Every write to /dev/full fails with ENOSPC: the executable must report it with 1.
  # A sanitizer report also exits with 1, so only the empty stderr tells them apart.
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --version
    OUTPUT_FILE /dev/full
    RESULT_VARIABLE exit_code ERROR_VARIABLE err
  )
  expect_equal("exit code" "${exit_code}" "1")
  expect_equal("stderr" "${err}" "")
else()
  message(FATAL_ERROR "cli_case.cmake: unknown CLI_CASE [${CLI_CASE}]")
endif()

if(failures)
  message(FATAL_ERROR "${CLI_NAME}, case ${CLI_CASE}:\n${failures}")
endif()
