cmake_minimum_required(VERSION 3.21)
project(passthrough-clock)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(COMPILE_ID "passthrough-clock")
file(GLOB cpp_files ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

# beatsaber-hook ships the arm64 inline-hook sources (A64HookFunction) as part of its
# includes; they must be compiled into the mod itself.
file(GLOB_RECURSE hook_srcs
  ${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/beatsaber-hook/shared/inline-hook/*.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/extern/includes/beatsaber-hook/shared/inline-hook/*.c)
message(STATUS "HOOKSRC: ${hook_srcs}")

add_library(${COMPILE_ID} SHARED ${cpp_files} ${hook_srcs})
include(qpm_defines.cmake)
target_include_directories(${COMPILE_ID} PRIVATE .)
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE extern/includes)
target_link_libraries(${COMPILE_ID} PRIVATE -llog)
include(extern.cmake)
