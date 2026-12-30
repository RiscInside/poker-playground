set(LIBGAMES_SAMPLES_SOURCES
    ClairvoyanceGame.cpp
    RockPaperScissors.cpp
    CFRSolverDemo.cpp)

add_library(gameSamples STATIC ${LIBGAMES_SAMPLES_SOURCES})
target_link_libraries(gameSamples PUBLIC games)
