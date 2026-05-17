add_executable(${PROJECT_NAME})   # executable should have same name as project
target_sources(${PROJECT_NAME} PRIVATE main.c)
target_link_libraries(${PROJECT_NAME} PRIVATE vendored)
