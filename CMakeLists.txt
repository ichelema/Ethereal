cmake_minimum_required(VERSION 4.5)

project(Ethereal VERSION 0.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

foreach(target IN ITEMS agentd agentctl)
  add_executable(${target} src/${target}/main.c)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_definitions(${target} PRIVATE "ETHEREAL_VERSION=\"${PROJECT_VERSION}\"")
endforeach()
