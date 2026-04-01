add_library(job_system STATIC)

target_sources(job_system PRIVATE JobSystem.cpp)

target_include_directories(job_system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(job_system PUBLIC core)