add_library(cli_framework STATIC)

target_sources(cli_framework PRIVATE CommandParser.cpp)

target_include_directories(cli_framework PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(cli_framework PUBLIC core)