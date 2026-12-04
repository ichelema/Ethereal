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
  foreach(target IN ITEMS asan_heap_overflow ubsan_signed_overflow)
    add_executable(${target} sanitizer_control/${target}.c)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endforeach()

  add_test(NAME sanitizer.asan-heap-overflow COMMAND asan_heap_overflow)
  set_tests_properties(sanitizer.asan-heap-overflow PROPERTIES
    PASS_REGULAR_EXPRESSION "AddressSanitizer: heap-buffer-overflow")

  add_test(NAME sanitizer.ubsan-signed-overflow COMMAND ubsan_signed_overflow)
  set_tests_properties(sanitizer.ubsan-signed-overflow PROPERTIES
    PASS_REGULAR_EXPRESSION "runtime error: signed integer overflow")
endif()

# Every test registered in this directory gets the same bounded timeout, in seconds.
get_property(all_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${all_tests} PROPERTIES TIMEOUT 10)
