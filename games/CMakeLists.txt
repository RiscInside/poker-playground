set(LIBGAMES_SOURCES
    ExtensiveGame.cpp
    GameDump.cpp
    NodesInInfoSet.cpp
    InfoSetActionSpans.cpp
    ReachProbabilities.cpp
    ExploitabilityAnalysis.cpp
    CFR.cpp)

add_library(games STATIC ${LIBGAMES_SOURCES})

add_subdirectory(samples)
