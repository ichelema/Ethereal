cmake_minimum_required(VERSION 4.5)

project(Ethereal VERSION 0.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

option(ETHEREAL_SANITIZE "Build every target with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(ETHEREAL_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  add_link_options(-fsanitize=address,undefined)
endif()

foreach(target IN ITEMS agentd agentctl)
  add_executable(${target} src/${target}/main.c)
  target_compile_definitions(${target} PRIVATE "ETHEREAL_VERSION=\"${PROJECT_VERSION}\"")
endforeach()

# The PTY module of agentd: only the tests link it until agentd has its event loop. An object
# library needs no archiver, which with LTO would be llvm-ar. ptsname_r and close_range need
# _GNU_SOURCE.
add_library(pty_session OBJECT src/agentd/pty_session.c)
target_compile_definitions(pty_session PUBLIC _GNU_SOURCE)
target_include_directories(pty_session PUBLIC src/agentd)

# clang-tidy runs next to the compiler, so Ninja analyses a file again only when it rebuilds
# the object. With .clang-tidy as a dependency of every object, a change of the checks
# re-analyses all files. A new executable analysed by clang-tidy needs the same dependency.
if(CMAKE_C_CLANG_TIDY)
  foreach(target IN ITEMS agentd agentctl pty_session)
    get_target_property(sources ${target} SOURCES)
    set_property(SOURCE ${sources} APPEND PROPERTY OBJECT_DEPENDS "${PROJECT_SOURCE_DIR}/.clang-tidy")
  endforeach()
endif()

enable_testing()
add_subdirectory(tests)
