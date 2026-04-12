cmake_minimum_required(VERSION 3.31)
project(rasterizer)

set(CMAKE_C_STANDARD 23)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)

add_executable(rasterizer main.c rasterizer.h rasterizer.c)

target_link_libraries(rasterizer PRIVATE SDL3::SDL3)
