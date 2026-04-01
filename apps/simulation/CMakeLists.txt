add_executable(simulation main.cpp)

target_link_libraries(simulation PRIVATE core job_system)