set(LIBPOKER_SOURCES
    GameState.cpp
    Combinations.cpp
    Range.cpp
    PokerGame.cpp
    RangeLoader.cpp
)

add_library(poker STATIC ${LIBPOKER_SOURCES} "PokerGame.cpp" "RangeLoader.cpp")

add_subdirectory(tests)
