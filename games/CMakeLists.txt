set(LIBGAMES_SOURCES
    ExtensiveGame.cpp)

add_library(games STATIC ${LIBGAMES_SOURCES})

add_subdirectory(samples)
