set(LIBPOKER_SOURCES
    GameState.cpp
    Combinations.cpp
    Range.cpp
)

add_library(poker STATIC ${LIBPOKER_SOURCES} "PokerGame.cpp")

add_subdirectory(tests)