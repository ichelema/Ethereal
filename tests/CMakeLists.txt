# Command-line tests: every case runs a real executable through cli_case.cmake.
foreach(target IN ITEMS agentd agentctl)
  foreach(case IN ITEMS version no-args unknown-arg stdout-full)
    add_test(
      NAME cli.${target}.${case}
      COMMAND ${CMAKE_COMMAND}
        -DCLI_EXECUTABLE=$<TARGET_FILE:${target}>
        -DCLI_NAME=${target}
        -DCLI_VERSION=${PROJECT_VERSION}
        -DCLI_CASE=${case}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cli_case.cmake
    )
  endforeach()
endforeach()

# Sanitizer control tests: each program contains one deliberate error, and its test
# passes only if the sanitizer reports that error. A build that lost its sanitizer
# flags fails here, while the command-line tests would still pass.
if(ETHEREAL_SANITIZE)
  add_executable(asan_heap_overflow sanitizer_control/asan_heap_overflow.c)
  add_test(NAME sanitizer.asan-heap-overflow COMMAND asan_heap_overflow)
  set_tests_properties(sanitizer.asan-heap-overflow PROPERTIES
    PASS_REGULAR_EXPRESSION "AddressSanitizer: heap-buffer-overflow")

  add_executable(ubsan_signed_overflow sanitizer_control/ubsan_signed_overflow.c)
  add_test(NAME sanitizer.ubsan-signed-overflow COMMAND ubsan_signed_overflow)
  # The program prints the second text only if it keeps running after the report,
  # which happens when the build lost -fno-sanitize-recover.
  set_tests_properties(sanitizer.ubsan-signed-overflow PROPERTIES
    PASS_REGULAR_EXPRESSION "runtime error: signed integer overflow"
    FAIL_REGULAR_EXPRESSION "still running after the signed integer overflow")
endif()

# PTY tests: every case drives the PTY module of agentd against a real PTY, with pty_program
# as the program that runs in it.
add_executable(pty_program pty_program.c)
target_compile_definitions(pty_program PRIVATE _GNU_SOURCE)
add_executable(pty_session_test pty_session_test.c)
target_link_libraries(pty_session_test PRIVATE pty_session)
if(CMAKE_C_CLANG_TIDY)
  set_property(SOURCE pty_program.c pty_session_test.c
    APPEND PROPERTY OBJECT_DEPENDS "${PROJECT_SOURCE_DIR}/.clang-tidy")
endif()
foreach(case IN ITEMS
    start signals size not-started exit-output drain-bytes drain-time reopen
    close-hup close-kill close-group close-stopped close-output close-twice
    open-errors abandon stolen-exit leaks
    prepare-sigchld prepare-signals prepare-closed-fds idle)
  add_test(NAME pty.${case} COMMAND pty_session_test ${case} $<TARGET_FILE:pty_program>)
endforeach()

# Suppression check: a clang-tidy suppression in the code must be NOLINTNEXTLINE(<check>).
add_test(
  NAME lint.nolint-named
  COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/nolint_check.cmake
)

# Every test registered in this directory gets the same bounded timeout, in seconds.
get_property(all_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${all_tests} PROPERTIES TIMEOUT 10)
