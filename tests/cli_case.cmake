# Runs one command-line case against one executable and checks the exit code,
# stdout and stderr. CTest calls it in script mode:
#
#   cmake -DCLI_EXECUTABLE=<path> -DCLI_NAME=<name> -DCLI_VERSION=<version>
#         -DCLI_CASE=<version|no-args|unknown-arg|stdout-full> -P cli_case.cmake
#
# CTest's own WILL_FAIL only tells zero from non-zero, so it cannot check that a
# usage error exits with exactly 2.

cmake_minimum_required(VERSION 4.5)

# The streams go to files in the test's working directory: a variable captured by
# execute_process() drops NUL bytes and turns CRLF into LF, so it cannot show the
# exact bytes that the executable wrote.
set(out_file "${CMAKE_CURRENT_BINARY_DIR}/cli.${CLI_NAME}.${CLI_CASE}.stdout")
set(err_file "${CMAKE_CURRENT_BINARY_DIR}/cli.${CLI_NAME}.${CLI_CASE}.stderr")

# SEND_ERROR reports every mismatch of a case and still makes the script exit non-zero.
function(expect_equal what actual expected)
  if(NOT "${actual}" STREQUAL "${expected}")
    message(SEND_ERROR "${what}: expected [${expected}], got [${actual}]")
  endif()
endfunction()

# Compares the bytes of a stream file with the expected text.
function(expect_bytes what file expected)
  file(READ "${file}" actual_hex HEX)
  string(HEX "${expected}" expected_hex)
  if(NOT "${actual_hex}" STREQUAL "${expected_hex}")
    file(READ "${file}" actual)
    message(SEND_ERROR
      "${what}: expected [${expected}] (hex ${expected_hex}), got [${actual}] (hex ${actual_hex})")
  endif()
endfunction()

# A usage error writes nothing to stdout and one line to stderr. The line names
# --version as a whole option: a longer option such as --versions does not count.
function(expect_usage_error exit_code)
  expect_equal("exit code" "${exit_code}" "2")
  expect_bytes("stdout" "${out_file}" "")
  file(READ "${err_file}" err)
  if(NOT "${err}" MATCHES "^([^\n]*[^-A-Za-z0-9_])?--version([^-A-Za-z0-9_\n][^\n]*)?\n$")
    message(SEND_ERROR "stderr: expected one usage line that names --version, got [${err}]")
  endif()
endfunction()

if(CLI_CASE STREQUAL "version")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --version
    RESULT_VARIABLE exit_code OUTPUT_FILE "${out_file}" ERROR_FILE "${err_file}"
  )
  expect_equal("exit code" "${exit_code}" "0")
  expect_bytes("stdout" "${out_file}" "${CLI_NAME} ${CLI_VERSION}\n")
  expect_bytes("stderr" "${err_file}" "")
elseif(CLI_CASE STREQUAL "no-args")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}"
    RESULT_VARIABLE exit_code OUTPUT_FILE "${out_file}" ERROR_FILE "${err_file}"
  )
  expect_usage_error("${exit_code}")
elseif(CLI_CASE STREQUAL "unknown-arg")
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --foo
    RESULT_VARIABLE exit_code OUTPUT_FILE "${out_file}" ERROR_FILE "${err_file}"
  )
  expect_usage_error("${exit_code}")
elseif(CLI_CASE STREQUAL "stdout-full")
  # Every write to /dev/full fails with ENOSPC: the executable must report it with 1.
  # A sanitizer report also exits with 1, so only the empty stderr tells them apart.
  execute_process(
    COMMAND "${CLI_EXECUTABLE}" --version
    OUTPUT_FILE /dev/full
    RESULT_VARIABLE exit_code ERROR_FILE "${err_file}"
  )
  expect_equal("exit code" "${exit_code}" "1")
  expect_bytes("stderr" "${err_file}" "")
else()
  message(FATAL_ERROR "cli_case.cmake: unknown CLI_CASE [${CLI_CASE}]")
endif()
