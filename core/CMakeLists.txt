add_library(core STATIC)

target_sources(core PRIVATE
    math/Vector3.cpp
    logger/Logger.cpp
    utils/Simulation.cpp
)

target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})