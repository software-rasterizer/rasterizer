# https://cmake.org/cmake/help/latest/guide/tutorial

cmake_minimum_required(VERSION 3.31)
project(rasterizer)

# cmake config
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})  # all generated executables will be here
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(vendored)
add_subdirectory(src)
