set(LIBGAMES_SOURCES
    ExtensiveGame.cpp
    GameDump.cpp
    StrategyTuple.cpp)

add_library(games STATIC ${LIBGAMES_SOURCES})

add_subdirectory(samples)
