set(LIBPOKER_SOURCES
    GameState.cpp
    Combinations.cpp
    Range.cpp
    PokerGame.cpp
)

add_library(poker STATIC ${LIBPOKER_SOURCES} "PokerGame.cpp")

add_subdirectory(tests)
