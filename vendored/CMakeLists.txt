set(SDL_TEST OFF)  # turn off SDL tests

add_subdirectory(SDL)
add_library(vendored INTERFACE)

target_link_libraries(vendored INTERFACE SDL3::SDL3)  # link SDL3 lib to vendored
