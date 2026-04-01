add_executable(task_runner main.cpp)

target_link_libraries(task_runner PRIVATE core cli_framework job_system)