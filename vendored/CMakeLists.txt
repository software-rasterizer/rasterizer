set(SDL_TEST OFF)  # turn off SDL tests
set(SDLTTF_VENDORED ON)

add_subdirectory(glfw)
add_subdirectory(SDL)
add_subdirectory(SDL_ttf)
add_library(vendored INTERFACE)

target_link_libraries(vendored INTERFACE SDL3_ttf::SDL3_ttf SDL3::SDL3)  # link SDL3 lib to vendored
