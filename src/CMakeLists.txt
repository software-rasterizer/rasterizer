add_executable(${PROJECT_NAME})   # executable should have same name as project
target_sources(${PROJECT_NAME} PRIVATE main.c rasterizer.c display.c line.c math.c gmath.c objloader.c benchmark.c overlay.c tga.c textures.c logging.c threadpool.c)
target_link_libraries(${PROJECT_NAME} PRIVATE vendored imgui)
